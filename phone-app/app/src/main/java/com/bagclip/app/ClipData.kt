package com.bagclip.app

import android.content.Context
import android.content.SharedPreferences

/**
 * What you type in the app and the clip keeps: reminders, habits, flashcards, the people
 * who can send notes, your SOS contact and your town for the weather.
 *
 * Everything is kept on the phone in SharedPreferences and sent to the clip over
 * Bluetooth in the same plain-text format the firmware reads (PROJECT.md, "Bluetooth
 * protocol"), so the clip works with the phone away and nothing leaves your phone except
 * the town name, and only then if you fill it in.
 */
object ClipData {
    const val REMINDER_SLOTS = 8
    const val HABIT_SLOTS = 6
    /** Letters a side on a flashcard (the clip's CARD_TEXT, less its end marker). */
    const val CARD_TEXT = 41
    /** The clip's little pictures: water, medicine, class, stretch, bedtime, anything else. */
    val KINDS = arrayOf("water", "medicine", "class", "stretch", "bedtime", "other")
    const val EVERY_DAY = 0x7F

    class Reminder(
        var on: Boolean = false,
        var kind: Int = 5,
        var hour: Int = 9,
        var minute: Int = 0,
        var untilHour: Int = 0,
        var everyMin: Int = 0,      // 0 = once a day
        var days: Int = EVERY_DAY,
        var habit: Int = -1,        // which habit it ticks off, -1 = none
        var label: String = "",
    )

    private lateinit var prefs: SharedPreferences

    fun init(c: Context) {
        if (::prefs.isInitialized) return
        prefs = c.applicationContext.getSharedPreferences("clipdata", Context.MODE_PRIVATE)
    }

    // ---------- reminders ----------

    /** The same starting set the clip ships with, so the app and the clip agree on day one. */
    private fun defaults(): MutableList<Reminder> = mutableListOf(
        Reminder(true, 0, 9, 0, 21, 120, EVERY_DAY, 0, "Water"),
        Reminder(true, 3, 10, 0, 19, 60, EVERY_DAY, 2, "Stretch"),
        Reminder(true, 4, 22, 0, 0, 0, EVERY_DAY, -1, "Bedtime"),
        Reminder(false, 1, 9, 0, 0, 0, EVERY_DAY, -1, "Medicine"),
        Reminder(false, 2, 8, 30, 0, 0, 0x3E, -1, "Class"),
        Reminder(), Reminder(), Reminder(),
    )

    fun reminders(): MutableList<Reminder> {
        val raw = prefs.getString("reminders", null) ?: return defaults()
        val list = MutableList(REMINDER_SLOTS) { Reminder() }
        for (line in raw.split('\n')) {
            val eq = line.indexOf('=')
            if (eq <= 0) continue
            val slot = line.substring(0, eq).toIntOrNull() ?: continue
            if (slot !in 0 until REMINDER_SLOTS) continue
            val f = line.substring(eq + 1).split(',', limit = 9)
            if (f.size < 9) continue
            list[slot] = Reminder(
                f[0] == "1", f[1].toIntOrNull() ?: 5, f[2].toIntOrNull() ?: 9, f[3].toIntOrNull() ?: 0,
                f[4].toIntOrNull() ?: 0, f[5].toIntOrNull() ?: 0, f[6].toIntOrNull() ?: EVERY_DAY,
                f[7].toIntOrNull() ?: -1, f[8],
            )
        }
        return list
    }

    private fun remindersWire(list: List<Reminder>): String =
        list.mapIndexed { i, r ->
            "$i=${if (r.on) 1 else 0},${r.kind},${r.hour},${r.minute},${r.untilHour}," +
                "${r.everyMin},${if (r.days == 0) EVERY_DAY else r.days},${r.habit},${clean(r.label, 16)}"
        }.joinToString("\n")

    fun saveReminders(list: List<Reminder>) {
        prefs.edit().putString("reminders", remindersWire(list)).apply()
    }

    // ---------- habits ----------

