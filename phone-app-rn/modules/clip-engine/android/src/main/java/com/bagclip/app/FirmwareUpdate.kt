package com.bagclip.app

import android.content.Context
import android.net.Uri
import android.os.Handler
import android.os.Looper
import android.util.Log
import java.util.concurrent.Executors
import java.util.zip.CRC32

/**
 * Sends a new firmware image to the clip over Bluetooth (firmware/bag_clip/ota.cpp).
 *
 * Steps: BEGIN (size + CRC), wait until the clip has erased its spare partition, send the image
 * in 200-byte pieces, FINISH (CRC), then wait for "done". The clip then reboots into the new
 * firmware. Anything that goes wrong before "done" is abandoned on both sides, so the clip keeps
 * the firmware it has.
 *
 * The file is read on a background thread. Everything else runs on the main thread, where the
 * BLE queue in [ClipLink] lives. Progress goes to [onProgress].
 */
object FirmwareUpdate {
    private const val TAG = "FirmwareUpdate"
    private const val CHUNK = 200                 // data bytes per write (+5 bytes of header)
    private const val MIN_BYTES = 1024
    private const val MAX_BYTES = 0x1E0000       // the clip's app partition
    private const val READY_TIMEOUT_MS = 60_000L // erasing the partition takes a few seconds
    private const val DONE_TIMEOUT_MS = 30_000L
    private const val POLL_MS = 250L
    private const val REPORT_EVERY = 32 * 1024

    private const val OP_BEGIN = 0x01
    private const val OP_DATA = 0x02
    private const val OP_FINISH = 0x03
    private const val OP_ABORT = 0x04

    /** A firmware file that passed the checks. [oled] is "ssd1306" (0.96") or "sh1106" (1.3"). */
    class Image(val version: String, val oled: String, val bytes: ByteArray) {
        val crc: Long = CRC32().apply { update(bytes) }.value
    }

    /** [state]: reading, erasing, sending, finishing, done, failed, cancelled. */
    data class Progress(val state: String, val sent: Long, val total: Long, val message: String?)

    /** Set by the bridge; always called on the main thread. */
    var onProgress: ((Progress) -> Unit)? = null

    private val main = Handler(Looper.getMainLooper())
    private val io = Executors.newSingleThreadExecutor()
    private val marker = Regex("BAGCLIP-OTA fw=([0-9][0-9.]*) oled=(ssd1306|sh1106)")

    // Main thread only.
    private var running = false
    private var begun = false                     // BEGIN was sent: the clip may be holding an open update
    private var cancelRequested = false
    private var image: Image? = null
    private var deadline = 0L

    /**
     * Reads and checks a firmware file. Throws with a sentence for the user when it isn't a
     * Bag Clip image for an ESP32-C3. Call it off the main thread.
     */
    fun inspect(context: Context, uri: String): Image {
        val bytes = readAll(context, uri)
        if (bytes.size < MIN_BYTES || bytes.size > MAX_BYTES) throw IllegalArgumentException("That file isn't a clip firmware image.")
        val header = bytes[0].toInt() and 0xFF
        val chip = (bytes[12].toInt() and 0xFF) or ((bytes[13].toInt() and 0xFF) shl 8)
        if (header != 0xE9 || chip != 5) throw IllegalArgumentException("That file isn't an ESP32-C3 firmware image.")
        // The marker is plain text inside the image: "BAGCLIP-OTA fw=3.5.0 oled=ssd1306".
        val text = String(bytes, Charsets.ISO_8859_1)
        val m = marker.find(text) ?: throw IllegalArgumentException("That file isn't a Bag Clip firmware image.")
        return Image(m.groupValues[1], m.groupValues[2], bytes)
    }

    /**
     * Starts an update from [uri]. Returns true when the request is accepted; the outcome (including
     * a missing file, the clip being away, or the wrong screen) comes through [onProgress].
     * A request made while an update runs is ignored.
     */
    fun start(context: Context, uri: String): Boolean {
        val app = context.applicationContext
        main.post {
            if (running) { Log.w(TAG, "an update is already running"); return@post }
            running = true
            begun = false
            cancelRequested = false
            emit("reading", 0, 0, null)
            io.execute {
                val img = try { inspect(app, uri) } catch (e: Exception) {
                    Log.w(TAG, "inspect", e)
                    main.post { fail(e.message ?: "That file can't be read.") }
                    return@execute
                }
                main.post { begin(img) }
            }
        }
        return true
    }

    /** Stops an update that is running. The clip is told to drop the partial image. */
    fun cancel() {
        main.post { if (running) cancelRequested = true }
    }

    /** The BLE link went down. Before "done" that ends the update; after it, the clip is just rebooting. */
    fun onLinkLost() {
        if (!running || image == null || state == "done") return
        finish("failed", "The clip went out of range, so the update stopped. Its current firmware is unchanged.")
    }

    private var state = "idle"

    // ---------- main thread: the steps ----------

