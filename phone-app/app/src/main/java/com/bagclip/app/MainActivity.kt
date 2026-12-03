package com.bagclip.app

import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.bluetooth.BluetoothManager
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Intent
import android.graphics.Typeface
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import android.provider.Settings
import android.text.InputType
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.TextView

/**
 * One screen: three setup steps, the connection status, and the clip's settings.
 * Built in code to keep the project small (no layout files or support libraries).
 */
@SuppressLint("MissingPermission", "SetTextI18n")
class MainActivity : Activity() {
    private val handler = Handler(Looper.getMainLooper())
    private lateinit var status: TextView     // headline: what the app is doing, rebuilt by refresh()
    private lateinit var note: TextView       // short messages after a tap; refresh() leaves it alone
    private lateinit var song: TextView
    private lateinit var stepBt: Button
    private lateinit var stepMedia: Button
    private lateinit var stepFind: Button
    private lateinit var brightness: SeekBar
    private lateinit var scroll: SeekBar
    private lateinit var dim: EditText
    private lateinit var sleep: EditText
    private lateinit var art: CheckBox
    private lateinit var sound: SeekBar
    private lateinit var ringButton: Button
    private var scanning = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ClipLink.init(applicationContext)
        val pad = dp(16)
        val col = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad, pad, pad)
        }
        // Keeps the content clear of the system bars on Android 15+ (edge-to-edge).
        setContentView(ScrollView(this).apply { fitsSystemWindows = true; addView(col) })

        status = text(col, "", 18f, bold = true)
        note = text(col, "", 15f)
        song = text(col, "", 15f)

        heading(col, "Set up")
        stepBt = button(col, "1. Allow Bluetooth") { requestPermissions(Permissions.bluetooth, 1) }
        stepMedia = button(col, "2. Allow reading what's playing") {
            startActivity(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))
        }
        small(col, "Turn on Bag Clip in the list. Android calls this \"notification access\"; the app only " +
            "uses it to see the song and press play/pause/skip, and never reads your notifications. " +
            "If the switch is greyed out (Android 13+, app installed from a file): open App info for " +
            "Bag Clip, tap ⋮ (top right) → Allow restricted settings, then try again.")
        stepFind = button(col, "3. Find my clip") { scan() }
        small(col, "Wake the clip with a tap first. Your phone then asks for a PIN: type the 6 digits shown on the clip.")
        button(col, "Let it run in the background") {
            startActivity(Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS))
        }
        small(col, "Optional. Some phones (Xiaomi, Oppo, Vivo, Samsung) stop background apps; set Bag Clip " +
            "to \"Unrestricted\" / \"No restrictions\" so the clip keeps updating with the screen off.")

        heading(col, "Find it")
        ringButton = button(col, "Ring my clip") { ring() }
        small(col, "The clip plays a loud tune for 20 seconds; tap the clip to stop it. It only works while " +
            "the clip is awake and connected (not asleep or switched off).")

        heading(col, "Clip settings")
        small(col, "Brightness")
        brightness = seek(col, 255)
        small(col, "Title scroll speed")
        scroll = seek(col, 4)
        dim = number(col, "Dim the idle screen after (seconds, 0 = never)")
        sleep = number(col, "Sleep when nothing plays for (minutes, 0 = never)")
        art = CheckBox(this).apply { text = "Show album art"; col.addView(this) }
        small(col, "Sound: off · low · high")
        sound = seek(col, 2)
        button(col, "Save to clip") { saveSettings() }

        heading(col, "Other")
        button(col, "Forget this clip") {
            AlertDialog.Builder(this)
                .setMessage("Forget this clip? The app stops connecting to it. Its pairing stays in Bluetooth settings.")
                .setPositiveButton("Forget") { _, _ ->
                    ClipLink.forget()
                    refresh()
                    say("Forgotten. To pair a different clip, also remove BagClip under Settings → Bluetooth.", 15_000)
                }
                .setNegativeButton("Cancel", null)
                .show()
        }
        button(col, "Project page") {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse("https://github.com/aaronsunny007/esp32c3")))
        }
    }

    override fun onResume() {
        super.onResume()
        ClipLink.onChange = { handler.post { refresh() } }
        ClipLink.connect()
        MediaListener.rebindIfNeeded(this)
        refresh()
    }

    override fun onPause() {
        super.onPause()
        ClipLink.onChange = null
        stopScan()
    }

    override fun onRequestPermissionsResult(code: Int, perms: Array<out String>, results: IntArray) {
        ClipLink.connect()
        refresh()
        if (!Permissions.bluetoothGranted(this)) {
            say("Bluetooth permission is off. Open Settings → Apps → Bag Clip → Permissions and allow " +
                "Nearby devices (Location on Android 8–11), then tap step 1.", 20_000)
        }
    }

    private fun refresh() {
        val btOk = Permissions.bluetoothGranted(this)
        val mediaOk = Permissions.mediaAccessGranted(this)
        stepBt.text = (if (btOk) "✓ " else "") + "1. Allow Bluetooth"
        stepMedia.text = (if (mediaOk) "✓ " else "") + "2. Allow reading what's playing"
        stepFind.text = when {
            scanning -> "Searching… (tap to stop)"
            ClipLink.address != null -> "✓ 3. Find my clip (found)"
            else -> "3. Find my clip"
        }
        status.text = headline()
        song.text = if (mediaOk) Status.nowPlaying else "Step 2 isn't done yet, so the clip can't see the song."
        val cs = ClipLink.clipSettings
        if (cs == null) shownSettings = null else showSettings(cs)   // no clip settings: show none, reload on reconnect
    }

    /** The headline under the title: what the app is doing, in plain words. */
    private fun headline(): String {
        val s = ClipLink.state
        return when {
            scanning -> "Searching for the clip… (tap to stop)"
            s == "Not set up" -> "Not set up yet. Do steps 1–3, then tap Find my clip."
            s == "Needs Bluetooth permission" -> "Bluetooth permission is off. Tap step 1."
            s == "Bluetooth is off" -> "Bluetooth is off. Turn it on to reach the clip."
            s == "Looking for the clip…" -> "Looking for the clip. Tap it to wake it."
            s == "Clip asleep or out of range" -> "Clip asleep or out of range. Still trying in the background."
            s == "Connecting…" -> "Connecting to the clip…"
            s.startsWith("Pairing") -> "Pairing: type the 6-digit PIN shown on the clip."
            s == ClipLink.PAIR_FAILED -> "Pairing was cancelled. Tap Find my clip to try again."
            s == "Connected" -> "Connected. Songs are sent to the clip."
            else -> "Clip: $s"
        }
    }

    /** Shows a short message under the headline. It clears itself after [ms]. */
    private fun say(msg: String, ms: Long = 8_000) {
        note.text = msg
        handler.removeCallbacks(clearNote)
        handler.postDelayed(clearNote, ms)
    }

    private val clearNote = Runnable { note.text = "" }

    // ---------- finding the clip ----------

    // Scan callbacks can arrive late or on another thread: act on the main thread, and only
    // for the first result of a search that is still running (later ones would reconnect again).
    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(type: Int, result: ScanResult) {
            handler.post {
                if (!scanning) return@post
                stopScan()
                ClipLink.use(result.device)
                refresh()
            }
        }
        override fun onScanFailed(errorCode: Int) {
            handler.post {
                if (!scanning) return@post
                stopScan()
                say("Search failed ($errorCode). Turn Bluetooth off and on, then try again.")
            }
        }
    }

    private fun scan() {
        if (scanning) { stopScan(); refresh(); return }
        if (!Permissions.bluetoothGranted(this)) { requestPermissions(Permissions.bluetooth, 1); return }
        val adapter = (getSystemService(BLUETOOTH_SERVICE) as BluetoothManager).adapter
        if (adapter == null || !adapter.isEnabled) { say("Turn Bluetooth on first."); return }
        // Android 8-11 only finds Bluetooth devices while Location is switched on.
        if (Build.VERSION.SDK_INT < 31) {
            val lm = getSystemService(LOCATION_SERVICE) as android.location.LocationManager
            val on = if (Build.VERSION.SDK_INT >= 28) lm.isLocationEnabled
                     else lm.isProviderEnabled(android.location.LocationManager.GPS_PROVIDER) ||
                          lm.isProviderEnabled(android.location.LocationManager.NETWORK_PROVIDER)
            if (!on) { say("Switch on Location (quick settings) so the phone can find the clip."); return }
        }
        val filter = ScanFilter.Builder().setServiceUuid(ParcelUuid(ClipLink.SERVICE)).build()
        val settings = ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build()
        try {
            adapter.bluetoothLeScanner.startScan(listOf(filter), settings, scanCallback)
            scanning = true
            handler.postDelayed(scanTimeout, 20_000)
        } catch (e: Exception) {
            say("Couldn't search: ${e.message}")
        }
        refresh()
    }

    private val scanTimeout = Runnable {
        if (scanning) {
            stopScan()
            refresh()
            say("No clip found. Tap the clip to wake it, keep it close, and try again.", 15_000)
        }
    }

    private fun stopScan() {
        if (!scanning) return
        scanning = false
        handler.removeCallbacks(scanTimeout)
        try {
            (getSystemService(BLUETOOTH_SERVICE) as BluetoothManager).adapter?.bluetoothLeScanner?.stopScan(scanCallback)
        } catch (_: Exception) {}
    }

    // ---------- ring my clip ----------

    private var ringing = false
    private val ringOver = Runnable { ringing = false; ringButton.text = "Ring my clip" }

    private fun ring() {
        if (ClipLink.state != "Connected") { say("The clip isn't connected. Is it asleep or switched off?"); return }
        val want = !ringing
        if (!ClipLink.ring(want)) { say("Couldn't reach the clip. Try again in a moment."); return }
        ringing = want
        handler.removeCallbacks(ringOver)
        if (ringing) {
            ringButton.text = "Stop ringing"
            handler.postDelayed(ringOver, 20_000)
        } else {
            ringButton.text = "Ring my clip"
        }
    }

    // ---------- settings ----------

    private var shownSettings: String? = null

    /** "key=value;key=value" from the clip, as a map. */
    private fun parseSettings(s: String): Map<String, String> =
        s.split(';').mapNotNull { p -> p.split('=').takeIf { it.size == 2 }?.let { it[0] to it[1] } }.toMap()

    private fun showSettings(s: String) {
        if (s == shownSettings) return
        shownSettings = s
        val kv = parseSettings(s)
        kv["brightness"]?.toIntOrNull()?.let { brightness.progress = it }
        kv["scroll"]?.toIntOrNull()?.let { scroll.progress = it - 1 }
        kv["dim"]?.let { dim.setText(it) }
        kv["sleep"]?.let { sleep.setText(it) }
        kv["art"]?.let { art.isChecked = it == "1" }
        kv["sound"]?.toIntOrNull()?.let { sound.progress = it }
    }

    private fun saveSettings() {
        if (ClipLink.state != "Connected") { say("Connect to the clip first (tap it to wake it)."); return }
        // Only save once the clip has reported its settings: before that the sliders hold placeholders.
        val current = ClipLink.clipSettings?.let { parseSettings(it) }
        if (current == null) { say("Reading the clip's settings… try Save again in a moment."); return }
        // An empty box keeps the clip's current value instead of a made-up default.
        val d = dim.text.toString().toIntOrNull()?.coerceIn(0, 3600) ?: current["dim"]?.toIntOrNull() ?: 8
        val s = sleep.text.toString().toIntOrNull()?.coerceIn(0, 240) ?: current["sleep"]?.toIntOrNull() ?: 5
        var text = "brightness=${brightness.progress.coerceAtLeast(1)};dim=$d;sleep=$s;" +
            "scroll=${scroll.progress + 1};art=${if (art.isChecked) 1 else 0}"
        // Older clip firmware has no sound and would refuse the whole line with it in.
        if (current.containsKey("sound")) text += ";sound=${sound.progress}"
        shownSettings = null   // the read after the save shows what the clip actually kept
        ClipLink.saveSettings(text)
    }

    // ---------- tiny view helpers ----------

    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()

    private fun text(parent: LinearLayout, s: String, size: Float, bold: Boolean = false) =
        TextView(this).apply {
            text = s
            textSize = size
            if (bold) setTypeface(typeface, Typeface.BOLD)
            setPadding(0, dp(4), 0, dp(4))
            parent.addView(this)
        }

    private fun heading(parent: LinearLayout, s: String) =
        text(parent, s, 20f, bold = true).apply { setPadding(0, dp(20), 0, dp(4)) }

    private fun small(parent: LinearLayout, s: String) = text(parent, s, 13f).apply { alpha = 0.75f }

    private fun button(parent: LinearLayout, s: String, onClick: () -> Unit) =
        Button(this).apply {
            text = s
            isAllCaps = false
            setOnClickListener { onClick() }
            parent.addView(this)
        }

    private fun seek(parent: LinearLayout, max: Int) =
        SeekBar(this).apply {
            this.max = max
            parent.addView(this)
        }

    private fun number(parent: LinearLayout, hint: String): EditText {
        small(parent, hint)
        return EditText(this).apply {
            inputType = InputType.TYPE_CLASS_NUMBER
            parent.addView(this)
        }
    }
}
