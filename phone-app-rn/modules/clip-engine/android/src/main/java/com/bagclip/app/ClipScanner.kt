package com.bagclip.app

import android.annotation.SuppressLint
import android.bluetooth.BluetoothManager
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.location.LocationManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid

/**
 * "Find my clip": a 20 s Bluetooth scan for the clip's service. The first clip found is
 * saved and paired ([ClipLink.use]); the phone then asks for the PIN shown on the clip.
 * Main thread only.
 */
@SuppressLint("MissingPermission")   // callers check Permissions.bluetoothGranted first
object ClipScanner {
    private val main = Handler(Looper.getMainLooper())
    private var app: Context? = null
    var scanning = false
        private set

    /** Results: "found", "timeout", "failed", "btoff", "location", "noperm". */
    var onResult: ((result: String, detail: String?) -> Unit)? = null

    private val callback = object : ScanCallback() {
        override fun onScanResult(type: Int, result: ScanResult) {
            // Low-latency scans can report the clip several times before stopScan takes effect.
            if (!scanning) return
            stop()
            ClipLink.use(result.device)
            onResult?.invoke("found", result.device.address)
        }

        override fun onScanFailed(errorCode: Int) {
            stop()
            onResult?.invoke("failed", "Search failed ($errorCode). Turn Bluetooth off and on, then try again.")
        }
    }

    private val timeout = Runnable {
        if (scanning) {
            stop()
            onResult?.invoke("timeout", null)
        }
    }

    private fun adapter(c: Context) = (c.getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager).adapter

    /** Android 8-11 only finds Bluetooth devices while Location is switched on. */
    fun locationNeeded(c: Context): Boolean {
        if (Build.VERSION.SDK_INT >= 31) return false
        val lm = c.getSystemService(Context.LOCATION_SERVICE) as LocationManager
        val on = if (Build.VERSION.SDK_INT >= 28) lm.isLocationEnabled
                 else lm.isProviderEnabled(LocationManager.GPS_PROVIDER) ||
                      lm.isProviderEnabled(LocationManager.NETWORK_PROVIDER)
        return !on
    }

    fun start(c: Context) {
        if (scanning) return
        app = c.applicationContext
        if (!Permissions.bluetoothGranted(c)) return report("noperm", null)
        val ad = adapter(c)
        if (ad == null || !ad.isEnabled) return report("btoff", null)
        if (locationNeeded(c)) return report("location", null)
        val filter = ScanFilter.Builder().setServiceUuid(ParcelUuid(ClipLink.SERVICE)).build()
        val settings = ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build()
        val scanner = ad.bluetoothLeScanner
            ?: return report("failed", "Bluetooth isn't ready yet. Turn it off and on, then try again.")
        try {
            scanner.startScan(listOf(filter), settings, callback)
            scanning = true
            main.postDelayed(timeout, 20_000)
            ClipLink.notifyChange()
        } catch (e: Exception) {
            report("failed", "Couldn't search: ${e.message}")
        }
    }

    fun stop() {
        if (!scanning) return
        scanning = false
        main.removeCallbacks(timeout)
        try {
            app?.let { adapter(it)?.bluetoothLeScanner?.stopScan(callback) }
        } catch (_: Exception) {}
        ClipLink.notifyChange()
    }

    private fun report(result: String, detail: String?) {
        onResult?.invoke(result, detail)
    }
}