    private fun begin(img: Image) {
        image = img
        if (!ClipLink.isReady) return fail("Connect to the clip first: tap it to wake it, then try again.")
        if (!ClipLink.hasFirmwareUpdate) return fail("This clip's firmware can't update over Bluetooth yet. It needs one update over USB first.")
        val shown = ClipLink.clipStatus.orEmpty().lineSequence().firstOrNull { it.startsWith("oled=") }?.removePrefix("oled=")
        if (shown != null && shown != img.oled) {
            return fail("This file is for the ${screenName(img.oled)} clip, and yours has the ${screenName(shown)}.")
        }
        emit("erasing", 0, img.bytes.size.toLong(), null)
        val req = ByteArray(9)
        req[0] = OP_BEGIN.toByte()
        putLe32(req, 1, img.bytes.size.toLong())
        putLe32(req, 5, img.crc)
        begun = true
        ClipLink.firmwareWrite(req) { ok ->
            if (!ok) return@firmwareWrite fail("The clip didn't answer. Keep it near the phone and try again.")
            deadline = System.currentTimeMillis() + READY_TIMEOUT_MS
            waitFor(accept = { it == "ready" }) { sendFrom(img, 0) }
        }
    }

    /** Polls the clip's status until [accept] says yes, then runs [then]. */
    private fun waitFor(accept: (String) -> Boolean, then: () -> Unit) {
        if (cancelRequested) return abort()
        ClipLink.firmwareStatus { s ->
            when {
                s == null -> fail("The clip stopped answering. Its current firmware is unchanged.")
                s.startsWith("err") -> fail("The clip rejected the update (${s.removePrefix("err ").trim()}). Its current firmware is unchanged.")
                accept(s) -> then()
                System.currentTimeMillis() > deadline -> fail("The clip took too long to get ready. Its current firmware is unchanged.")
                else -> {
                    emit(stateOf(s), 0, 0, null)
                    main.postDelayed({ waitFor(accept, then) }, POLL_MS)
                }
            }
        }
    }

    private fun sendFrom(img: Image, offset: Int) {
        if (cancelRequested) return abort()
        if (offset >= img.bytes.size) return finishImage(img)
        val len = minOf(CHUNK, img.bytes.size - offset)
        val pkt = ByteArray(5 + len)
        pkt[0] = OP_DATA.toByte()
        putLe32(pkt, 1, offset.toLong())
        System.arraycopy(img.bytes, offset, pkt, 5, len)
        ClipLink.firmwareWrite(pkt) { ok ->
            if (!ok) return@firmwareWrite fail("The connection dropped while sending. Its current firmware is unchanged.")
            val next = offset + len
            if (next / REPORT_EVERY != offset / REPORT_EVERY || next == img.bytes.size) {
                emit("sending", next.toLong(), img.bytes.size.toLong(), null)
            }
            sendFrom(img, next)
        }
    }

    private fun finishImage(img: Image) {
        emit("finishing", img.bytes.size.toLong(), img.bytes.size.toLong(), null)
        val req = ByteArray(5)
        req[0] = OP_FINISH.toByte()
        putLe32(req, 1, img.crc)
        ClipLink.firmwareWrite(req) { ok ->
            if (!ok) return@firmwareWrite fail("The clip didn't confirm the file. Its current firmware is unchanged.")
            deadline = System.currentTimeMillis() + DONE_TIMEOUT_MS
            waitFor(accept = { it == "done" }) {
                // The clip restarts about 1.5 s after this; the link dropping now is expected.
                state = "done"
                finish("done", null)
            }
        }
    }

    /** A failure: if the clip is holding a partial image and the link is up, tell it to drop it first. */
    private fun fail(message: String) {
        if (begun && ClipLink.isReady) {
            ClipLink.firmwareWrite(byteArrayOf(OP_ABORT.toByte())) { _ -> finish("failed", message) }
        } else {
            finish("failed", message)
        }
    }

    private fun abort() {
        val req = byteArrayOf(OP_ABORT.toByte())
        ClipLink.firmwareWrite(req) { _ -> finish("cancelled", null) }
    }

    private fun finish(newState: String, message: String?) {
        running = false
        begun = false
        cancelRequested = false
        image = null
        state = newState
        emit(newState, 0, 0, message)
    }

    // ---------- helpers ----------

    private fun emit(s: String, sent: Long, total: Long, message: String?) {
        state = s
        main.post { onProgress?.invoke(Progress(s, sent, total, message)) }
    }

    private fun stateOf(clipStatus: String): String = when {
        clipStatus == "erasing" -> "erasing"
        clipStatus == "checking" -> "finishing"
        clipStatus.startsWith("receiving") -> "sending"
        else -> state
    }

    private fun screenName(oled: String) = if (oled == "sh1106") "1.3-inch screen" else "0.96-inch screen"

    private fun readAll(context: Context, uri: String): ByteArray {
        val input = context.contentResolver.openInputStream(Uri.parse(uri))
            ?: throw IllegalArgumentException("That file can't be opened.")
        input.use { return it.readBytes() }
    }

    private fun putLe32(b: ByteArray, at: Int, v: Long) {
        for (i in 0 until 4) b[at + i] = ((v shr (8 * i)) and 0xFF).toByte()
    }
}
