package com.bagclip.app

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.app.DatePickerDialog
import android.app.TimePickerDialog
import android.bluetooth.BluetoothManager
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Typeface
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import android.provider.Settings
import android.text.InputFilter
import android.text.InputType
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.TextView
import java.text.SimpleDateFormat
import java.util.Calendar
import java.util.Date
import java.util.Locale

/**
 * One screen: three setup steps, the connection status, and the clip's settings.
 * Built in code to keep the project small (no layout files or support libraries).
 */
@SuppressLint("MissingPermission", "SetTextI18n")
class MainActivity : Activity() {
    private val handler = Handler(Looper.getMainLooper())
    private lateinit var status: TextView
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
    private lateinit var reminderList: LinearLayout
    private lateinit var reminderNote: TextView
    private var scanning = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ClipLink.init(applicationContext)
        ReminderAlarms.channel(this)
        val pad = dp(16)
        val col = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad, pad, pad)
        }
        setContentView(ScrollView(this).apply { addView(col) })

        status = text(col, "", 18f, bold = true)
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

        heading(col, "Reminders")
        small(col, "Set a day, a time and a short message. The clip beeps and shows it; your phone shows a " +
            "notification too. Up to ${Reminders.MAX} reminders.")
        reminderList = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; col.addView(this) }
        button(col, "Add reminder") { addReminder() }
        reminderNote = text(col, "", 13f)

        heading(col, "Other")
        button(col, "Forget this clip") {
            ClipLink.forget()
            refresh()
            status.text = "Forgotten. To pair a different clip, also remove BagClip under Settings → Bluetooth."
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
        // Re-arm the phone's alarms (they're lost on a reboot) and give the clip the list again.
        ReminderAlarms.scheduleAll(this, Reminders.upcoming(this))
        Reminders.syncToClip(this)
        refreshReminders()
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
        // Permission was asked for by step 1 or step 3. Either way, carry on to the search.
        // (Other requests, such as the notification permission for reminders, don't start a search.)
        if (code == 1 && Permissions.bluetoothGranted(this)) scan()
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
        status.text = "Clip: ${ClipLink.stateText}" +
            if (ClipLink.state == ClipState.CONNECTED && !ClipLink.tapsAvailable)
                "\nConnected, but taps aren't available on this clip's firmware." else ""
        song.text = if (mediaOk) Status.nowPlaying else "Step 2 isn't done yet, so the clip can't see the song."
        ClipLink.clipSettings?.let { showSettings(it) }
    }

    // ---------- finding the clip ----------

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(type: Int, result: ScanResult) {
            // Low-latency scans can report the clip several times before stopScan takes effect.
            if (!scanning) return
            stopScan()
            ClipLink.use(result.device)
            refresh()
        }
        override fun onScanFailed(errorCode: Int) {
            stopScan()
            status.text = "Search failed ($errorCode). Turn Bluetooth off and on, then try again."
        }
    }

    private fun scan() {
        if (scanning) { stopScan(); refresh(); return }
        if (!Permissions.bluetoothGranted(this)) { requestPermissions(Permissions.bluetooth, 1); return }
        val adapter = (getSystemService(BLUETOOTH_SERVICE) as BluetoothManager).adapter
        if (adapter == null || !adapter.isEnabled) { status.text = "Turn Bluetooth on first."; return }
        // Android 8-11 only finds Bluetooth devices while Location is switched on.
        if (Build.VERSION.SDK_INT < 31) {
            val lm = getSystemService(LOCATION_SERVICE) as android.location.LocationManager
            val on = if (Build.VERSION.SDK_INT >= 28) lm.isLocationEnabled
                     else lm.isProviderEnabled(android.location.LocationManager.GPS_PROVIDER) ||
                          lm.isProviderEnabled(android.location.LocationManager.NETWORK_PROVIDER)
            if (!on) { status.text = "Switch on Location (quick settings) so the phone can find the clip."; return }
        }
        val filter = ScanFilter.Builder().setServiceUuid(ParcelUuid(ClipLink.SERVICE)).build()
        val settings = ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build()
        try {
            adapter.bluetoothLeScanner.startScan(listOf(filter), settings, scanCallback)
            scanning = true
            handler.postDelayed(scanTimeout, 20_000)
        } catch (e: Exception) {
            status.text = "Couldn't search: ${e.message}"
        }
        refresh()
    }

    private val scanTimeout = Runnable {
        if (scanning) {
            stopScan()
            refresh()
            status.text = "No clip found. Tap the clip to wake it, keep it close, and try again."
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
        if (ClipLink.state != ClipState.CONNECTED) { status.text = "The clip isn't connected. Is it asleep or switched off?"; return }
        val wantRing = !ringing
        if (!ClipLink.ring(wantRing)) { status.text = "The clip isn't connected. Is it asleep or switched off?"; return }
        ringing = wantRing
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

    /** "brightness=200;dim=8;…" → map of key to value. */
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
        if (ClipLink.state != ClipState.CONNECTED) { status.text = "Connect to the clip first (tap it to wake it)."; return }
        // A blank or invalid box keeps the clip's current value. If the clip's settings haven't
        // been read yet, fall back to 8 s / 5 min and say so.
        val current = ClipLink.clipSettings?.let { parseSettings(it) }
        val dimTyped = dim.text.toString().toIntOrNull()
        val sleepTyped = sleep.text.toString().toIntOrNull()
        val d = dimTyped?.coerceIn(0, 3600) ?: current?.get("dim")?.toIntOrNull() ?: 8
        val s = sleepTyped?.coerceIn(0, 240) ?: current?.get("sleep")?.toIntOrNull() ?: 5
        var text = "brightness=${brightness.progress.coerceAtLeast(1)};dim=$d;sleep=$s;" +
            "scroll=${scroll.progress + 1};art=${if (art.isChecked) 1 else 0}"
        // Older clip firmware has no sound and would refuse the whole line with it in.
        if (shownSettings?.contains("sound=") == true) text += ";sound=${sound.progress}"
        val fellBack = current == null && (dimTyped == null || sleepTyped == null)
        if (fellBack) status.text = "The clip's settings haven't loaded yet, so blank fields were saved as 8 s / 5 min."
        shownSettings = null
        ClipLink.saveSettings(text)
    }

    // ---------- reminders ----------

    private fun refreshReminders() {
        reminderList.removeAllViews()
        val list = Reminders.upcoming(this)
        if (list.isEmpty()) small(reminderList, "No reminders yet.")
        for (r in list) {
            val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
            row.addView(
                TextView(this).apply {
                    text = "${fmt(r.atMs)}  ${r.text}"
                    textSize = 15f
                    setPadding(0, dp(6), dp(8), dp(6))
                },
                LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            )
            row.addView(Button(this).apply {
                text = "Remove"
                isAllCaps = false
                setOnClickListener { removeReminder(r) }
            })
            reminderList.addView(row)
        }
        reminderNote.text = if (list.isEmpty() || ReminderAlarms.exactAllowed(this)) "" else
            "Phone notifications may be a few minutes late. To fix, allow exact alarms for Bag Clip " +
            "in Android settings (Alarms & reminders)."
    }

    private fun fmt(ms: Long): String =
        SimpleDateFormat("EEE d MMM, HH:mm", Locale.getDefault()).format(Date(ms))

    /** Date, then time, then the message. */
    private fun addReminder() {
        if (Reminders.upcoming(this).size >= Reminders.MAX) {
            reminderNote.text = "The clip keeps ${Reminders.MAX} reminders. Remove one first."
            return
        }
        // Notifications need permission from Android 13 on. Without it the clip still beeps.
        if (Build.VERSION.SDK_INT >= 33 &&
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 2)
        }
        val now = Calendar.getInstance().apply { add(Calendar.HOUR_OF_DAY, 1) }
        DatePickerDialog(this, { _, y, m, d ->
            TimePickerDialog(this, { _, h, min ->
                val atMs = Calendar.getInstance().apply {
                    set(y, m, d, h, min, 0)
                    set(Calendar.MILLISECOND, 0)
                }.timeInMillis
                askMessage(atMs)
            }, now.get(Calendar.HOUR_OF_DAY), now.get(Calendar.MINUTE), true).show()
        }, now.get(Calendar.YEAR), now.get(Calendar.MONTH), now.get(Calendar.DAY_OF_MONTH)).show()
    }

    private fun askMessage(atMs: Long) {
        if (atMs <= System.currentTimeMillis()) {
            reminderNote.text = "That time has already passed. Pick a later time."
            return
        }
        val input = EditText(this).apply {
            hint = "e.g. Take medicine"
            filters = arrayOf(InputFilter.LengthFilter(Reminders.TEXT_MAX))
        }
        AlertDialog.Builder(this)
            .setTitle("Message (up to ${Reminders.TEXT_MAX} letters)")
            .setView(input)
            .setPositiveButton("Save") { _, _ ->
                val msg = input.text.toString().trim()
                if (msg.isEmpty()) reminderNote.text = "Type a message for the reminder."
                else saveReminder(atMs, msg)
            }
            .setNegativeButton("Cancel", null)
            .show()
    }

    private fun saveReminder(atMs: Long, msg: String) {
        val r = Reminders.add(this, atMs, msg)
        if (r == null) {
            reminderNote.text = "The clip keeps ${Reminders.MAX} reminders. Remove one first."
            return
        }
        ReminderAlarms.scheduleAll(this, listOf(r))
        Reminders.syncToClip(this)
        refreshReminders()
    }

    private fun removeReminder(r: Reminder) {
        ReminderAlarms.cancel(this, r)
        Reminders.remove(this, r.id)
        Reminders.syncToClip(this)
        refreshReminders()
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
