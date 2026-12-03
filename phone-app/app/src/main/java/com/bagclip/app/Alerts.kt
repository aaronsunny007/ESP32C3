package com.bagclip.app

import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.location.Location
import android.location.LocationManager
import android.media.AudioAttributes
import android.media.MediaPlayer
import android.media.RingtoneManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.VibratorManager
import android.telephony.SmsManager
import android.util.Log

/**
 * The phone's half of the safety features:
 *
 *  - **Find my phone** — the clip asks, the phone plays the alarm tone and buzzes, even on
 *    silent (alarms are not silenced by the ringer switch), until the clip is tapped, the
 *    notification's Stop is pressed, or half a minute passes.
 *  - **SOS** — hold the pad for five seconds and, after a countdown you can stop on the
 *    clip, the phone texts your contact where you are.
 *  - **You forgot your bag!** — the clip goes quiet without saying it was off to sleep, so
 *    the phone buzzes and shows a notification. The clip beeps at the same time.
 *
 * Nothing here runs unless you have filled in the contact (SOS) or left the alert on.
 */
@SuppressLint("MissingPermission")
object Alerts {
    private const val TAG = "Alerts"
    private const val CHANNEL_LOUD = "bagclip_loud"
    private const val CHANNEL_QUIET = "bagclip_notes"
    private const val ID_RING = 1
    private const val ID_LEAVE = 2
    private const val ID_SOS = 3
    private const val ACTION_STOP = "com.bagclip.app.STOP_RINGING"
    private val main = Handler(Looper.getMainLooper())

    private lateinit var app: Context
    private var player: MediaPlayer? = null
    private var ringing = false
    // One Runnable, so removeCallbacks can actually find it again.
    private val ringTimeout = Runnable { stopRinging() }

    fun init(context: Context) {
        if (::app.isInitialized) return
        app = context.applicationContext
        val nm = app.getSystemService(NotificationManager::class.java)
        nm.createNotificationChannel(NotificationChannel(CHANNEL_LOUD, "Clip alerts",
            NotificationManager.IMPORTANCE_HIGH).apply {
            description = "Find my phone, SOS and \"you forgot your bag\""
            enableVibration(true)
        })
        nm.createNotificationChannel(NotificationChannel(CHANNEL_QUIET, "Clip messages",
            NotificationManager.IMPORTANCE_DEFAULT))
        val filter = IntentFilter(ACTION_STOP)
        val receiver = object : BroadcastReceiver() {
            override fun onReceive(c: Context, i: Intent) {
                stopRinging()
                ClipLink.control("ringstop")      // let the clip put its screen back
            }
        }
        if (Build.VERSION.SDK_INT >= 33) app.registerReceiver(receiver, filter, Context.RECEIVER_NOT_EXPORTED)
        else app.registerReceiver(receiver, filter)
    }

    /** What the clip sent us. See ClipLink.onEvent. */
    fun onClipEvent(event: String) {
        when (event) {
            "findphone" -> startRinging()
            "findphonestop" -> stopRinging()
            "sos" -> sendSos()
            "sleeping", "gone-asleep" -> {}                     // the clip said goodnight: all is well
            "gone" -> if (ClipData.leaveAlertOnPhone) forgottenBag()
        }
    }

    // ---------- find my phone ----------

