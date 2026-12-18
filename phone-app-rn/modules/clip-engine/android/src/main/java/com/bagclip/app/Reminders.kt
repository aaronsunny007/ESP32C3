package com.bagclip.app

import android.app.AlarmManager
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.os.Build
import java.util.TimeZone

/**
 * A reminder: at [atMs] (real time) it goes off on the phone and on the clip.
 * [repeatMin] = 0 means once; otherwise it comes back every that many minutes.
 * [sound] = whether the clip beeps when it is due.
 */
data class Reminder(
    val id: Int,
    val atMs: Long,
    val text: String,
    val repeatMin: Int = 0,
    val sound: Boolean = true,
)

/**
 * The reminders the user sets in the app, kept on the phone. The list is copied to the clip
 * (syncToClip), which beeps and shows the message even when the phone is away.
 */
object Reminders {
    const val MAX = 8                 // the clip keeps this many
    const val TEXT_MAX = 24           // the clip's font only has plain letters and numbers
    const val MIN_REPEAT_MIN = 5      // shortest repeat gap
    const val MAX_REPEAT_MIN = 525_600 // longest repeat gap: one year
    private const val PREFS = "reminders"

    private fun prefs(c: Context) = c.getSharedPreferences(PREFS, Context.MODE_PRIVATE)

    /**
     * The reminders still to come, soonest first. A past one that repeats moves on to its next
     * time; a past one that doesn't repeat is dropped.
     */
    fun upcoming(c: Context, now: Long = System.currentTimeMillis()): List<Reminder> {
        val all = read(c)
        val list = all.mapNotNull { r ->
            when {
                r.atMs > now -> r
                r.repeatMin > 0 -> r.copy(atMs = nextAfter(r.atMs, r.repeatMin, now))
                else -> null
            }
        }.sortedBy { it.atMs }
        if (list != all) write(c, list)
        return list
    }

    /** Adds one; null when the list is full. [text] is cleaned for the clip's font. */
    fun add(
        c: Context,
        atMs: Long,
        text: String,
        repeatMin: Int = 0,
        sound: Boolean = true,
    ): Reminder? {
        val list = upcoming(c)
        if (list.size >= MAX) return null
        val id = prefs(c).getInt("nextId", 1)
        prefs(c).edit().putInt("nextId", id + 1).apply()
        // The clip splits its lines on '|', so that character can't be in the message.
        val clean = MediaListener.clean(text.trim()).replace('|', ' ').trim().take(TEXT_MAX)
        val r = Reminder(id, atMs, clean, repeatMin, sound)
        write(c, list + r)
        return r
    }

    /**
     * Called when a reminder goes off. A repeating one moves on to its next time, which is
     * returned so its alarm can be set again; a one-off is removed and null is returned.
     */
    fun fired(c: Context, id: Int, now: Long = System.currentTimeMillis()): Reminder? {
        val all = read(c)
        val r = all.firstOrNull { it.id == id } ?: return null
        if (r.repeatMin == 0) {
            write(c, all.filter { it.id != id })
            return null
        }
        val next = r.copy(atMs = nextAfter(r.atMs, r.repeatMin, now))
        write(c, all.map { if (it.id == id) next else it })
        return next
    }

    fun remove(c: Context, id: Int) {
        write(c, read(c).filter { it.id != id })
    }

    /** Sends the upcoming list to the clip: "<clock seconds>|<message>|<repeat minutes>|<sound>" per line. */
    fun syncToClip(c: Context) {
        ClipLink.init(c.applicationContext)
        val tz = TimeZone.getDefault()
        val text = upcoming(c).joinToString("\n") { r ->
            // The clip's clock is the phone's local time in seconds (as in MediaListener.localTime).
            val localSecs = (r.atMs + tz.getOffset(r.atMs)) / 1000
            "$localSecs|${r.text}|${r.repeatMin}|${if (r.sound) 1 else 0}"
        }
        ClipLink.sendReminders(text.toByteArray(Charsets.US_ASCII))
    }

    /** The first time after [now] that is [repeatMin] minutes on from [atMs] (or [atMs] if it is still ahead). */
    fun nextAfter(atMs: Long, repeatMin: Int, now: Long): Long {
        if (repeatMin == 0 || atMs > now) return atMs
        val gap = repeatMin * 60_000L
        return atMs + ((now - atMs) / gap + 1) * gap
    }

    // Lines are "id<TAB>atMs<TAB>repeatMin<TAB>sound<TAB>text". Older lines, with no repeat or
    // sound fields ("id<TAB>atMs<TAB>text"), are read as once, with sound on.
    private fun read(c: Context): List<Reminder> {
        val raw = prefs(c).getString("list", "") ?: ""
        return raw.lines().mapNotNull { line ->
            val p = line.split('\t', limit = 5)
            val id = p.getOrNull(0)?.toIntOrNull()
            val at = p.getOrNull(1)?.toLongOrNull()
            when {
                id == null || at == null -> null
                p.size == 5 -> {
                    val rep = p[2].toIntOrNull() ?: 0
                    Reminder(id, at, p[4], rep, p[3] == "1")
                }
                p.size == 3 -> Reminder(id, at, p[2])
                else -> null
            }
        }
    }

    private fun write(c: Context, list: List<Reminder>) {
        prefs(c).edit()
            .putString("list", list.joinToString("\n") {
                "${it.id}\t${it.atMs}\t${it.repeatMin}\t${if (it.sound) 1 else 0}\t${it.text}"
            })
            .apply()
    }
}

/** The phone's own alarms, one per reminder, which show a notification when due. */
object ReminderAlarms {
    const val CHANNEL = "reminders"

    private fun alarms(c: Context) = c.getSystemService(AlarmManager::class.java)

    /** Exact alarms need the user's permission on Android 12+; without it the notice can be late. */
    fun exactAllowed(c: Context): Boolean = Build.VERSION.SDK_INT < 31 || alarms(c).canScheduleExactAlarms()

    fun channel(c: Context) {
        if (Build.VERSION.SDK_INT < 26) return
        val ch = NotificationChannel(CHANNEL, "Reminders", NotificationManager.IMPORTANCE_HIGH)
        ch.description = "Reminders you set for the Bag Clip"
        c.getSystemService(NotificationManager::class.java).createNotificationChannel(ch)
    }

    private fun pending(c: Context, r: Reminder): PendingIntent {
        val i = Intent(c, ReminderReceiver::class.java)
            .putExtra("id", r.id)
            .putExtra("text", r.text)
        return PendingIntent.getBroadcast(
            c, r.id, i, PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )
    }

    /** Sets (or replaces) the alarm for each reminder. Safe to call again and again. */
    fun scheduleAll(c: Context, list: List<Reminder>) {
        val am = alarms(c)
        val exact = exactAllowed(c)
        for (r in list) {
            val pi = pending(c, r)
            if (exact) am.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, r.atMs, pi)
            else am.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, r.atMs, pi)
        }
    }

    fun cancel(c: Context, r: Reminder) {
        alarms(c).cancel(pending(c, r))
    }
}
