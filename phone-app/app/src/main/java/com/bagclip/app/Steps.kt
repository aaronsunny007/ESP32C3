package com.bagclip.app

import android.content.Context
import android.content.pm.PackageManager
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.util.Log
import java.util.Calendar

/**
 * Today's steps, read from the phone's own step counter and sent to the clip, where the
 * panda dances when you reach the day's goal.
 *
 * The phone's counter counts from the last reboot, so the first reading of the day is
 * remembered as the day's starting point. Needs the "physical activity" permission
 * (Android 10 and newer); without it the clip simply shows no step count. A step counter
 * wired to the clip itself (config.h STEP_SENSOR) takes over if you fit one.
 */
object Steps : SensorEventListener {
    private const val TAG = "Steps"
    private lateinit var app: Context
    private var sensors: SensorManager? = null
    private var listening = false
    private var sinceBoot = -1L          // the sensor's running total
    private var dayBase = -1L            // what it read at the start of today
    private var day = -1
    private var lastSent = 0L
    private var lastSentCount = -1L

    fun granted(c: Context): Boolean =
        android.os.Build.VERSION.SDK_INT < 29 ||
            c.checkSelfPermission(android.Manifest.permission.ACTIVITY_RECOGNITION) == PackageManager.PERMISSION_GRANTED

    fun start(context: Context) {
        app = context.applicationContext
        if (listening || !granted(app)) return
        val prefs = app.getSharedPreferences("steps", Context.MODE_PRIVATE)
        dayBase = prefs.getLong("base", -1)
        day = prefs.getInt("day", -1)
        sensors = app.getSystemService(SensorManager::class.java)
        val sensor = sensors?.getDefaultSensor(Sensor.TYPE_STEP_COUNTER)
        if (sensor == null) {
            Log.i(TAG, "this phone has no step counter")
            return
        }
        listening = sensors?.registerListener(this, sensor, SensorManager.SENSOR_DELAY_NORMAL) == true
    }

    fun stop() {
        if (!listening) return
        sensors?.unregisterListener(this)
        listening = false
    }

    fun today(): Long =
        if (sinceBoot < 0 || dayBase < 0) -1 else (sinceBoot - dayBase).coerceAtLeast(0)

    fun summary(c: Context): String = when {
        !granted(c) -> "Steps are off (allow \"physical activity\" to count them)."
        today() < 0 -> "Waiting for the phone's step counter…"
        else -> "${today()} steps today"
    }

    override fun onSensorChanged(e: SensorEvent) {
        if (e.sensor.type != Sensor.TYPE_STEP_COUNTER) return
        sinceBoot = e.values[0].toLong()
        val today = Calendar.getInstance().get(Calendar.DAY_OF_YEAR)
        // A new day (or a phone that has rebooted) starts the count again.
        if (day != today || dayBase < 0 || dayBase > sinceBoot) {
            day = today
            dayBase = sinceBoot
            app.getSharedPreferences("steps", Context.MODE_PRIVATE).edit()
                .putLong("base", dayBase).putInt("day", day).apply()
        }
        sendIfDue()
    }

    override fun onAccuracyChanged(s: Sensor?, accuracy: Int) {}

    /** The clip doesn't need every step: a count every two minutes, or 50 steps on. */
    fun sendIfDue(force: Boolean = false) {
        val n = today()
        if (n < 0) return
        val now = System.currentTimeMillis()
        if (!force && lastSentCount >= 0 && now - lastSent < 120_000 && n - lastSentCount < 50) return
        if (ClipLink.sendData("steps", "n=$n")) {
            lastSent = now
            lastSentCount = n
        }
    }
}
