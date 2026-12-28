package com.twinlane.camera

import android.os.SystemClock
import org.json.JSONObject
import java.io.BufferedOutputStream
import java.io.InputStream
import java.io.OutputStream
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetSocketAddress
import java.net.ServerSocket
import java.net.Socket
import java.nio.ByteBuffer
import java.security.MessageDigest
import java.util.concurrent.CopyOnWriteArrayList
import kotlin.concurrent.thread

/** One picture as it goes out. turn: how many degrees clockwise it has to be turned to stand upright. */
class Shot(val jpeg: ByteArray, val turn: Int, val time: Long)

/**
 * Twinlane Video asks "who is there?" on UDP port 47800, and connects to TCP port 47801. A browser, or OBS, uses the same TCP port.
 * Nobody gets a picture without the code on the phone's screen.
 */
class Server(private val id: String, private val name: String, private val code: () -> String, private val status: () -> JSONObject, private val command: (String) -> Unit, private val changed: () -> Unit) {
    companion object { const val FIND = 47800; const val PORT = 47801; private const val MOST = 6 }
    /** The browser page's part that plays the sound, a little ahead of time so that small delays on the network are not heard. */
    private val listen = "let ac=null,at=0;window.heard=0;async function hear(){try{ac=ac||new AudioContext({sampleRate:48000,latencyHint:'interactive'});if(ac.state!='running')ac.resume();const r=await fetch('ADDRESS');if(!r.ok)throw 0;const g=r.body.getReader();let left=new Uint8Array(0);for(;;){const{done,value}=await g.read();if(done)break;window.heard+=value.length;const u=new Uint8Array(left.length+value.length);u.set(left);u.set(value,left.length);const n=Math.floor(u.length/2);left=u.slice(n*2);if(n<1)continue;const v=new DataView(u.buffer),b=ac.createBuffer(1,n,48000),d=b.getChannelData(0);for(let i=0;i<n;i++)d[i]=v.getInt16(i*2,true)/32768;const t=ac.currentTime;if(at>t+0.6)continue;if(at<t+0.01)at=t+0.09;const s=ac.createBufferSource();s.buffer=b;s.connect(ac.destination);s.start(at);at+=n/48000}}catch(e){}setTimeout(hear,2000)}hear();"
    private val clients = CopyOnWriteArrayList<Client>()
    @Volatile private var open = true
    @Volatile var problem: String? = null; private set
    private var udp: DatagramSocket? = null
    private var tcp: ServerSocket? = null
    private var wrong = 0
    private var lockedUntil = 0L
    val watching get() = clients.count { it.kind < 2 }
    fun wanted() = clients.isNotEmpty()

    fun start() { thread(name = "find") { answerFinders() }; thread(name = "accept") { accept() } }
    fun stop() { open = false; runCatching { udp?.close() }; runCatching { tcp?.close() }; clients.forEach { it.close() } }
    fun dropAll() = clients.forEach { it.close() }
    fun send(s: Shot) = clients.forEach { it.offer(s) }
    /** 48000 numbers a second of 16 bits, one channel. Unlike pictures, no piece of sound may be left out. */
    fun hear(b: ByteArray) = clients.forEach { it.offerSound(b) }
    fun wantsSound() = clients.any { it.sound }
    fun tellStatus() = clients.forEach { it.offerStatus() }

    private fun answerFinders() {
        while (open) try {
            DatagramSocket(null).use { s ->
                udp = s; s.reuseAddress = true; s.broadcast = true; s.bind(InetSocketAddress(FIND)); val p = DatagramPacket(ByteArray(256), 256)
                while (open) {
                    p.length = 256; s.receive(p); if (String(p.data, 0, p.length, Charsets.US_ASCII).trim() != "TWINLANE-CAMERA?1") continue
                    val a = JSONObject().put("app", "twinlane-camera").put("v", 1).put("id", id).put("name", name).put("port", PORT).toString().toByteArray(); s.send(DatagramPacket(a, a.size, p.socketAddress))
                }
            }
        } catch (e: Exception) { if (open) Thread.sleep(1500) }
    }

