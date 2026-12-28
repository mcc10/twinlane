package com.twinlane.camera

import android.annotation.SuppressLint
import android.media.AudioFormat
import android.media.AudioRecord
import android.media.MediaRecorder
import kotlin.concurrent.thread
import kotlin.math.abs

/** The phone's microphone, open only while somebody listens. level: the loudest of the last moment, 0 to 1. */
class Mic(private val wanted: () -> Boolean, private val send: (ByteArray) -> Unit) {
    companion object { const val RATE = 48000; private const val PIECE = 960 }
    @Volatile var level = 0f; private set
    @Volatile var problem = false; private set
    @Volatile private var open = true
    init { thread(name = "mic") { while (open) { if (!wanted()) { level = 0f; Thread.sleep(150); continue }; problem = !listen(); level = 0f; if (problem) Thread.sleep(2000) } } }
    fun close() { open = false }

    @SuppressLint("MissingPermission") private fun listen(): Boolean {
        val least = AudioRecord.getMinBufferSize(RATE, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT); if (least <= 0) return false
        val r = try { AudioRecord(MediaRecorder.AudioSource.CAMCORDER, RATE, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, maxOf(least, PIECE * 8)) } catch (e: Exception) { return false }
        if (r.state != AudioRecord.STATE_INITIALIZED) { r.release(); return false }
        return try {
            r.startRecording(); val s = ShortArray(PIECE)
            while (open && wanted()) { var n = 0; while (n < PIECE) { val k = r.read(s, n, PIECE - n); if (k <= 0) return false; n += k }; val b = ByteArray(PIECE * 2); var most = 0; for (i in 0 until PIECE) { val v = s[i].toInt(); b[i * 2] = v.toByte(); b[i * 2 + 1] = (v shr 8).toByte(); most = maxOf(most, abs(v)) }; level = maxOf(most / 32768f, level * 0.85f); send(b) }
            true
        } catch (e: Exception) { false } finally { runCatching { r.stop() }; r.release() }
    }
}
