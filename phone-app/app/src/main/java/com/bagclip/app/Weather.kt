package com.bagclip.app

import android.util.Log
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder

/**
 * The weather panda. Type your town in the app and the phone looks the weather up every
 * half hour and sends the clip a word ("sun", "rain", ...), the temperature and a one-line
 * tip; the panda then wears sunglasses or holds an umbrella.
 *
 * It uses Open-Meteo, which is free and needs no account. Nothing is sent anywhere until
 * you fill in a town, and all that leaves the phone is the town name you typed - no
 * location, no account, nothing about you.
 */
object Weather {
    private const val TAG = "Weather"
    private const val REFRESH_MS = 30 * 60 * 1000L
    private var lastFetch = 0L
    private var lastSentAt = 0L
    private var cond = ""
    private var temp = -100
    private var high = -100

    /** Call now and then (the clip only needs this every half hour). */
    fun refreshIfDue(force: Boolean = false) {
        val town = ClipData.weatherTown.trim()
        if (town.isEmpty()) return
        val now = System.currentTimeMillis()
        if (!force && lastFetch != 0L && now - lastFetch < REFRESH_MS) {
            if (cond.isNotEmpty() && now - lastSentAt > REFRESH_MS) send()   // the clip may have restarted
            return
        }
        lastFetch = now
        Thread {
            try {
                fetch(town)
                send()
            } catch (e: Exception) {
                Log.w(TAG, "couldn't get the weather", e)
            }
        }.start()
    }

    /** What the app shows about the weather. */
    fun summary(): String = when {
        ClipData.weatherTown.isBlank() -> "No town set, so no weather."
        cond.isEmpty() -> "Looking up the weather for ${ClipData.weatherTown}…"
        else -> "${ClipData.weatherPlace.ifEmpty { ClipData.weatherTown }}: $cond, $temp°C (high $high°C)"
    }

    private fun send() {
        if (cond.isEmpty()) return
        val body = "cond=$cond\ntemp=$temp\nmax=$high\ntip=${tip()}"
        if (ClipLink.sendData("weather", body)) lastSentAt = System.currentTimeMillis()
    }

    private fun tip(): String = when {
        cond == "rain" || cond == "storm" -> "Take an umbrella"
        cond == "snow" -> "Wrap up warm"
        cond == "sun" && high >= 32 -> "Hat and water!"
        cond == "sun" -> "Sunglasses weather"
        cond == "fog" -> "Mind the fog"
        high <= 12 -> "Take a jacket"
        else -> "Have a lovely day"
    }

    private fun fetch(town: String) {
        var place = ClipData.weatherPlace
        var lat: Double
        var lon: Double
        // "name|lat|lon", so a town is only looked up once.
        val saved = place.split('|')
        if (saved.size == 3 && saved[0].isNotEmpty() && town.equals(ClipData.weatherTown, true) &&
            saved[1].toDoubleOrNull() != null) {
            lat = saved[1].toDouble()
            lon = saved[2].toDouble()
        } else {
            val url = "https://geocoding-api.open-meteo.com/v1/search?count=1&name=" +
                URLEncoder.encode(town, "UTF-8")
            val hits = JSONObject(get(url)).optJSONArray("results") ?: return
            if (hits.length() == 0) {
                ClipData.weatherPlace = ""
                cond = ""
                return
            }
            val first = hits.getJSONObject(0)
            lat = first.getDouble("latitude")
            lon = first.getDouble("longitude")
            place = first.optString("name", town)
            ClipData.weatherPlace = "$place|$lat|$lon"
        }
        val url = "https://api.open-meteo.com/v1/forecast?latitude=$lat&longitude=$lon" +
            "&current=temperature_2m,weather_code&daily=temperature_2m_max&forecast_days=1&timezone=auto"
        val json = JSONObject(get(url))
        val current = json.getJSONObject("current")
        temp = Math.round(current.getDouble("temperature_2m")).toInt()
        cond = word(current.getInt("weather_code"))
        high = json.optJSONObject("daily")?.optJSONArray("temperature_2m_max")
            ?.let { if (it.length() > 0) Math.round(it.getDouble(0)).toInt() else -100 } ?: -100
    }

    /** WMO weather codes turned into the words the clip draws. */
    private fun word(code: Int): String = when (code) {
        0, 1 -> "sun"
        2, 3 -> "cloud"
        45, 48 -> "fog"
        71, 72, 73, 74, 75, 77, 85, 86 -> "snow"
        95, 96, 99 -> "storm"
        in 51..67, in 80..82 -> "rain"
        else -> "cloud"
    }

    private fun get(url: String): String {
        val c = URL(url).openConnection() as HttpURLConnection
        c.connectTimeout = 8000
        c.readTimeout = 8000
        // A plain client name: nothing about the phone or its owner.
        c.setRequestProperty("User-Agent", "BagClip/1.0")
        try {
            if (c.responseCode != 200) throw Exception("HTTP ${c.responseCode}")
            return c.inputStream.bufferedReader().use { it.readText() }
        } finally {
            c.disconnect()
        }
    }
}