    fun habits(): MutableList<String> {
        val raw = prefs.getString("habits", "Water\nRead\nStretch")!!
        val list = raw.split('\n').toMutableList()
        while (list.size < HABIT_SLOTS) list.add("")
        return list.subList(0, HABIT_SLOTS)
    }

    fun saveHabits(list: List<String>) {
        prefs.edit().putString("habits", list.joinToString("\n")).apply()
    }

    // ---------- flashcards ----------

    /** One card per line, "question | answer". */
    var cards: String
        get() = prefs.getString("cards", "")!!
        set(v) { prefs.edit().putString("cards", v).apply() }

    // ---------- the family ----------

    /** Who can send a note: one name per line. */
    var people: String
        get() = prefs.getString("people", "Mum\nDad")!!
        set(v) { prefs.edit().putString("people", v).apply() }

    fun peopleList(): List<String> = people.split('\n').map { it.trim() }.filter { it.isNotEmpty() }

    // ---------- SOS and the weather ----------

    var sosName: String
        get() = prefs.getString("sosName", "")!!
        set(v) { prefs.edit().putString("sosName", v).apply() }
    var sosNumber: String
        get() = prefs.getString("sosNumber", "")!!
        set(v) { prefs.edit().putString("sosNumber", v).apply() }
    var weatherTown: String
        get() = prefs.getString("town", "")!!
        set(v) { prefs.edit().putString("town", v).apply() }
    /** Latitude, longitude and the name the weather service found for the town. */
    var weatherPlace: String
        get() = prefs.getString("place", "")!!
        set(v) { prefs.edit().putString("place", v).apply() }
    /** Tell the phone to beep when the clip and the phone part company. */
    var leaveAlertOnPhone: Boolean
        get() = prefs.getBoolean("leavePhone", true)
        set(v) { prefs.edit().putBoolean("leavePhone", v).apply() }

    // ---------- sending it all to the clip ----------

    fun pushReminders() = ClipLink.sendData("reminders", remindersWire(reminders()))

    fun pushHabits() {
        val body = habits().mapIndexed { i, h -> "$i=${clean(h, 12)}" }.joinToString("\n")
        ClipLink.sendData("habits", body)
    }

    /** Flashcards go in pieces: one Bluetooth write holds about 500 characters. */
    fun pushCards() {
        val lines = cards.split('\n').map { it.trim() }.filter { it.isNotEmpty() }.take(20)
        if (lines.isEmpty()) {
            ClipLink.sendData("cards", "")
            return
        }
        var chunk = StringBuilder()
        var first = true
        for (line in lines) {
            // Clean the two sides separately: the "|" between them is the separator the
            // clip splits on, and clean() would turn it into a dash.
            val bar = line.indexOf('|')
            val q = clean(if (bar < 0) line else line.substring(0, bar), CARD_TEXT)
            val a = if (bar < 0) "" else clean(line.substring(bar + 1), CARD_TEXT)
            val one = if (a.isEmpty()) q else "$q|$a"
            if (q.isEmpty()) continue
            if (chunk.length + one.length + 1 > 440) {
                ClipLink.sendData(if (first) "cards" else "cards+", chunk.toString())
                first = false
                chunk = StringBuilder()
            }
            if (chunk.isNotEmpty()) chunk.append('\n')
            chunk.append(one)
        }
        if (chunk.isNotEmpty()) ClipLink.sendData(if (first) "cards" else "cards+", chunk.toString())
    }

    fun sendNote(from: String, text: String, heart: Boolean): Boolean =
        ClipLink.sendData("note", "from=${clean(from, 12)}\ntext=${clean(text, 60)}\nheart=${if (heart) 1 else 0}")

    fun pushAll() {
        pushReminders()
        pushHabits()
        pushCards()
    }

    /** The clip's font is plain ASCII, and its slots are small. */
    fun clean(s: String, max: Int): String =
        MediaListener.clean(s).replace('\n', ' ').replace('|', '-').replace(',', ' ').take(max).trim()
}
