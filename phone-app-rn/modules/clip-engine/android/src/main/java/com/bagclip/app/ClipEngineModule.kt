package com.bagclip.app

import android.bluetooth.BluetoothAdapter
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.PowerManager
import android.provider.Settings
import android.util.Base64
import android.util.Log
import expo.modules.kotlin.modules.Module
import expo.modules.kotlin.modules.ModuleDefinition

/**
 * The bridge between the React Native screens and the engine ([ClipLink], [MediaListener],
 * [ClipScanner]). The engine keeps running without the screens: Android starts the music
 * listener on its own, and the listener keeps the Bluetooth link going.
 *
 * JS calls arrive on the JS thread; everything is handed to the main thread, where the
 * engine lives. Changes go back to JS as "onChange" events carrying a full snapshot.
 */
class ClipEngineModule : Module() {
    private val main = Handler(Looper.getMainLooper())

    private fun ctx(): Context? = appContext.reactContext?.applicationContext

    private val changed: () -> Unit = {
        try { sendEvent("onChange", snapshot()) } catch (e: Exception) { Log.w(TAG, "onChange", e) }
    }

    override fun definition() = ModuleDefinition {
        Name("ClipEngine")
        Events("onChange", "onScan", "onUpdate")

        OnCreate {
            main.post {
                val c = ctx() ?: return@post
                ClipLink.init(c)
                ClipLink.listeners.add(changed)
                ClipScanner.onResult = { result, detail ->
                    try { sendEvent("onScan", mapOf("result" to result, "detail" to detail)) } catch (_: Exception) {}
                }
                FirmwareUpdate.onProgress = { p ->
                    try {
                        sendEvent("onUpdate", mapOf(
                            "state" to p.state, "sent" to p.sent.toDouble(), "total" to p.total.toDouble(), "message" to p.message,
                        ))
                    } catch (_: Exception) {}
                }
                ClipLink.onLinkLost = { FirmwareUpdate.onLinkLost() }
                // Alarms are lost on reboot and after an update: set them again for what's still due.
                try { ReminderAlarms.scheduleAll(c, Reminders.upcoming(c)) } catch (e: Exception) { Log.w(TAG, "reminders", e) }
            }
        }

        OnDestroy {
            main.post {
                ClipLink.listeners.remove(changed)
                ClipScanner.onResult = null
                ClipScanner.stop()
                ClipLink.watchStatus(false)
            }
        }

        // Screen visible: reconnect if needed, follow the clip's battery. Hidden: stop the
        // scan and the battery updates; the song keeps flowing to the clip regardless.
        OnActivityEntersForeground {
            main.post {
                val c = ctx() ?: return@post
                ClipLink.init(c)
                ClipLink.connect()
                MediaListener.rebindIfNeeded(c)
                ClipLink.watchStatus(true)
                changed()
            }
        }

        OnActivityEntersBackground {
            main.post {
                ClipScanner.stop()
                ClipLink.watchStatus(false)
            }
        }

        Function("getSnapshot") { snapshot() }

        Function("refresh") {
            main.post {
                val c = ctx() ?: return@post
                ClipLink.init(c)
                ClipLink.connect()
                MediaListener.rebindIfNeeded(c)
                ClipLink.watchStatus(true)
                changed()
            }
        }

        Function("startScan") { main.post { ctx()?.let { ClipScanner.start(it) } } }
        Function("stopScan") { main.post { ClipScanner.stop() } }
        Function("forget") { main.post { ClipScanner.stop(); ClipLink.forget() } }

        Function("ring") { on: Boolean ->
            if (!ClipLink.isReady) return@Function false
            main.post { ClipLink.ring(on) }
            true
        }

        // ---------- firmware update (FirmwareUpdate.kt) ----------

        // Reads the file and checks it; rejects with a sentence for the user if it isn't a Bag Clip image.
        AsyncFunction("inspectFirmware") { uri: String ->
            val c = ctx() ?: throw IllegalStateException("The app isn't ready yet. Try again.")
            val img = FirmwareUpdate.inspect(c, uri)
            mapOf("version" to img.version, "oled" to img.oled, "size" to img.bytes.size.toDouble())
        }

        // Progress comes through the onUpdate event. Returns false only if the start was refused outright.
        Function("startFirmwareUpdate") { uri: String ->
            val c = ctx() ?: return@Function false
            FirmwareUpdate.start(c, uri)
        }

        Function("cancelFirmwareUpdate") {
            FirmwareUpdate.cancel()
            true
        }

        Function("saveSettings") { text: String ->
            if (!ClipLink.isReady) return@Function false
            main.post { ClipLink.saveSettings(text) }
            true
        }

        // ---------- reminders ----------

        Function("getReminders") {
            val c = ctx() ?: return@Function emptyList<Map<String, Any?>>()
            Reminders.upcoming(c).map { reminderMap(it) }
        }

        // Returns the saved reminder, or null when the list is full or the time is past.
        Function("addReminder") { atMs: Double, text: String, repeatMin: Int, sound: Boolean ->
            val c = ctx() ?: return@Function null
            val now = System.currentTimeMillis()
            val at = atMs.toLong()
            if (at <= now) return@Function null
            if (repeatMin != 0 && (repeatMin < Reminders.MIN_REPEAT_MIN || repeatMin > Reminders.MAX_REPEAT_MIN)) return@Function null
            val r = Reminders.add(c, at, text, repeatMin, sound) ?: return@Function null
            ReminderAlarms.channel(c)
            ReminderAlarms.scheduleAll(c, listOf(r))
            main.post { Reminders.syncToClip(c) }
            reminderMap(r)
        }

        Function("removeReminder") { id: Int ->
            val c = ctx() ?: return@Function false
            Reminders.upcoming(c).firstOrNull { it.id == id }?.let { ReminderAlarms.cancel(c, it) }
            Reminders.remove(c, id)
            main.post { Reminders.syncToClip(c) }
            true
        }

        // Exact alarms need the user's permission on Android 12+; without it reminders can be late.
        Function("canScheduleExact") { ctx()?.let { ReminderAlarms.exactAllowed(it) } ?: false }

        Function("openExactAlarmSettings") {
            val c = ctx() ?: return@Function false
            launch(Intent(Settings.ACTION_REQUEST_SCHEDULE_EXACT_ALARM, Uri.parse("package:${c.packageName}")))
        }

        // ---------- system screens ----------

        Function("openMusicAccess") {
            val c = ctx() ?: return@Function false
            val me = ComponentName(c, MediaListener::class.java)
            // Android 11+: straight to Bag Clip's own switch instead of the whole list.
            (Build.VERSION.SDK_INT >= 30 && launch(
                Intent(Settings.ACTION_NOTIFICATION_LISTENER_DETAIL_SETTINGS)
                    .putExtra(Settings.EXTRA_NOTIFICATION_LISTENER_COMPONENT_NAME, me.flattenToString()))) ||
                launch(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))
        }

