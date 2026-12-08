package com.bagclip.app

import android.app.AlarmManager
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.os.Build
import java.util.TimeZone

/** A reminder: at [atMs] (real time) it goes off on the phone and on the clip. */
data class Reminder(val id: Int, val atMs: Long, val text: String)

/**
 * The reminders the user sets in the app, kept on the phone. The list is copied to the clip
 * (syncToClip), which beeps and shows the message even when the phone is away.
 */
object Reminders {
    const val MAX = 8          // the clip keeps this many
    const val TEXT_MAX = 24    // the clip's font only has plain letters and numbers
    private const val PREFS = "reminders"

    private fun prefs(c: Context) = c.getSharedPreferences(PREFS, Context.MODE_PRIVATE)

    /** The reminders still to come, soonest first. Past ones are dropped. */
    fun upcoming(c: Context, now: Long = System.currentTimeMillis()): List<Reminder> {
        val all = read(c)
        val future = all.filter { it.atMs > now }.sortedBy { it.atMs }
        if (future.size != all.size) write(c, future)
        return future
    }

    /** Adds one; null when the list is full. [text] is cleaned for the clip's font. */
    fun add(c: Context, atMs: Long, text: String): Reminder? {
        val list = upcoming(c)
        if (list.size >= MAX) return null
        val id = prefs(c).getInt("nextId", 1)
        prefs(c).edit().putInt("nextId", id + 1).apply()
        val r = Reminder(id, atMs, MediaListener.clean(text.trim()).take(TEXT_MAX))
        write(c, list + r)
        return r
    }

    fun remove(c: Context, id: Int) {
        write(c, read(c).filter { it.id != id })
    }

    /** Sends the upcoming list to the clip: one "<clock seconds>|<message>" per line. */
    fun syncToClip(c: Context) {
        ClipLink.init(c.applicationContext)
        val tz = TimeZone.getDefault()
        val text = upcoming(c).joinToString("\n") { r ->
            // The clip's clock is the phone's local time in seconds (as in MediaListener.localTime).
            val localSecs = (r.atMs + tz.getOffset(r.atMs)) / 1000
            "$localSecs|${r.text}"
        }
        ClipLink.sendReminders(text.toByteArray(Charsets.US_ASCII))
    }

    private fun read(c: Context): List<Reminder> {
        val raw = prefs(c).getString("list", "") ?: ""
        return raw.lines().mapNotNull { line ->
            val p = line.split('\t')
            val id = p.getOrNull(0)?.toIntOrNull()
            val at = p.getOrNull(1)?.toLongOrNull()
            if (p.size == 3 && id != null && at != null) Reminder(id, at, p[2]) else null
        }
    }

    private fun write(c: Context, list: List<Reminder>) {
        prefs(c).edit()
            .putString("list", list.joinToString("\n") { "${it.id}\t${it.atMs}\t${it.text}" })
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
