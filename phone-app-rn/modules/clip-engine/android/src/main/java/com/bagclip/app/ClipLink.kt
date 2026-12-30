package com.bagclip.app

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.BluetoothStatusCodes
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.SharedPreferences
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.util.Log
import java.util.UUID

/**
 * The Bluetooth LE connection to the clip. One shared instance for the whole app: the
 * media listener feeds it songs, the React Native screens (through ClipEngineModule) show
 * its state.
 *
 * Android allows one GATT operation at a time, so every read/write goes through a small
 * queue that moves on when the previous one completes. Everything runs on the main thread.
 */
@SuppressLint("MissingPermission")   // every call is guarded by hasPermission() / try-catch
object ClipLink {
    private const val TAG = "ClipLink"
    private const val MAX_WRITE_RETRIES = 2
    private fun uuid(n: Int) = UUID.fromString("b4c1a00$n-6f1a-4a8e-9c3e-2f5d7a0e1c00")
    val SERVICE: UUID = uuid(0)
    private val SETTINGS = uuid(2)
    private val CONTROL = uuid(3)
    private val STATUS = uuid(4)
    private val NOW = uuid(5)
    private val ART = uuid(6)
    private val BUTTONS = uuid(7)
    private val REMINDERS = uuid(8)
    // Firmware update (FirmwareUpdate.kt). Written out in full: the uuid() helper only fits one digit.
    private val OTA: UUID = UUID.fromString("b4c1a009-6f1a-4a8e-9c3e-2f5d7a0e1c00")
    private val OTA_STATUS: UUID = UUID.fromString("b4c1a00a-6f1a-4a8e-9c3e-2f5d7a0e1c00")
    private val CCCD: UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")

    private lateinit var app: Context
    private lateinit var prefs: SharedPreferences
    private val main = Handler(Looper.getMainLooper())
    private var gatt: BluetoothGatt? = null
    private var discovered = false            // services found
    private var ready = false                 // services found, bonded, listening for taps

    /** One GATT operation: [start] returns false if it could not be started. [done] gets the result. */
    private class Op(val start: () -> Boolean, val done: (Boolean) -> Unit)
    private val ops = ArrayDeque<Op>()
    private var busy = false
    private var currentDone: ((Boolean) -> Unit)? = null   // callback for the operation in flight
    // Operations we gave up on (timed out) whose replies may still arrive. Those replies are
    // ignored so they can't clear the flag for the operation that is running now.
    private var staleReplies = 0

    /** Latest value for a characteristic that hasn't been acknowledged yet. */
    private class Outbox(val id: UUID) {
        var pending: ByteArray? = null     // newest value waiting to be written
        var sent: ByteArray? = null        // the value in the write currently in flight
        var tries = 0                      // retries for [pending] so far
        var queued = false                 // a write op for this characteristic is in the queue
        fun reset() { pending = null; sent = null; tries = 0; queued = false }
    }
    private val nowBox = Outbox(NOW)
    private val artBox = Outbox(ART)
    private val remBox = Outbox(REMINDERS)

    private var lastNow: String? = null       // what the clip has now (re-sent after reconnecting)
    private var lastArt: ByteArray? = null
    private var lastReminders: ByteArray? = null   // the upcoming reminders, re-sent after reconnecting

    /** Taps on the clip: "toggle", "play", "pause", "next", "prev", "refresh". */
    var onButton: ((String) -> Unit)? = null
    /** Called (main thread) when the link goes down while a firmware update is in progress. */
    var onLinkLost: (() -> Unit)? = null
    private var readResult: ByteArray? = null   // value of the last OTA status read
    /** Called (on the main thread) whenever anything the screens show changes. */
    val listeners = mutableSetOf<() -> Unit>()
    fun notifyChange() { listeners.toList().forEach { it() } }