        // App info: where Android 13+ hides "Allow restricted settings" (⋮, top right).
        Function("openAppInfo") {
            val c = ctx() ?: return@Function false
            launch(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:${c.packageName}")))
        }

        Function("openBatterySettings") {
            val c = ctx() ?: return@Function false
            @Suppress("BatteryLife")   // a personal, sideloaded app that must keep running
            val direct = Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:${c.packageName}"))
            launch(direct) || launch(Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS))
        }

        Function("enableBluetooth") {
            launch(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE)) || launch(Intent(Settings.ACTION_BLUETOOTH_SETTINGS))
        }

        Function("openBluetoothSettings") { launch(Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) }
        Function("openLocationSettings") { launch(Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS)) }
        Function("openUrl") { url: String -> launch(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
    }

    /** Opens a system screen; false if this phone has no such screen (or it was refused). */
    private fun reminderMap(r: Reminder): Map<String, Any?> = mapOf(
        "id" to r.id,
        "atMs" to r.atMs.toDouble(),
        "text" to r.text,
        "repeatMin" to r.repeatMin,
        "sound" to r.sound,
    )

    private fun launch(i: Intent): Boolean {
        val activity = appContext.currentActivity
        return try {
            if (activity != null) activity.startActivity(i)
            else ctx()?.startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) ?: return false
            true
        } catch (e: Exception) {
            Log.w(TAG, "can't open ${i.action}", e)
            false
        }
    }

    private fun snapshot(): Map<String, Any?> {
        val c = ctx()
        val art = ClipLink.art
        return mapOf(
            "phase" to ClipLink.phase,
            "stateText" to ClipLink.state,
            "tapsAvailable" to ClipLink.tapsAvailable,
            "address" to ClipLink.address,
            "scanning" to ClipScanner.scanning,
            "settings" to ClipLink.clipSettings,
            "status" to ClipLink.clipStatus,
            "bluetoothGranted" to (c?.let { Permissions.bluetoothGranted(it) } ?: false),
            "mediaGranted" to (c?.let { Permissions.mediaAccessGranted(it) } ?: false),
            "listenerRunning" to MediaListener.running,
            "batteryUnrestricted" to (c?.let { batteryUnrestricted(it) } ?: false),
            "locationNeeded" to (c?.let { ClipScanner.locationNeeded(it) } ?: false),
            "sdkInt" to Build.VERSION.SDK_INT,
            "hasTrack" to NowPlaying.has,
            "title" to NowPlaying.title,
            "artist" to NowPlaying.artist,
            "app" to NowPlaying.app,
            "next" to NowPlaying.next,
            "playing" to NowPlaying.playing,
            "posMs" to NowPlaying.posMs.toDouble(),
            "stampMs" to NowPlaying.stampMs.toDouble(),
            "durMs" to NowPlaying.durMs.toDouble(),
            // 128 bytes, the clip's 32x32 thumbnail; "" = no art
            "art" to (art?.let { Base64.encodeToString(it, Base64.NO_WRAP) } ?: ""),
        )
    }

    private fun batteryUnrestricted(c: Context): Boolean =
        (c.getSystemService(Context.POWER_SERVICE) as PowerManager).isIgnoringBatteryOptimizations(c.packageName)

    companion object {
        private const val TAG = "ClipEngine"
    }
}
