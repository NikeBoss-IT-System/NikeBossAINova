package com.nikeboss.ai.nova

import android.content.Context
import org.json.JSONArray
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder

/** Распознавание речи на телефоне (TinyASR). Любая ошибка = null, тогда работает сервер. */
object NovaAsr {
    private var handle = 0L

    private external fun load(asr: String, vad: String): Long
    private external fun run(handle: Long, pcm: FloatArray): ByteArray?

    private fun unpack(context: Context, name: String): String {
        val version = context.packageManager.getPackageInfo(context.packageName, 0).lastUpdateTime
        val file = File(context.filesDir, "tinyasr-$version-$name")
        if (!file.exists()) {
            val part = File(file.path + ".part")
            context.assets.open("tinyasr/$name").use { input ->
                part.outputStream().use { input.copyTo(it) }
            }
            check(part.renameTo(file))
        }
        return file.absolutePath
    }

    /** wav: 16 кГц, моно, 16 бит, заголовок 44 байта (как в NovaEar). */
    @Synchronized
    fun transcribe(context: Context, wav: ByteArray): String? = try {
        if (handle == 0L) {
            System.loadLibrary("novaasr")
            handle = load(unpack(context, "asr.tzf"), unpack(context, "vad.onnx"))
        }
        val samples = ByteBuffer.wrap(wav, 44, wav.size - 44).order(ByteOrder.LITTLE_ENDIAN).asShortBuffer()
        val pcm = FloatArray(samples.remaining()) { samples.get(it) / 32768f }
        if (handle == 0L) null else run(handle, pcm)?.let { bytes ->
            val words = mutableListOf<String>()
            String(bytes, Charsets.UTF_8).lineSequence().filter { it.isNotBlank() }.forEach { line ->
                val events = JSONArray(line)
                for (i in 0 until events.length()) {
                    val event = events.getJSONObject(i)
                    val type = event.optString("type")
                    if (type != "commit" && type != "replace") continue
                    if (type == "replace") words.clear()
                    val array = event.getJSONArray("words")
                    for (j in 0 until array.length()) words.add(array.getJSONObject(j).getString("text").trim())
                }
            }
            words.filter { it.isNotEmpty() }.joinToString(" ").ifBlank { null }
        }
    } catch (e: Exception) {
        null
    } catch (e: UnsatisfiedLinkError) {
        null
    }
}