    private fun accept() {
        while (open) try {
            ServerSocket().use { s -> tcp = s; s.reuseAddress = true; s.bind(InetSocketAddress(PORT)); problem = null; changed(); while (open) { val c = s.accept(); thread(name = "client") { greet(c) } } }
        } catch (e: Exception) { if (open) { problem = "The network port is in use. Close other copies of this app"; changed(); Thread.sleep(2000) } }
    }

    /** 0: right. 1: wrong. 2: too many wrong ones, wait. */
    @Synchronized private fun judge(given: String): Int {
        val now = SystemClock.elapsedRealtime(); if (now < lockedUntil) return 2
        if (MessageDigest.isEqual(given.toByteArray(), code().toByteArray())) { wrong = 0; return 0 }
        if (++wrong >= 5) { wrong = 0; lockedUntil = now + 30_000; return 2 }; return 1
    }

    private fun line(i: InputStream): String? { val b = StringBuilder(); while (b.length < 1000) { val c = i.read(); if (c < 0) return null; if (c == 10) return b.toString().trim(); b.append(c.toChar()) }; return null }

    private fun greet(s: Socket) {
        try {
            s.soTimeout = 6000; s.tcpNoDelay = true; s.sendBufferSize = 256 * 1024; val i = s.getInputStream(); val o = BufferedOutputStream(s.getOutputStream(), 65536); val first = line(i) ?: return s.close()
            if (first.startsWith("GET ")) { while (true) { val l = line(i) ?: break; if (l.isEmpty()) break }; browser(s, o, first.split(" ").getOrElse(1) { "/" }); return }
            val w = first.split(" "); if (w.size < 2 || w[0] != "TLCAM1") return s.close()
            val say = { t: String -> o.write((t + "\n").toByteArray()); o.flush() }
            when (judge(w[1])) { 1 -> { say("NO code"); return s.close() }; 2 -> { say("NO wait"); return s.close() } }
            if (clients.size >= MOST) { say("NO busy"); return s.close() }
            say("OK " + status()); s.soTimeout = 0; val c = Client(s, o, 0, w.size > 2 && w[2] == "sound"); add(c); while (open) { val l = line(i) ?: break; if (l.isNotEmpty()) command(l) }; android.util.Log.i("TwinCam", "the other side left"); c.close()
        } catch (e: Exception) { android.util.Log.i("TwinCam", "stopped listening: $e"); runCatching { s.close() } }
    }

    private fun browser(s: Socket, o: OutputStream, target: String) {
        val path = target.substringBefore('?'); val given = target.substringAfter('?', "").split('&').firstOrNull { it.startsWith("code=") }?.substring(5) ?: ""
        val reply = { head: String, type: String, body: String -> val b = body.toByteArray(); o.write("HTTP/1.1 $head\r\nContent-Type: $type\r\nContent-Length: ${b.size}\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n".toByteArray()); o.write(b); o.flush(); s.close() }
        if (path != "/obs" && path != "/video" && path != "/sound") return reply("404 Not Found", "text/plain", "Twinlane Camera. The address for OBS is on the phone.")
        when (judge(given)) { 1 -> return reply("403 Forbidden", "text/plain", "The code is not right. It is on the phone."); 2 -> return reply("429 Too Many Requests", "text/plain", "Too many wrong codes. Wait half a minute.") }
        // The page turns the picture upright, and starts again by itself when the phone was away.
        if (path == "/obs") return reply("200 OK", "text/html; charset=utf-8", """<!doctype html><title>Twinlane Camera</title><style>html,body{margin:0;height:100%;background:transparent;overflow:hidden}img{position:absolute;left:0;top:0;width:100%;height:100%;object-fit:contain;image-orientation:from-image}</style><img id=p><script>const p=document.getElementById('p');let t;function go(){clearTimeout(t);p.src='/video?code=${code()}&n='+Date.now()}p.onerror=()=>{clearTimeout(t);t=setTimeout(go,2000)};go();$listen</script>""".replace("ADDRESS", "/sound?code=${code()}"))
        if (clients.size >= MOST) return reply("503 Service Unavailable", "text/plain", "Too many are watching.")
        if (path == "/sound") { o.write("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n".toByteArray()); o.flush(); s.soTimeout = 0; val c = Client(s, o, 2, true); add(c); try { while (open && s.getInputStream().read() >= 0) { } } finally { c.close() }; return }
        o.write("HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=twinlane\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n".toByteArray()); o.flush(); s.soTimeout = 0; val c = Client(s, o, 1, false); add(c); try { while (open && s.getInputStream().read() >= 0) { } } finally { c.close() }
    }
    private fun add(c: Client) { clients.add(c); c.start(); changed() }

