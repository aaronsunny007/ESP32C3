package com.bagclip.app

import android.annotation.SuppressLint
import android.app.Activity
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
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.Spinner
import android.widget.TextView

/**
 * One screen, top to bottom: the three setup steps, what the clip is doing, and then
 * everything you can fill in for it - reminders, habits, flashcards, notes from the
 * family, the weather, steps, SOS and the clip's own settings.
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
    private var scanning = false

    // the things you fill in for the clip
    private val remOn = arrayOfNulls<CheckBox>(ClipData.REMINDER_SLOTS)
    private val remLabel = arrayOfNulls<EditText>(ClipData.REMINDER_SLOTS)
    private val remTime = arrayOfNulls<EditText>(ClipData.REMINDER_SLOTS)
    private val remEvery = arrayOfNulls<EditText>(ClipData.REMINDER_SLOTS)
    private val remUntil = arrayOfNulls<EditText>(ClipData.REMINDER_SLOTS)
    private val habitFields = arrayOfNulls<EditText>(ClipData.HABIT_SLOTS)
    private lateinit var habitStatus: TextView
    private lateinit var cardsField: EditText
    private lateinit var peopleField: EditText
    private lateinit var noteFrom: Spinner
    private lateinit var noteText: EditText
    private lateinit var noteHeart: CheckBox
    private lateinit var townField: EditText
    private lateinit var weatherStatus: TextView
    private lateinit var stepsStatus: TextView
    private lateinit var goalField: EditText
    private lateinit var sosNameField: EditText
    private lateinit var sosNumberField: EditText
    private lateinit var clipNameField: EditText
    private lateinit var quietFromField: EditText
    private lateinit var quietToField: EditText
    private lateinit var quietBox: CheckBox
    private lateinit var leaveBox: CheckBox
    private lateinit var leavePhoneBox: CheckBox
    private lateinit var peersBox: CheckBox
    private lateinit var sosBox: CheckBox
    private lateinit var busyBox: CheckBox

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ClipData.init(applicationContext)
        Alerts.init(applicationContext)
        ClipLink.init(applicationContext)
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


        heading(col, "My day")
        small(col, "Reminders the clip shows by itself, even with the phone in your bag - it wakes up for " +
            "them. A tap on the clip says \"done\" and ticks the habit off. Columns: on \u00b7 what \u00b7 " +
            "first time \u00b7 then every N minutes (blank = once a day) \u00b7 until which hour.")
        val reminders = ClipData.reminders()
        for (i in 0 until ClipData.REMINDER_SLOTS) {
            val row = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                col.addView(this)
            }
            val r = reminders[i]
            remOn[i] = CheckBox(this).apply { isChecked = r.on; row.addView(this) }
            remLabel[i] = cell(row, r.label, 0, weight = 1f, hint = "what")
            remTime[i] = cell(row, "%02d:%02d".format(r.hour, r.minute), 52, hint = "time")
            remEvery[i] = cell(row, if (r.everyMin > 0) r.everyMin.toString() else "", 44,
                number = true, hint = "every")
            remUntil[i] = cell(row, if (r.untilHour > 0) r.untilHour.toString() else "", 40,
                number = true, hint = "til")
        }
        button(col, "Save reminders to clip") { saveReminders() }

        heading(col, "Habits")
        small(col, "Things to tick off daily on the clip (menu \u2192 My day \u2192 Habits: a tap moves, " +
            "two taps tick). The panda earns a bow tie at 3 days in a row, a cap at 7, a scarf at 14 and " +
            "a crown at 30.")
        val habits = ClipData.habits()
        for (i in 0 until ClipData.HABIT_SLOTS) habitFields[i] = number(col, "Habit ${i + 1}").apply {
            inputType = InputType.TYPE_CLASS_TEXT
            setText(habits[i])
        }
        habitStatus = small(col, "")
        button(col, "Save habits to clip") { saveHabits() }

        heading(col, "Flashcards")
        small(col, "One card per line, \"question | answer\". Up to 20, about 40 letters a side. " +
            "Menu \u2192 My day \u2192 Flashcards: a tap shows the answer, another picks a new card.")
        cardsField = EditText(this).apply {
            setText(ClipData.cards)
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_MULTI_LINE
            minLines = 3
            hint = "Capital of France | Paris"
            col.addView(this)
        }
        button(col, "Save cards to clip") { saveCards() }

        heading(col, "Notes from the family")
        small(col, "Who can send a note - one name per line. Hand the phone to whoever wants to send one.")
        peopleField = EditText(this).apply {
            setText(ClipData.people)
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_MULTI_LINE
            minLines = 2
            col.addView(this)
        }
        button(col, "Save the list") { savePeople() }
        noteFrom = Spinner(this).apply { col.addView(this) }
        noteText = EditText(this).apply {
            hint = "Have a lovely day!"
            inputType = InputType.TYPE_CLASS_TEXT
            col.addView(this)
        }
        noteHeart = CheckBox(this).apply { text = "Send a heart too"; isChecked = true; col.addView(this) }
        button(col, "Send to the clip") { sendNote() }
        small(col, "The clip shows it straight away with hearts floating up, and keeps the last five " +
            "(menu \u2192 My day \u2192 Notes).")

        heading(col, "Weather panda")
        small(col, "Your town, so the panda wears sunglasses or holds an umbrella. The town name goes to " +
            "open-meteo.com (free, no account); nothing is sent until you fill it in, and nothing about " +
            "you or where you are is ever sent.")
        townField = EditText(this).apply {
            setText(ClipData.weatherTown)
            hint = "Bengaluru"
            inputType = InputType.TYPE_CLASS_TEXT
            col.addView(this)
        }
        weatherStatus = small(col, "")
        button(col, "Save town and update now") { saveTown() }

        heading(col, "Steps")
        stepsStatus = small(col, "")
        button(col, "Allow step counting") {
            if (Permissions.steps.isEmpty()) { Steps.start(applicationContext); refresh() }
            else requestPermissions(Permissions.steps, 3)
        }
        small(col, "The clip shows your steps and the panda dances when you reach the goal. (A motion " +
            "sensor can be wired to the clip instead - see PROJECT.md.)")

        heading(col, "SOS")
        small(col, "Hold the clip's pad for five seconds: after a countdown you can stop with a tap, the " +
            "phone texts this contact where you are. Leave the number empty to switch it off.")
        sosNameField = EditText(this).apply {
            setText(ClipData.sosName)
            hint = "Who to text (name)"
            inputType = InputType.TYPE_CLASS_TEXT
            col.addView(this)
        }
        sosNumberField = EditText(this).apply {
            setText(ClipData.sosNumber)
            hint = "Phone number"
            inputType = InputType.TYPE_CLASS_PHONE
            col.addView(this)
        }
        button(col, "Save contact") { saveSos() }
        small(col, "The app asks to send texts and to read your last known position only when you save a " +
            "contact. Without those it opens a ready-made message for you to send yourself.")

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
        quietBox = CheckBox(this).apply { text = "Silent hours: flash, don't beep"; col.addView(this) }
        small(col, "Silent from and until (hour of the day, 24 h)")
        val quietRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; col.addView(this) }
        quietFromField = cell(quietRow, "22", 52, number = true, hint = "from")
        quietToField = cell(quietRow, "7", 52, number = true, hint = "to")
        leaveBox = CheckBox(this).apply { text = "Clip beeps if the phone walks off"; col.addView(this) }
        leavePhoneBox = CheckBox(this).apply {
            text = "Phone beeps too"
            isChecked = ClipData.leaveAlertOnPhone
            col.addView(this)
        }
        sosBox = CheckBox(this).apply { text = "Hold the pad 5 s for SOS"; col.addView(this) }
        peersBox = CheckBox(this).apply { text = "Say hello to a friend's clip"; col.addView(this) }
        busyBox = CheckBox(this).apply { text = "Busy mode (no reminders or hellos)"; col.addView(this) }
        goalField = number(col, "Step goal (steps a day, 0 = no goal)")
        small(col, "The clip's name - your phone and other clips see it (after the clip restarts)")
        clipNameField = EditText(this).apply {
            inputType = InputType.TYPE_CLASS_TEXT
            col.addView(this)
        }
        button(col, "Save to clip") { saveSettings() }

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
        // The alerts (find my phone, SOS, forgotten bag) show a notification.
        if (!Permissions.granted(this, Permissions.notifications)) requestPermissions(Permissions.notifications, 4)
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
        if (code == 3) Steps.start(applicationContext)     // steps: start counting now
        if (code == 2) {                                   // SOS: tell them how it stands
            status.text = if (Permissions.granted(this, Permissions.sos))
                "SOS will text ${ClipData.sosName.ifEmpty { ClipData.sosNumber }}."
            else "Without those, an SOS opens a ready-made message for you to send."
        }
        refresh()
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
        status.text = "Clip: ${ClipLink.state}"
        song.text = if (mediaOk) Status.nowPlaying else "Step 2 isn't done yet, so the clip can't see the song."
        weatherStatus.text = Weather.summary()
        stepsStatus.text = Steps.summary(this)
        if (noteFrom.adapter == null) fillPeople()
        ClipLink.clipSettings?.let { showSettings(it) }
    }

    // ---------- finding the clip ----------

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(type: Int, result: ScanResult) {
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
        if (ClipLink.state != "Connected") { status.text = "The clip isn't connected. Is it asleep or switched off?"; return }
        ringing = !ringing
        ClipLink.ring(ringing)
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

    private fun showSettings(s: String) {
        if (s == shownSettings) return
        shownSettings = s
        val kv = s.split(';').mapNotNull { p -> p.split('=').takeIf { it.size == 2 }?.let { it[0] to it[1] } }.toMap()
        kv["brightness"]?.toIntOrNull()?.let { brightness.progress = it }
        kv["scroll"]?.toIntOrNull()?.let { scroll.progress = it - 1 }
        kv["dim"]?.let { dim.setText(it) }
        kv["sleep"]?.let { sleep.setText(it) }
        kv["art"]?.let { art.isChecked = it == "1" }
        kv["sound"]?.toIntOrNull()?.let { sound.progress = it }
        kv["quiet"]?.let { quietBox.isChecked = it == "1" }
        kv["qfrom"]?.let { quietFromField.setText(it) }
        kv["qto"]?.let { quietToField.setText(it) }
        kv["leave"]?.let { leaveBox.isChecked = it == "1" }
        kv["peers"]?.let { peersBox.isChecked = it == "1" }
        kv["sos"]?.let { sosBox.isChecked = it == "1" }
        kv["busy"]?.let { busyBox.isChecked = it == "1" }
        kv["goal"]?.let { goalField.setText(it) }
        kv["name"]?.let { clipNameField.setText(it) }
        if (kv.containsKey("quiet")) askHabits()       // new enough firmware to have the rest
    }

    private fun saveSettings() {
        val d = dim.text.toString().toIntOrNull()?.coerceIn(0, 3600) ?: 8
        val s = sleep.text.toString().toIntOrNull()?.coerceIn(0, 240) ?: 5
        var text = "brightness=${brightness.progress.coerceAtLeast(1)};dim=$d;sleep=$s;" +
            "scroll=${scroll.progress + 1};art=${if (art.isChecked) 1 else 0}"
        // Older clip firmware has no sound and would refuse the whole line with it in.
        if (shownSettings?.contains("sound=") == true) text += ";sound=${sound.progress}"
        // Same again for everything v3.3 added.
        if (shownSettings?.contains("quiet=") == true) {
            val from = quietFromField.text.toString().toIntOrNull()?.coerceIn(0, 23) ?: 22
            val to = quietToField.text.toString().toIntOrNull()?.coerceIn(0, 23) ?: 7
            val goal = goalField.text.toString().toIntOrNull()?.coerceIn(0, 60000) ?: 6000
            val name = clipNameField.text.toString().trim()
                .filter { it.isLetterOrDigit() || it == ' ' || it == '-' || it == '_' }.take(12)
            text += ";quiet=${if (quietBox.isChecked) 1 else 0};qfrom=$from;qto=$to" +
                ";leave=${if (leaveBox.isChecked) 1 else 0};peers=${if (peersBox.isChecked) 1 else 0}" +
                ";sos=${if (sosBox.isChecked) 1 else 0};busy=${if (busyBox.isChecked) 1 else 0};goal=$goal"
            if (name.isNotEmpty()) text += ";name=$name"
        }
        ClipData.leaveAlertOnPhone = leavePhoneBox.isChecked
        if (ClipLink.state != "Connected") { status.text = "Connect to the clip first (tap it to wake it)."; return }
        shownSettings = null
        ClipLink.saveSettings(text)
    }


    // ---------- my day ----------

    private fun saveReminders() {
        val list = ClipData.reminders()
        for (i in 0 until ClipData.REMINDER_SLOTS) {
            val r = list[i]
            r.on = remOn[i]?.isChecked == true
            r.label = remLabel[i]?.text?.toString()?.trim() ?: ""
            val time = remTime[i]?.text?.toString()?.trim() ?: ""
            val parts = time.split(':', '.')
            r.hour = parts.getOrNull(0)?.toIntOrNull()?.coerceIn(0, 23) ?: r.hour
            r.minute = parts.getOrNull(1)?.toIntOrNull()?.coerceIn(0, 59) ?: 0
            r.everyMin = remEvery[i]?.text?.toString()?.trim()?.toIntOrNull()?.coerceIn(0, 720) ?: 0
            r.untilHour = remUntil[i]?.text?.toString()?.trim()?.toIntOrNull()?.coerceIn(0, 23) ?: 0
            if (r.label.isEmpty()) r.on = false
            // A kind that has no picture of its own gets the bell; the words pick the rest.
            r.kind = when {
                r.label.contains("water", true) || r.label.contains("drink", true) -> 0
                r.label.contains("med", true) || r.label.contains("pill", true) ||
                    r.label.contains("tablet", true) -> 1
                r.label.contains("class", true) || r.label.contains("study", true) ||
                    r.label.contains("read", true) || r.label.contains("home", true) -> 2
                r.label.contains("stretch", true) || r.label.contains("walk", true) ||
                    r.label.contains("move", true) -> 3
                r.label.contains("bed", true) || r.label.contains("sleep", true) -> 4
                else -> 5
            }
            // Tick off a habit with the same name, if there is one.
            r.habit = ClipData.habits().indexOfFirst { it.isNotEmpty() && it.equals(r.label, true) }
        }
        ClipData.saveReminders(list)
        if (!needClip()) return
        ClipData.pushReminders()
        status.text = "Reminders saved to the clip."
    }

    private fun saveHabits() {
        val list = (0 until ClipData.HABIT_SLOTS).map { habitFields[it]?.text?.toString()?.trim() ?: "" }
        ClipData.saveHabits(list)
        if (!needClip()) return
        ClipData.pushHabits()
        ClipData.pushReminders()        // the habit numbers a reminder ticks may have moved
        status.text = "Habits saved to the clip."
        askHabits()
    }

    private fun saveCards() {
        ClipData.cards = cardsField.text.toString()
        if (!needClip()) return
        ClipData.pushCards()
        val n = ClipData.cards.split('\n').count { it.isNotBlank() }.coerceAtMost(20)
        status.text = "$n flashcard${if (n == 1) "" else "s"} sent to the clip."
    }

    private fun savePeople() {
        ClipData.people = peopleField.text.toString()
        fillPeople()
        status.text = "Saved. Pick a name below to send a note."
    }

    private fun sendNote() {
        val from = noteFrom.selectedItem?.toString() ?: ""
        val text = noteText.text.toString().trim()
        if (text.isEmpty() && !noteHeart.isChecked) { status.text = "Type a note first."; return }
        if (!needClip()) return
        ClipData.sendNote(from, text, noteHeart.isChecked)
        noteText.setText("")
        status.text = "Note sent to the clip."
    }

    private fun saveTown() {
        val town = townField.text.toString().trim()
        if (town != ClipData.weatherTown) ClipData.weatherPlace = ""      // look the new one up
        ClipData.weatherTown = town
        Weather.refreshIfDue(force = true)
        status.text = if (town.isEmpty()) "Weather off." else "Looking up the weather for $town…"
        handler.postDelayed({ refresh() }, 3000)
    }

    private fun saveSos() {
        ClipData.sosName = sosNameField.text.toString().trim()
        ClipData.sosNumber = sosNumberField.text.toString().trim()
        if (ClipData.sosNumber.isEmpty()) {
            status.text = "SOS contact cleared."
            return
        }
        if (!Permissions.granted(this, Permissions.sos)) {
            requestPermissions(Permissions.sos, 2)
            return
        }
        status.text = "SOS will text ${ClipData.sosName.ifEmpty { ClipData.sosNumber }}."
    }

    /** Reads the clip's habit streaks back, to show them under the habit list. */
    private fun askHabits() {
        ClipLink.requestData("habits") { reply ->
            handler.post {
                val lines = reply.split('\n').mapNotNull { line ->
                    val f = line.substringAfter('=', "").split(',')
                    if (f.size < 4 || f[0].isEmpty()) null
                    else "${f[0]}: ${f[1]} day${if (f[1] == "1") "" else "s"}${if (f[3] == "1") " \u2713" else ""}"
                }
                habitStatus.text = if (lines.isEmpty()) "" else "On the clip - " + lines.joinToString(", ")
            }
        }
    }

    private fun fillPeople() {
        val names = ClipData.peopleList().ifEmpty { listOf("family") }
        noteFrom.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, names)
    }

    private fun needClip(): Boolean {
        if (ClipLink.state == "Connected") return true
        status.text = "Saved on the phone. Tap the clip to wake it and press save again."
        return false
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

    /** One small box in a row (the reminder rows and the silent hours). */
    private fun cell(parent: LinearLayout, value: String, widthDp: Int, weight: Float = 0f,
                     number: Boolean = false, hint: String = ""): EditText =
        EditText(this).apply {
            setText(value)
            this.hint = hint
            textSize = 14f
            setPadding(dp(4), dp(4), dp(4), dp(4))
            inputType = if (number) InputType.TYPE_CLASS_NUMBER else InputType.TYPE_CLASS_TEXT
            layoutParams = LinearLayout.LayoutParams(
                if (widthDp > 0) dp(widthDp) else 0, LinearLayout.LayoutParams.WRAP_CONTENT, weight)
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