    private fun startRinging() {
        if (ringing) return
        ringing = true
        notify(ID_RING, "Here's your phone!", "Your clip is looking for it. Tap the clip to stop.",
            CHANNEL_LOUD, stopAction = true)
        val uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_ALARM)
            ?: RingtoneManager.getDefaultUri(RingtoneManager.TYPE_RINGTONE)
        try {
            player = MediaPlayer().apply {
                setAudioAttributes(AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_ALARM)                 // alarms ignore silent mode
                    .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                    .build())
                setDataSource(app, uri)
                isLooping = true
                prepare()
                start()
            }
        } catch (e: Exception) {
            Log.w(TAG, "can't play the alarm tone", e)
        }
        buzz(longArrayOf(0, 600, 400), repeat = true)
        main.postDelayed(ringTimeout, 30_000)
    }

    private fun stopRinging() {
        if (!ringing) return
        ringing = false
        main.removeCallbacks(ringTimeout)
        try { player?.stop(); player?.release() } catch (_: Exception) {}
        player = null
        vibrator()?.cancel()
        app.getSystemService(NotificationManager::class.java).cancel(ID_RING)
    }

    // ---------- you forgot your bag ----------

    private fun forgottenBag() {
        // Switching Bluetooth off drops the clip too: that isn't a forgotten bag.
        val bt = (app.getSystemService(Context.BLUETOOTH_SERVICE) as? android.bluetooth.BluetoothManager)?.adapter
        if (bt == null || !bt.isEnabled) return
        notify(ID_LEAVE, "You forgot your bag!", "Your Bag Clip is out of range.", CHANNEL_LOUD)
        buzz(longArrayOf(0, 400, 200, 400, 200, 400), repeat = false)
    }

    // ---------- SOS ----------

    /** The clip's countdown has run out: find out where we are and text the contact. */
    private fun sendSos() {
        val number = ClipData.sosNumber.trim()
        if (number.isEmpty()) {
            ClipLink.control("sosfail")
            notify(ID_SOS, "SOS: no contact saved", "Open Bag Clip and add a phone number for SOS.", CHANNEL_LOUD)
            return
        }
        val where = place()
        val text = buildString {
            append("SOS from my Bag Clip. I need help.")
            if (where != null) append(" I'm at https://maps.google.com/?q=${where.first},${where.second}")
            else append(" My phone couldn't work out where I am.")
        }
        val sent = try {
            if (app.checkSelfPermission(android.Manifest.permission.SEND_SMS) != PackageManager.PERMISSION_GRANTED) {
                false
            } else {
                val sms = if (Build.VERSION.SDK_INT >= 31) app.getSystemService(SmsManager::class.java)
                          else @Suppress("DEPRECATION") SmsManager.getDefault()
                sms.sendTextMessage(number, null, text, null, null)
                true
            }
        } catch (e: Exception) {
            Log.w(TAG, "SOS text failed", e)
            false
        }
        ClipLink.control(if (sent) "sosok" else "sosfail")
        if (sent) {
            notify(ID_SOS, "SOS sent", "Texted ${ClipData.sosName.ifEmpty { number }} where you are.", CHANNEL_LOUD)
        } else {
            // Without permission to text by itself, open a ready-made message instead.
            notify(ID_SOS, "SOS could not be sent", "Tap to send it yourself.", CHANNEL_LOUD,
                tapIntent = Intent(Intent.ACTION_SENDTO, android.net.Uri.parse("smsto:$number")).apply {
                    putExtra("sms_body", text)
                    addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                })
        }
        buzz(longArrayOf(0, 200, 100, 200, 100, 600), repeat = false)
    }

    /** The last place the phone knows about: no new GPS fix, so it answers straight away. */
    private fun place(): Pair<Double, Double>? {
        val fine = app.checkSelfPermission(android.Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED
        val coarse = app.checkSelfPermission(android.Manifest.permission.ACCESS_COARSE_LOCATION) == PackageManager.PERMISSION_GRANTED
        if (!fine && !coarse) return null
        val lm = app.getSystemService(LocationManager::class.java) ?: return null
        var best: Location? = null
        for (provider in lm.getProviders(true)) {
            val l = try { lm.getLastKnownLocation(provider) } catch (e: Exception) { null } ?: continue
            if (best == null || l.time > best!!.time) best = l
        }
        val l = best ?: return null
        // Locale.US so the numbers always come out with a dot, whatever the phone's language.
        return Pair(String.format(java.util.Locale.US, "%.5f", l.latitude).toDouble(),
                    String.format(java.util.Locale.US, "%.5f", l.longitude).toDouble())
    }

    // ---------- small helpers ----------

    private fun vibrator(): Vibrator? =
        if (Build.VERSION.SDK_INT >= 31)
            app.getSystemService(VibratorManager::class.java)?.defaultVibrator
        else @Suppress("DEPRECATION") app.getSystemService(Vibrator::class.java)

    private fun buzz(pattern: LongArray, repeat: Boolean) {
        val v = vibrator() ?: return
        try {
            v.vibrate(VibrationEffect.createWaveform(pattern, if (repeat) 0 else -1))
        } catch (e: Exception) {
            Log.w(TAG, "vibrate", e)
        }
    }

    private fun notify(id: Int, title: String, text: String, channel: String,
                       stopAction: Boolean = false, tapIntent: Intent? = null) {
        if (Build.VERSION.SDK_INT >= 33 &&
            app.checkSelfPermission(android.Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) return
        val flags = PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        val open = tapIntent ?: Intent(app, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        val b = Notification.Builder(app, channel)
            .setSmallIcon(R.drawable.ic_clip)
            .setContentTitle(title)
            .setContentText(text)
            .setAutoCancel(true)
            .setContentIntent(PendingIntent.getActivity(app, id, open, flags))
        if (stopAction) {
            val stop = PendingIntent.getBroadcast(app, 99, Intent(ACTION_STOP).setPackage(app.packageName), flags)
            b.addAction(Notification.Action.Builder(null as android.graphics.drawable.Icon?, "Stop", stop).build())
        }
        app.getSystemService(NotificationManager::class.java).notify(id, b.build())
    }
}
