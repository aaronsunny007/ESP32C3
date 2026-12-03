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
import android.graphics.Bitmap
import android.graphics.Color
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import android.provider.Settings
import android.text.TextUtils
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.Switch
import android.widget.TextView

/**
 * One screen: the clip's status, what's playing, three setup steps, Ring, and the clip's settings.
 * Built in code with the small components in Ui.kt (no layout files or libraries).
 */
@SuppressLint("MissingPermission", "SetTextI18n", "UseSwitchCompatOrMaterialCode")
class MainActivity : Activity() {
    private val handler = Handler(Looper.getMainLooper())
    private lateinit var ui: Ui
    private lateinit var chip: Ui.Chip
    private lateinit var headCard: LinearLayout
    private lateinit var status: TextView     // headline: what the app is doing, rebuilt by refresh()
    private lateinit var note: TextView       // short messages after a tap; refresh() leaves it alone
    private lateinit var artView: ImageView
    private lateinit var npLabel: TextView
    private lateinit var npTitle: TextView
    private lateinit var npArtist: TextView
    private lateinit var setupCard: LinearLayout
    private lateinit var stepBt: Ui.Step
    private lateinit var stepMedia: Ui.Step
    private lateinit var stepFind: Ui.Step
    private lateinit var brightness: SeekBar
    private lateinit var scroll: SeekBar
    private lateinit var dim: EditText
    private lateinit var sleep: EditText
    private lateinit var art: Switch
    private lateinit var sound: Ui.Segmented
    private lateinit var ringButton: TextView
    private var scanning = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ClipLink.init(applicationContext)
        ui = Ui(this)
        if (Build.VERSION.SDK_INT >= 27 && !ui.dark) {
            @Suppress("DEPRECATION")
            window.decorView.systemUiVisibility =
                window.decorView.systemUiVisibility or View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
        }

