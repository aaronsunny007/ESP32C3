package com.bagclip.app

import android.Manifest
import android.app.Notification
import android.app.NotificationManager
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build

/**
 * Fires when a reminder is due: shows the phone notification, then either takes a one-off
 * reminder off the phone's list or moves a repeating one on to its next time (and sets its
 * alarm again). The clip beeps on its own (it has the list too).
 */
class ReminderReceiver : BroadcastReceiver() {
    override fun onReceive(c: Context, i: Intent) {
        val id = i.getIntExtra("id", -1)
        val text = i.getStringExtra("text") ?: return
        ReminderAlarms.channel(c)
        val allowed = Build.VERSION.SDK_INT < 33 ||
            c.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED
        if (allowed) {
            val n = Notification.Builder(c, ReminderAlarms.CHANNEL)
                .setSmallIcon(c.applicationInfo.icon)
                .setContentTitle("Reminder")
                .setContentText(text)
                .setAutoCancel(true)
                .build()
            c.getSystemService(NotificationManager::class.java).notify(10_000 + id, n)
        }
        Reminders.fired(c, id)?.let { ReminderAlarms.scheduleAll(c, listOf(it)) }
        Reminders.syncToClip(c)
    }
}
