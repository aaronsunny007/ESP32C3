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
 * media listener feeds it songs, the screen shows its status.
 *
 * Android allows one GATT operation at a time, so every read/write goes through a small
 * queue that moves on when the previous one completes. Everything runs on the main thread.
 */
@SuppressLint("MissingPermission")   // every call is guarded by hasPermission(), guarded() or try-catch
object ClipLink {
    private const val TAG = "ClipLink"
    private const val PAIR_FAILED = "Pairing failed or cancelled. Tap Find my clip to try again"
    private fun uuid(n: Int) = UUID.fromString("b4c1a00$n-6f1a-4a8e-9c3e-2f5d7a0e1c00")
    val SERVICE: UUID = uuid(0)
    private val SETTINGS = uuid(2)
    private val CONTROL = uuid(3)
    private val NOW = uuid(5)
    private val ART = uuid(6)
    private val BUTTONS = uuid(7)
    private val CCCD: UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")

    private lateinit var app: Context
    private lateinit var prefs: SharedPreferences
    private val main = Handler(Looper.getMainLooper())
    private var gatt: BluetoothGatt? = null
    private var discovered = false            // services found
    private var ready = false                 // services found, bonded, listening for taps
    private var pairCancelled = false         // PIN was cancelled: wait for "Find my clip" instead of prompting again
    private val ops = ArrayDeque<() -> Boolean>()
    private var busy = false
    private var nowPending: String? = null    // latest song text not yet written
    private var artPending: ByteArray? = null
    private var nowRetries = 0
    private var artRetries = 0
    private var lastNow: String? = null       // what the clip has now (re-sent after reconnecting)
    private var lastArt: ByteArray? = null

    /** Taps on the clip: "toggle", "play", "pause", "next", "prev", "refresh". */
    var onButton: ((String) -> Unit)? = null
    /** Called whenever [state] or [clipSettings] changes, for the screen. */
    var onChange: (() -> Unit)? = null
    var state = "Not set up"
        private set
    /** The clip's settings as it last reported them on this connection; null until read. */
    var clipSettings: String? = null           // "brightness=200;dim=8;sleep=5;scroll=3;art=1;sound=2"
        private set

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

    val address: String? get() = prefs.getString("address", null)

    fun hasPermission(): Boolean = Permissions.bluetoothGranted(app)

    private fun adapter(): BluetoothAdapter? =
        (app.getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager).adapter

    private fun setState(s: String) {
        if (s == state) return
        state = s
        Log.i(TAG, s)
        onChange?.invoke()
    }

    /** Remember a clip found by the scan and pair with it (the phone asks for the PIN). */
    fun use(device: BluetoothDevice) {
        prefs.edit().putString("address", device.address).apply()
        close()
        pairCancelled = false
        try {
            if (device.bondState == BluetoothDevice.BOND_NONE) device.createBond()
        } catch (e: SecurityException) { Log.w(TAG, "createBond", e) }
        connect()
    }

    fun forget() {
        val addr = address
        prefs.edit().remove("address").apply()
        close()
        pairCancelled = false
        setState("Not set up")
        // Removing the pairing needs a hidden API, so the screen asks the user to do it
        // in Bluetooth settings if they want to pair a different clip.
        Log.i(TAG, "forgot $addr")
    }

    /** Connects (and keeps reconnecting in the background) to the saved clip. */
    fun connect() {
        if (gatt != null) return
        val addr = address ?: return setState("Not set up")
        if (!hasPermission()) return setState("Needs Bluetooth permission")
        val ad = adapter()
        if (ad == null || !ad.isEnabled) return setState("Bluetooth is off")
        setState("Looking for the clip…")
        try {
            val dev = ad.getRemoteDevice(addr)
            // autoConnect = true: Android waits in the background and connects whenever the
            // clip is in range and awake, using little power on the phone.
            gatt = dev.connectGatt(app, true, callback, BluetoothDevice.TRANSPORT_LE)
        } catch (e: Exception) {
            Log.w(TAG, "connectGatt", e)
            setState("Can't connect: ${e.message}")
        }
    }