        val col = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(ui.dp(16), ui.dp(12), ui.dp(16), ui.dp(40))
        }
        // fitsSystemWindows keeps the content clear of the system bars on Android 15+ (edge-to-edge).
        val root = FrameLayout(this).apply { fitsSystemWindows = true; setBackgroundColor(ui.bg) }
        root.addView(ScrollView(this).apply { isVerticalScrollBarEnabled = false; addView(col) },
            FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        note = ui.toast(root).apply { setOnClickListener { handler.removeCallbacks(clearNote); clearNote.run() } }
        setContentView(root)

        // ----- header: panda, name, status chip -----
        val header = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(ui.dp(4), ui.dp(8), 0, ui.dp(4))
        }
        header.addView(ImageView(this).apply { setImageResource(R.drawable.panda_face) },
            LinearLayout.LayoutParams(ui.dp(44), ui.dp(44)))
        ui.text(header, "Bag Clip", 26f, ui.ink, ui.heavy,
            LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { leftMargin = ui.dp(12) })
        chip = ui.chip(header)
        col.addView(header)

        // ----- headline -----
        headCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(ui.dp(18), ui.dp(14), ui.dp(18), ui.dp(14))
        }
        col.addView(headCard, ui.lp(top = 14))
        status = ui.text(headCard, "", 15.5f, ui.ink, ui.medium)

        // ----- now playing -----
        val np = ui.card(col)
        val npRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        np.addView(npRow)
        artView = ImageView(this).apply {
            background = ui.rounded(ui.well, 18f)
            clipToOutline = true
        }
        npRow.addView(artView, LinearLayout.LayoutParams(ui.dp(68), ui.dp(68)))
        val npTexts = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(ui.dp(16), 0, 0, 0)
        }
        npRow.addView(npTexts, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        npLabel = ui.text(npTexts, "", 11.5f, ui.muted, ui.heavy).apply { letterSpacing = 0.08f }
        npTitle = ui.text(npTexts, "", 17f, ui.ink, ui.medium, ui.lp(top = 2)).apply {
            maxLines = 1
            ellipsize = TextUtils.TruncateAt.END
        }
        npArtist = ui.text(npTexts, "", 14f, ui.muted, params = ui.lp(top = 1)).apply {
            maxLines = 2
            ellipsize = TextUtils.TruncateAt.END
        }

        // ----- set up -----
        setupCard = ui.card(col, "Set up")
        stepBt = ui.step(setupCard, 1, "Allow Bluetooth", "Lets the app find and talk to the clip.") {
            requestPermissions(Permissions.bluetooth, 1)
        }
        stepMedia = ui.step(setupCard, 2, "Allow reading what's playing",
            "Turn on Bag Clip under \"notification access\". It only sees the song and presses " +
            "play/pause/skip; it never reads your notifications. Switch greyed out? Open App info " +
            "for Bag Clip → ⋮ → Allow restricted settings, then try again.") {
            startActivity(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))
        }
        stepFind = ui.step(setupCard, 3, "Find my clip",
            "Tap the clip to wake it. Your phone then asks for a PIN: type the 6 digits shown on the clip.") {
            scan()
        }
        ui.linkRow(setupCard, "🔋  Keep running in the background  ›", top = 6) {
            startActivity(Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS))
        }
        ui.hint(setupCard, "Optional. Set Bag Clip to \"Unrestricted\" so the clip keeps updating with " +
            "the screen off (Xiaomi, Oppo, Vivo and Samsung phones need this most).", top = 0)
            .apply { setPadding(ui.dp(10), 0, ui.dp(10), 0) }

        // ----- ring -----
        val find = ui.card(col, "Lost it?")
        ui.hint(find, "The clip plays a loud tune for 20 seconds; tap the clip to stop it. " +
            "Works while the clip is awake and connected.")
        ringButton = ui.pill(find, "", ui.blush, ui.pandaBlack) { ring() }
        showRing()

        // ----- clip settings -----
        val set = ui.card(col, "Clip settings")
        brightness = ui.slider(set, "Brightness", 255) { "${(it * 100 + 127) / 255}%" }
        scroll = ui.slider(set, "Title scroll speed", 4) { "${it + 1} / 5" }
        val fields = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        set.addView(fields, ui.lp(top = 18))
        dim = ui.numberField(fields, "Dim screen after", "sec",
            LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { rightMargin = ui.dp(6) })
        sleep = ui.numberField(fields, "Sleep if idle for", "min",
            LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply { leftMargin = ui.dp(6) })
        ui.hint(set, "0 = never. Leave a box empty to keep the clip's current value.", top = 6)
        art = ui.switchRow(set, "Show album art")
        ui.text(set, "Sound", 15f, ui.ink, params = ui.lp(top = 18))
        sound = ui.segmented(set, listOf("Off", "Low", "High"))
        ui.pill(set, "Save to clip", ui.ink, ui.onInk, top = 20) { saveSettings() }

        // ----- other -----
        val other = ui.card(col, "More")
        ui.linkRow(other, "Project page  ↗") {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse("https://github.com/aaronsunny007/esp32c3")))
        }
        ui.linkRow(other, "Forget this clip", ui.red, top = 0) {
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
        ui.text(col, "🐼  Bag Clip · build ${buildNumber()}", 12.5f, ui.muted, params = ui.lp(top = 22)).apply {
            gravity = Gravity.CENTER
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
        ui.stopChip(chip)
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
        val found = ClipLink.address != null
        ui.setStep(stepBt, btOk)
        ui.setStep(stepMedia, mediaOk)
        ui.setStep(stepFind, found && !scanning,
            title = when {
                scanning -> "Searching… tap to stop"
                found -> "Clip found"
                else -> "Find my clip"
            },
            showHint = !found || scanning)
        ui.cardTitle(setupCard).text = if (btOk && mediaOk && found) "Set up · all done 🎉" else "Set up"

        val (color, word, pulse) = mood()
        ui.setChip(chip, color, word, pulse)
        headCard.background = ui.rounded(ui.alpha(color, if (ui.dark) 0.2f else 0.14f), 20f)
        status.text = headline()

        showNowPlaying(mediaOk)
        val cs = ClipLink.clipSettings
        if (cs == null) shownSettings = null else showSettings(cs)   // no clip settings: show none, reload on reconnect
    }

    /** The status chip: a colour, one or two words, and whether the dot pulses (busy). */
    private fun mood(): Triple<Int, String, Boolean> {
        val s = ClipLink.state
        return when {
            scanning -> Triple(ui.amber, "Searching", true)
            s == "Connected" -> Triple(ui.bamboo, "Connected", false)
            s == "Connecting…" -> Triple(ui.amber, "Connecting", true)
            s.startsWith("Pairing") -> Triple(ui.amber, "Pairing", true)
            s == "Looking for the clip…" -> Triple(ui.amber, "Looking", true)
            s == "Clip asleep or out of range" -> Triple(ui.muted, "Asleep", false)
            s == "Bluetooth is off" -> Triple(ui.red, "Bluetooth off", false)
            s == "Needs Bluetooth permission" -> Triple(ui.red, "No permission", false)
            s == ClipLink.PAIR_FAILED -> Triple(ui.red, "Not paired", false)
            s == "Not set up" -> Triple(ui.muted, "Not set up", false)
            else -> Triple(ui.muted, s.take(14), false)
        }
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

    // ---------- now playing card ----------

    private var shownArt: Bitmap? = null
    private var artShown = false

    private fun showNowPlaying(mediaOk: Boolean) {
        when {
            !mediaOk -> {
                npLabel.text = "NOT SET UP"
                npLabel.setTextColor(ui.muted)
                npTitle.text = "Can't see your music yet"
                npArtist.text = "Do step 2 below so the app and the clip can see what's playing."
                showArt(null)
            }
            Status.title.isEmpty() -> {
                npLabel.text = "IDLE"
                npLabel.setTextColor(ui.muted)
                npTitle.text = "Nothing playing"
                npArtist.text = "The panda's snacking on bamboo. Play a song and it shows up here and on the clip."
                showArt(null)
            }
            else -> {
                npLabel.text = if (Status.playing) "▶  NOW PLAYING" else "⏸  PAUSED"
                npLabel.setTextColor(if (Status.playing) ui.bamboo else ui.muted)
                npTitle.text = Status.title
                npArtist.text = Status.artist.ifEmpty { "Unknown artist" }
                showArt(Status.art)
            }
        }
    }

    /** Album art, or the panda when there's none. Only touches the view when it changes. */
    private fun showArt(bmp: Bitmap?) {
        if (artShown && bmp === shownArt) return
        artShown = true
        shownArt = bmp
        if (bmp != null) {
            artView.setPadding(0, 0, 0, 0)
            artView.scaleType = ImageView.ScaleType.CENTER_CROP
            artView.setImageBitmap(bmp)
        } else {
            val p = ui.dp(10)
            artView.setPadding(p, p, p, p)
            artView.scaleType = ImageView.ScaleType.FIT_CENTER
            artView.setImageResource(R.drawable.panda_face)
        }
    }

    // ---------- messages ----------

    /** Shows a short message floating at the bottom of the screen. It clears itself after [ms]. */
    private fun say(msg: String, ms: Long = 8_000) {
        note.text = msg
        handler.removeCallbacks(clearNote)
        if (note.visibility != View.VISIBLE) {
            note.alpha = 0f
            note.translationY = ui.dpf(16f)
            note.visibility = View.VISIBLE
        }
        note.animate().alpha(1f).translationY(0f).setDuration(200).start()
        handler.postDelayed(clearNote, ms)
    }

    private val clearNote = Runnable {
        note.animate().alpha(0f).translationY(ui.dpf(16f)).setDuration(200)
            .withEndAction { note.visibility = View.GONE; note.text = "" }
            .start()
    }

    @Suppress("DEPRECATION")
    private fun buildNumber(): Long = try {
        val pi = packageManager.getPackageInfo(packageName, 0)
        if (Build.VERSION.SDK_INT >= 28) pi.longVersionCode else pi.versionCode.toLong()
    } catch (_: Exception) { 0 }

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
                refresh()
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
    private val ringOver = Runnable { ringing = false; showRing() }

    private fun showRing() {
        ringButton.text = if (ringing) "Stop ringing" else "🔔  Ring my clip"
        ui.restyle(ringButton, if (ringing) ui.red else ui.blush, if (ringing) Color.WHITE else ui.pandaBlack)
    }

    private fun ring() {
        if (ClipLink.state != "Connected") { say("The clip isn't connected. Is it asleep or switched off?"); return }
        val want = !ringing
        if (!ClipLink.ring(want)) { say("Couldn't reach the clip. Try again in a moment."); return }
        ringing = want
        handler.removeCallbacks(ringOver)
        if (ringing) handler.postDelayed(ringOver, 20_000)
        showRing()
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
        kv["sound"]?.toIntOrNull()?.let { ui.select(sound, it.coerceIn(0, 2)) }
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
        if (current.containsKey("sound")) text += ";sound=${sound.selected}"
        shownSettings = null   // the read after the save shows what the clip actually kept
        ClipLink.saveSettings(text)
        say("Saving to the clip…", 3_000)
    }
}