    /** Sends the newest picture only: when the network is slow, pictures are left out, so that it never falls behind. */
    private inner class Client(val s: Socket, val o: OutputStream, val kind: Int, val sound: Boolean) { // kind: 0 Twinlane Video, 1 a browser's picture, 2 a browser's sound
        private val heard = ArrayDeque<ByteArray>()
        private val lock = Object(); private var shot: Shot? = null; private var news = false; @Volatile private var alive = true
        fun offer(x: Shot) { if (kind < 2) synchronized(lock) { shot = x; lock.notify() } }
        fun offerSound(b: ByteArray) { if (sound) synchronized(lock) { if (heard.size > 50) heard.clear(); heard.addLast(b); lock.notify() } }
        fun offerStatus() = synchronized(lock) { news = true; lock.notify() }
        fun start() { thread(name = "send") { try { while (alive) { var x: Shot?; var n: Boolean; val h: List<ByteArray>; synchronized(lock) { while (alive && shot == null && !news && heard.isEmpty()) lock.wait(); h = heard.toList(); heard.clear(); x = shot; n = news; shot = null; news = false }; if (!alive) break; for (b in h) if (kind == 2) o.write(b) else part("TLJA", b, Mic.RATE, 0); if (n && kind == 0) part("TLJS", status().toString().toByteArray(), 0, 0); x?.let { if (kind == 1) page(it) else part("TLJF", it.jpeg, it.turn, it.time) }; o.flush() } } catch (e: Exception) { android.util.Log.i("TwinCam", "stopped sending: $e") }; close() } }
        private fun part(kind: String, b: ByteArray, turn: Int, time: Long) { o.write(ByteBuffer.allocate(20).put(kind.toByteArray()).putInt(b.size).putInt(turn).putLong(time).array()); o.write(b) }
        private fun page(x: Shot) { val e = exif(x.turn); o.write("--twinlane\r\nContent-Type: image/jpeg\r\nContent-Length: ${x.jpeg.size + e.size}\r\n\r\n".toByteArray()); o.write(x.jpeg, 0, 2); o.write(e); o.write(x.jpeg, 2, x.jpeg.size - 2); o.write("\r\n".toByteArray()) }
        fun close() { if (!alive && !clients.contains(this)) return; alive = false; runCatching { s.close() }; synchronized(lock) { lock.notifyAll() }; if (clients.remove(this)) changed() }
    }
    /** The few bytes in a JPEG that say how it is to be turned. Browsers follow them. */
    private fun exif(turn: Int): ByteArray {
        val v = when (turn) { 90 -> 6; 180 -> 3; 270 -> 8; else -> return ByteArray(0) }
        return byteArrayOf(-1, 0xE1.toByte(), 0, 34, 0x45, 0x78, 0x69, 0x66, 0, 0, 0x4D, 0x4D, 0, 42, 0, 0, 0, 8, 0, 1, 1, 0x12, 0, 3, 0, 0, 0, 1, 0, v.toByte(), 0, 0, 0, 0, 0, 0)
    }
}