    private fun close() {
        discovered = false
        ready = false
        ops.clear()
        busy = false
        // Forget half-sent updates too, or the next song would think it's "already queued"
        // and never be sent. lastNow/lastArt are re-sent after reconnecting.
        nowPending = null
        artPending = null
        nowRetries = 0
        artRetries = 0
        clipSettings = null     // read again on the next connection; Save waits for that
        main.removeCallbacks(watchdog)
        main.removeCallbacks(mtuTimeout)
        main.removeCallbacks(retryNow)
        main.removeCallbacks(retryArt)
        try { gatt?.close() } catch (_: SecurityException) {}
        gatt = null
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
                    BluetoothAdapter.STATE_OFF -> { close(); setState("Bluetooth is off") }
                }
            }
            BluetoothDevice.ACTION_BOND_STATE_CHANGED -> {
                val dev: BluetoothDevice? = if (Build.VERSION.SDK_INT >= 33)
                    i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE, BluetoothDevice::class.java)
                else @Suppress("DEPRECATION") i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE)
                if (dev?.address != address) return
                when (i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, -1)) {
                    BluetoothDevice.BOND_BONDING -> setState("Pairing: type the PIN shown on the clip")
                    BluetoothDevice.BOND_BONDED -> {
                        pairCancelled = false
                        if (discovered && !ready) startSession()
                    }
                    BluetoothDevice.BOND_NONE -> if (!ready) {
                        pairCancelled = true
                        setState(PAIR_FAILED)
                    }
                }
            }
        }
    }

    // ---------- sending ----------

    /** Newline-separated key=value lines; see PROJECT.md "Bluetooth protocol". */
    fun sendNowPlaying(text: String) {
        lastNow = text
        if (!ready) return
        val queued = nowPending != null
        nowPending = text
        if (!queued) enqueue(::flushNow)
    }

    /** 128-byte thumbnail from [ArtDither], or an empty array for "no art". */
    fun sendArt(bytes: ByteArray) {
        lastArt = bytes
        if (!ready) return
        val queued = artPending != null
        artPending = bytes
        if (!queued) enqueue(::flushArt)
    }

    /** Ring my clip: it beeps loudly (even with its sound off) until tapped, or [on] = false stops it. */
    fun ring(on: Boolean): Boolean {
        if (!ready) return false
        enqueue { write(CONTROL, (if (on) "ring" else "ringstop").toByteArray()) }
        return true
    }

    fun saveSettings(text: String) {
        if (!ready) return
        enqueue { write(SETTINGS, text.toByteArray()) }
        enqueue { read(SETTINGS) }
    }

    // ---------- GATT plumbing ----------

    private fun enqueue(op: () -> Boolean) {
        ops.addLast(op)
        drive()
    }

    // Writes the latest song text. If the write can't start yet (the link is busy or
    // missing), the text stays pending and is tried again shortly, a few times at most.
    private fun flushNow(): Boolean {
        val text = nowPending ?: return false
        if (write(NOW, text.toByteArray())) { nowPending = null; nowRetries = 0; return true }
        if (nowRetries++ < 10) {
            main.removeCallbacks(retryNow)
            main.postDelayed(retryNow, 500)
        } else {
            Log.w(TAG, "song update dropped: the clip wouldn't take it")
            nowPending = null
            nowRetries = 0
        }
        return false
    }

    private fun flushArt(): Boolean {
        val bytes = artPending ?: return false
        if (write(ART, bytes)) { artPending = null; artRetries = 0; return true }
        if (artRetries++ < 10) {
            main.removeCallbacks(retryArt)
            main.postDelayed(retryArt, 500)
        } else {
            Log.w(TAG, "album art update dropped: the clip wouldn't take it")
            artPending = null
            artRetries = 0
        }
        return false
    }

    private val retryNow = Runnable { if (nowPending != null) enqueue(::flushNow) }
    private val retryArt = Runnable { if (artPending != null) enqueue(::flushArt) }

    // An operation that never completes means the link is stuck: drop it and reconnect.
    // Callbacks from the dropped connection are ignored (see the gatt check in each one).
    private val watchdog = Runnable { Log.w(TAG, "operation timed out, reconnecting"); reconnectSoon() }

    // If the phone never answers the MTU request, carry on with service discovery anyway
    // instead of sitting on "Connecting…".
    private val mtuTimeout = Runnable {
        Log.w(TAG, "MTU request timed out")
        busy = false
        discover(gatt)
    }

    private fun drive() {
        while (!busy && ops.isNotEmpty()) {
            val started = try { ops.removeFirst().invoke() } catch (e: SecurityException) { false }
            if (started) {
                busy = true
                main.postDelayed(watchdog, 10_000)
            }
        }
    }

    private fun opDone() {
        main.removeCallbacks(watchdog)
        busy = false
        drive()
    }

    private fun discover(g: BluetoothGatt?) {
        try { g?.discoverServices() } catch (e: SecurityException) { Log.w(TAG, "discoverServices", e) }
    }

    /** Runs a GATT callback on the main thread; a missing Bluetooth permission is logged, not a crash. */
    private fun guarded(block: () -> Unit) {
        main.post {
            try { block() } catch (e: SecurityException) { Log.w(TAG, "Bluetooth permission missing", e) }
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
    private fun enableTapNotifications(): Boolean {
        val g = gatt ?: return false
        val c = char(BUTTONS) ?: return false
        g.setCharacteristicNotification(c, true)
        val d = c.getDescriptor(CCCD) ?: return false
        val v = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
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
            // The user cancelled the PIN: don't pop the prompt again until they tap "Find my clip".
            if (pairCancelled) { setState(PAIR_FAILED); return }
            setState("Pairing: type the PIN shown on the clip")
            try { g.device.createBond() } catch (e: SecurityException) { Log.w(TAG, "createBond", e) }
            return   // continues from the BOND_BONDED broadcast
        }
        enqueue { enableTapNotifications() }
        enqueue { read(SETTINGS) }
        enqueue {
            ready = true
            setState("Connected")
            // No requestConnectionPriority here: the clip asks for its own slow, low-power
            // connection after pairing, and a request from the phone would override it.
            lastNow?.let { sendNowPlaying(it) }
            lastArt?.let { sendArt(it) }
            onButton?.invoke("refresh")   // the listener sends a fresh update
            false
        }
    }

    private val callback = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            guarded {
                if (g != gatt) return@guarded
                if (newState == BluetoothProfile.STATE_CONNECTED) {
                    setState("Connecting…")
                    busy = true
                    main.postDelayed(mtuTimeout, 5_000)
                    val asked = try { g.requestMtu(247) } catch (e: SecurityException) { false }
                    if (!asked) { main.removeCallbacks(mtuTimeout); busy = false; discover(g) }
                } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                    setState(when {
                        address == null -> "Not set up"
                        pairCancelled -> PAIR_FAILED
                        else -> "Clip asleep or out of range"
                    })
                    reconnectSoon()
                }
            }
        }

        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            guarded {
                if (g != gatt) return@guarded
                main.removeCallbacks(mtuTimeout)
                busy = false
                discover(g)
            }
        }

        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            guarded {
                if (g != gatt) return@guarded
                if (status != BluetoothGatt.GATT_SUCCESS) {
                    // A failed read is not "the wrong device": reconnect and try again.
                    Log.w(TAG, "service discovery failed: $status")
                    setState("Couldn't read the clip's services. Retrying…")
                    reconnectSoon()
                    return@guarded
                }
                if (g.getService(SERVICE) == null) {
                    setState("That device isn't a Bag Clip")
                    return@guarded
                }
                discovered = true
                startSession()
            }
        }

        override fun onCharacteristicWrite(g: BluetoothGatt, c: BluetoothGattCharacteristic, status: Int) {
            guarded {
                if (g != gatt) return@guarded
                if (status != BluetoothGatt.GATT_SUCCESS) Log.w(TAG, "write ${c.uuid} failed: $status")
                opDone()
            }
        }

        override fun onDescriptorWrite(g: BluetoothGatt, d: BluetoothGattDescriptor, status: Int) {
            guarded {
                if (g != gatt) return@guarded
                opDone()
            }
        }

        override fun onCharacteristicRead(g: BluetoothGatt, c: BluetoothGattCharacteristic, value: ByteArray, status: Int) {
            guarded { gotRead(g, c.uuid, value, status) }
        }

        @Deprecated("Android 12 and older")
        override fun onCharacteristicRead(g: BluetoothGatt, c: BluetoothGattCharacteristic, status: Int) {
            if (Build.VERSION.SDK_INT >= 33) return
            @Suppress("DEPRECATION") val v = c.value ?: ByteArray(0)
            guarded { gotRead(g, c.uuid, v, status) }
        }

        override fun onCharacteristicChanged(g: BluetoothGatt, c: BluetoothGattCharacteristic, value: ByteArray) {
            guarded { gotNotify(g, c.uuid, value) }
        }

        @Deprecated("Android 12 and older")
        override fun onCharacteristicChanged(g: BluetoothGatt, c: BluetoothGattCharacteristic) {
            if (Build.VERSION.SDK_INT >= 33) return
            @Suppress("DEPRECATION") val v = c.value ?: ByteArray(0)
            guarded { gotNotify(g, c.uuid, v) }
        }
    }

    private fun gotRead(g: BluetoothGatt, id: UUID, value: ByteArray, status: Int) {
        if (g != gatt) return
        if (status == BluetoothGatt.GATT_SUCCESS && id == SETTINGS) {
            clipSettings = String(value)
            onChange?.invoke()
        }
        opDone()
    }

    private fun gotNotify(g: BluetoothGatt, id: UUID, value: ByteArray) {
        if (g != gatt) return
        if (id == BUTTONS) onButton?.invoke(String(value).trim())
    }
}