    var state = "Not set up"
        private set
    /** Short machine-readable form of [state] for the screens: unset, noperm, btoff, searching,
     *  connecting, pairing, pairfail, connected, asleep, error. Kept as a string because the
     *  React Native screens switch on it. */
    var phase = "unset"
        private set
    /** False if the clip accepted the connection but won't send taps (its tap channel couldn't be
     *  switched on). The connection stays up; the screen warns the user. */
    var tapsAvailable = true
        private set
    var clipSettings: String? = null           // "brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2"
        private set
    /** The clip's Status characteristic: "fw=3.2.0\nmode=ble\nbat=80\nmv=3950\nusb=0\n…" */
    var clipStatus: String? = null
        private set
    /** The 128-byte thumbnail the clip has (or is about to get); empty = no art. */
    val art: ByteArray? get() = lastArt
    val isReady: Boolean get() = ready
    private var statusWanted = false          // the app is on screen: keep the Status value fresh

    fun init(context: Context) {
        if (::app.isInitialized) return
        app = context.applicationContext
        prefs = app.getSharedPreferences("clip", Context.MODE_PRIVATE)
        val filter = IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED).apply {
            addAction(BluetoothAdapter.ACTION_STATE_CHANGED)
        }
        val receiver = object : BroadcastReceiver() {
            override fun onReceive(c: Context, i: Intent) = onBroadcast(i)
        }
        if (Build.VERSION.SDK_INT >= 33) app.registerReceiver(receiver, filter, Context.RECEIVER_EXPORTED)
        else app.registerReceiver(receiver, filter)
        connect()
    }

    val address: String? get() = if (::prefs.isInitialized) prefs.getString("address", null) else null

    fun hasPermission(): Boolean = Permissions.bluetoothGranted(app)

    private fun adapter(): BluetoothAdapter? =
        (app.getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager).adapter

    private fun setState(s: String, p: String) {
        if (s == state && p == phase) return
        state = s
        phase = p
        Log.i(TAG, s)
        notifyChange()
    }

    /** Remember a clip found by the scan and pair with it (the phone asks for the PIN). */
    fun use(device: BluetoothDevice) {
        prefs.edit().putString("address", device.address).apply()
        close()
        try {
            if (device.bondState == BluetoothDevice.BOND_NONE) device.createBond()
        } catch (e: SecurityException) { Log.w(TAG, "createBond", e) }
        connect()
    }

    fun forget() {
        prefs.edit().remove("address").apply()
        close()
        clipSettings = null
        clipStatus = null
        setState("Not set up", "unset")
        // Removing the pairing needs a hidden API, so the screen asks the user to do it
        // in Bluetooth settings if they want to pair a different clip.
        Log.i(TAG, "forgot the clip")
    }

    /** Connects (and keeps reconnecting in the background) to the saved clip. */
    fun connect() {
        if (gatt != null || !::app.isInitialized) return
        val addr = address ?: return setState("Not set up", "unset")
        if (!hasPermission()) return setState("Needs Bluetooth permission", "noperm")
        val ad = adapter()
        if (ad == null || !ad.isEnabled) return setState("Bluetooth is off", "btoff")
        setState("Looking for the clip…", "searching")
        try {
            val dev = ad.getRemoteDevice(addr)
            // autoConnect = true: Android waits in the background and connects whenever the
            // clip is in range and awake, using little power on the phone.
            gatt = dev.connectGatt(app, true, callback, BluetoothDevice.TRANSPORT_LE)
        } catch (e: Exception) {
            Log.w(TAG, "connectGatt", e)
            setState("Can't connect: ${e.message}", "error")
        }
    }

    private fun close() {
        val inFlight = currentDone != null || ops.isNotEmpty()
        discovered = false
        ready = false
        ops.clear()
        busy = false
        currentDone = null
        staleReplies = 0
        // Forget half-sent updates too, or the next song would think it's "already queued"
        // and never be sent. lastNow/lastArt are re-sent after reconnecting.
        nowBox.reset()
        artBox.reset()
        remBox.reset()
        main.removeCallbacks(watchdog)
        main.removeCallbacks(mtuTimeout)
        try { gatt?.close() } catch (_: SecurityException) {}
        gatt = null
        if (inFlight) main.post { onLinkLost?.invoke() }
    }

    private fun reconnectSoon() {
        close()
        main.postDelayed({ connect() }, 2000)
    }

    private fun onBroadcast(i: Intent) {
        when (i.action) {
            BluetoothAdapter.ACTION_STATE_CHANGED -> {
                when (i.getIntExtra(BluetoothAdapter.EXTRA_STATE, -1)) {
                    BluetoothAdapter.STATE_ON -> connect()
                    BluetoothAdapter.STATE_OFF -> { close(); setState("Bluetooth is off", "btoff") }
                }
            }
            BluetoothDevice.ACTION_BOND_STATE_CHANGED -> {
                val dev: BluetoothDevice? = if (Build.VERSION.SDK_INT >= 33)
                    i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE, BluetoothDevice::class.java)
                else @Suppress("DEPRECATION") i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE)
                if (dev?.address != address) return
                when (i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, -1)) {
                    BluetoothDevice.BOND_BONDING -> setState("Pairing: type the PIN shown on the clip", "pairing")
                    BluetoothDevice.BOND_BONDED -> if (discovered && !ready) startSession()
                    BluetoothDevice.BOND_NONE -> if (!ready) setState("Pairing failed or cancelled. Tap Find my clip to try again", "pairfail")
                }
            }
        }
    }

    // ---------- sending ----------

    /** Newline-separated key=value lines; see PROJECT.md "Bluetooth protocol". */
    fun sendNowPlaying(text: String) {
        lastNow = text
        if (!ready) return
        post(nowBox, text.toByteArray())
    }

    /** 128-byte thumbnail from [ArtDither], or an empty array for "no art". */
    fun sendArt(bytes: ByteArray) {
        lastArt = bytes
        if (ready) post(artBox, bytes)
        notifyChange()
    }

    /** The upcoming reminders: "<clock seconds>|<message>|<repeat minutes>|<sound>" per line (see Reminders.syncToClip). Sent again on every reconnect. */
    fun sendReminders(bytes: ByteArray) {
        lastReminders = bytes
        if (!ready) return
        post(remBox, bytes)
    }

    /** Ring my clip: it beeps loudly (even with its sound off) until tapped, or [on] = false stops it. */
    fun ring(on: Boolean): Boolean {
        if (!ready) return false
        enqueue { write(CONTROL, (if (on) "ring" else "ringstop").toByteArray()) }
        return true
    }

    /** While the app is on screen, follow the clip's battery and firmware (Status
     *  notifications, at most every 2 s); off in the background to save power on both sides. */
    fun watchStatus(on: Boolean) {
        if (on == statusWanted) return
        statusWanted = on
        if (!ready) return
        enqueue { setNotify(STATUS, on) }
        if (on) enqueue { read(STATUS) }
    }

    // ---------- firmware update (see FirmwareUpdate.kt) ----------

    /** The clip has the update characteristic (firmware 3.5.0 or newer). */
    val hasFirmwareUpdate: Boolean get() = char(OTA) != null

    /** Writes one firmware request (ota.cpp); [done] gets whether the write was acknowledged. */
    fun firmwareWrite(data: ByteArray, done: (Boolean) -> Unit) {
        enqueue(done = done) { write(OTA, data) }
    }

    /** Reads the update status ("ready", "receiving 4096", "err …"); null if the read failed. */
    fun firmwareStatus(done: (String?) -> Unit) {
        enqueue(done = { ok -> done(if (ok) readResult?.let { String(it) } else null) }) { read(OTA_STATUS) }
    }

    fun saveSettings(text: String): Boolean {
        if (!ready) return false
        enqueue { write(SETTINGS, text.toByteArray()) }
        enqueue { read(SETTINGS) }
        return true
    }

    // ---------- GATT plumbing ----------

    /** Adds an operation to the queue. [done] gets whether it succeeded (false if it never started). */
    private fun enqueue(done: (Boolean) -> Unit = {}, start: () -> Boolean) {
        ops.addLast(Op(start, done))
        drive()
    }

    private val watchdog = Runnable {
        Log.w(TAG, "operation timed out")
        if (busy) {
            staleReplies++        // its reply may still arrive later; ignore it then
            busy = false
            val done = currentDone
            currentDone = null
            done?.invoke(false)
        }
        drive()
    }

    // If the phone never answers the MTU request, carry on with service discovery anyway
    // instead of sitting on "Connecting…".
    private val mtuTimeout = Runnable {
        Log.w(TAG, "MTU request timed out")
        busy = false
        try { gatt?.discoverServices() } catch (_: SecurityException) {}
    }

    private fun drive() {
        while (!busy && ops.isNotEmpty()) {
            val op = ops.removeFirst()
            val started = try { op.start() } catch (e: SecurityException) { false }
            if (started) {
                busy = true
                currentDone = op.done
                main.removeCallbacks(watchdog)
                main.postDelayed(watchdog, 10_000)
            } else {
                op.done(false)
            }
        }
    }

    private fun opDone(ok: Boolean) {
        if (staleReplies > 0) { staleReplies--; return }
        main.removeCallbacks(watchdog)
        busy = false
        val done = currentDone
        currentDone = null
        done?.invoke(ok)
        drive()
    }

    /** Sends [bytes] as the newest value for [box]. Older values still waiting are replaced. */
    private fun post(box: Outbox, bytes: ByteArray) {
        box.pending = bytes
        box.tries = 0
        flush(box)
    }

    private fun flush(box: Outbox) {
        if (box.queued || box.pending == null) return
        box.queued = true
        // Sends whatever is newest when the operation actually starts.
        enqueue(done = { ok -> finishWrite(box, ok) }) {
            val bytes = box.pending
            if (bytes == null) false else {
                box.sent = bytes
                write(box.id, bytes)
            }
        }
    }

    private fun finishWrite(box: Outbox, ok: Boolean) {
        box.queued = false
        val pending = box.pending ?: return
        when {
            ok && pending === box.sent -> box.pending = null           // delivered
            ok -> { box.tries = 0; flush(box) }                        // a newer value arrived meanwhile
            box.tries < MAX_WRITE_RETRIES -> { box.tries++; flush(box) }
            else -> { Log.w(TAG, "giving up on a write to ${box.id}"); box.pending = null }
        }
    }

    private fun char(id: UUID): BluetoothGattCharacteristic? = gatt?.getService(SERVICE)?.getCharacteristic(id)

    @Suppress("DEPRECATION")
    private fun write(id: UUID, data: ByteArray): Boolean {
        val g = gatt ?: return false
        val c = char(id) ?: return false
        val type = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT   // with response: ordered, long writes work
        return if (Build.VERSION.SDK_INT >= 33) {
            g.writeCharacteristic(c, data, type) == BluetoothStatusCodes.SUCCESS
        } else {
            c.writeType = type
            c.value = data
            g.writeCharacteristic(c)
        }
    }

    private fun read(id: UUID): Boolean {
        val g = gatt ?: return false
        val c = char(id) ?: return false
        return g.readCharacteristic(c)
    }

    @Suppress("DEPRECATION")
    private fun setNotify(id: UUID, on: Boolean): Boolean {
        val g = gatt ?: return false
        val c = char(id) ?: return false
        g.setCharacteristicNotification(c, on)
        val d = c.getDescriptor(CCCD) ?: return false
        val v = if (on) BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE else BluetoothGattDescriptor.DISABLE_NOTIFICATION_VALUE
        return if (Build.VERSION.SDK_INT >= 33) {
            g.writeDescriptor(d, v) == BluetoothStatusCodes.SUCCESS
        } else {
            d.value = v
            g.writeDescriptor(d)
        }
    }

    /** After connecting and pairing: listen for taps, read settings, send the current song. */
    private fun startSession() {
        val g = gatt ?: return
        if (g.device.bondState != BluetoothDevice.BOND_BONDED) {
            setState("Pairing: type the PIN shown on the clip", "pairing")
            g.device.createBond()
            return   // continues from the BOND_BONDED broadcast
        }
        enqueue(done = { ok ->
            // Without this the clip still works for songs, but taps and their warning matter to the user.
            tapsAvailable = ok
            if (!ok) Log.w(TAG, "tap notifications not available")
            notifyChange()
        }) { setNotify(BUTTONS, true) }
        enqueue { read(SETTINGS) }
        if (statusWanted) {
            enqueue { setNotify(STATUS, true) }
            enqueue { read(STATUS) }
        }
        enqueue {
            ready = true
            setState("Connected", "connected")
            // No requestConnectionPriority here: the clip asks for its own slow, low-power
            // connection after pairing, and a request from the phone would override it.
            lastNow?.let { sendNowPlaying(it) }
            lastArt?.let { sendArt(it) }
            lastReminders?.let { sendReminders(it) }
            onButton?.invoke("refresh")   // the listener sends a fresh update
            false
        }
    }

    private val callback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            main.post {
                if (g != gatt) return@post
                if (newState == BluetoothProfile.STATE_CONNECTED) {
                    setState("Connecting…", "connecting")
                    busy = true
                    main.postDelayed(mtuTimeout, 5_000)
                    if (!g.requestMtu(247)) { main.removeCallbacks(mtuTimeout); busy = false; g.discoverServices() }
                } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                    if (address == null) setState("Not set up", "unset") else setState("Clip asleep or out of range", "asleep")
                    reconnectSoon()
                }
            }
        }

        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            main.post {
                if (g != gatt) return@post
                main.removeCallbacks(mtuTimeout)
                busy = false
                g.discoverServices()
            }
        }

        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            main.post {
                if (g != gatt) return@post
                if (g.getService(SERVICE) == null) {
                    setState("That device isn't a Bag Clip", "error")
                    return@post
                }
                discovered = true
                startSession()
            }
        }

        override fun onCharacteristicWrite(g: BluetoothGatt, c: BluetoothGattCharacteristic, status: Int) {
            main.post {
                if (status != BluetoothGatt.GATT_SUCCESS) Log.w(TAG, "write ${c.uuid} failed: $status")
                opDone(status == BluetoothGatt.GATT_SUCCESS)
            }
        }

        override fun onDescriptorWrite(g: BluetoothGatt, d: BluetoothGattDescriptor, status: Int) {
            main.post { opDone(status == BluetoothGatt.GATT_SUCCESS) }
        }

        override fun onCharacteristicRead(g: BluetoothGatt, c: BluetoothGattCharacteristic, value: ByteArray, status: Int) {
            main.post { gotRead(c.uuid, value, status) }
        }

        @Deprecated("Android 12 and older")
        override fun onCharacteristicRead(g: BluetoothGatt, c: BluetoothGattCharacteristic, status: Int) {
            if (Build.VERSION.SDK_INT >= 33) return
            @Suppress("DEPRECATION") val v = c.value ?: ByteArray(0)
            main.post { gotRead(c.uuid, v, status) }
        }

        override fun onCharacteristicChanged(g: BluetoothGatt, c: BluetoothGattCharacteristic, value: ByteArray) {
            main.post { gotNotify(c.uuid, value) }
        }

        @Deprecated("Android 12 and older")
        override fun onCharacteristicChanged(g: BluetoothGatt, c: BluetoothGattCharacteristic) {
            if (Build.VERSION.SDK_INT >= 33) return
            @Suppress("DEPRECATION") val v = c.value ?: ByteArray(0)
            main.post { gotNotify(c.uuid, v) }
        }
    }

    private fun gotRead(id: UUID, value: ByteArray, status: Int) {
        val ok = status == BluetoothGatt.GATT_SUCCESS
        if (ok && id == SETTINGS) {
            clipSettings = String(value)
            notifyChange()
        }
        if (ok && id == STATUS) {
            clipStatus = String(value)
            notifyChange()
        }
        if (id == OTA_STATUS) readResult = if (ok) value else null
        opDone(ok)
    }

    private fun gotNotify(id: UUID, value: ByteArray) {
        if (id == BUTTONS) onButton?.invoke(String(value).trim())
        if (id == STATUS) { clipStatus = String(value); notifyChange() }
    }
}
