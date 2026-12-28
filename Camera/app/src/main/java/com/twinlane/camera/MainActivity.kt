package com.twinlane.camera

import android.Manifest
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.ImageFormat
import android.graphics.Rect
import android.graphics.YuvImage
import android.graphics.drawable.GradientDrawable
import android.net.Uri
import android.net.wifi.WifiManager
import android.os.Build
import android.os.Bundle
import android.provider.Settings
import android.util.Size
import android.view.Gravity
import android.view.OrientationEventListener
import android.view.Surface
import android.view.View
import android.view.ViewGroup.LayoutParams.MATCH_PARENT
import android.view.ViewGroup.LayoutParams.WRAP_CONTENT
import android.view.WindowManager
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import androidx.camera.core.Camera
import androidx.camera.core.CameraInfo
import androidx.camera.core.CameraSelector
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.Preview
import androidx.camera.core.resolutionselector.ResolutionSelector
import androidx.camera.core.resolutionselector.ResolutionStrategy
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.camera.view.PreviewView
import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.net.Inet4Address
import java.net.NetworkInterface
import java.security.SecureRandom
import java.util.UUID
import java.util.concurrent.Executors

/** The camera runs while the app is on the screen. */
class MainActivity : ComponentActivity() {
    /** Android may take this screen down and build it again while it is in use. What is sending has to go on through that. */
    private companion object { @Volatile var code = ""; @Volatile var now = JSONObject(); @Volatile var server: Server? = null; @Volatile var mic: Mic? = null; @Volatile var micOn = true; @Volatile var micAllowed = false; @Volatile var top: MainActivity? = null }
    private val prefs by lazy { getSharedPreferences("camera", Context.MODE_PRIVATE) }
    private var provider: ProcessCameraProvider? = null
    private var camera: Camera? = null
    private var analysis: ImageAnalysis? = null
    private var infos = listOf<CameraInfo>()
    private var names = listOf<String>()
    private var lens = 0
    private var height = 720
    private val worker = Executors.newSingleThreadExecutor()
    private var multicast: WifiManager.MulticastLock? = null
    private lateinit var view: PreviewView
    private lateinit var address: TextView
    private lateinit var codeText: TextView
    private lateinit var state: TextView
    private lateinit var obs: TextView
    private lateinit var light: Button
    private lateinit var quality: Button
    private lateinit var sound: Button
    private lateinit var meter: View
    private lateinit var panel: View
    private lateinit var dark: View
    private var asked = false
    private val ask = registerForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) { asked = true; allowed(); if (granted(Manifest.permission.CAMERA)) startCamera() else show() }
    private fun granted(p: String) = checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED
    private fun allowed() { micAllowed = granted(Manifest.permission.RECORD_AUDIO); note() }
    private val tilt by lazy { object : OrientationEventListener(this) { override fun onOrientationChanged(d: Int) { if (d < 0) return; val r = when (d) { in 60..120 -> Surface.ROTATION_270; in 150..210 -> Surface.ROTATION_180; in 240..300 -> Surface.ROTATION_90; in 0..30, in 330..360 -> Surface.ROTATION_0; else -> return }; analysis?.let { if (it.targetRotation != r) it.targetRotation = r } } } }

    override fun onCreate(b: Bundle?) {
        super.onCreate(b); window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); code = prefs.getString("code", null) ?: newCode(); lens = prefs.getInt("lens", -1); height = prefs.getInt("height", 720); micOn = prefs.getBoolean("mic", true); build()
        val missing = listOf(Manifest.permission.CAMERA, Manifest.permission.RECORD_AUDIO).filter { !granted(it) }; if (granted(Manifest.permission.CAMERA)) startCamera(); if (missing.isNotEmpty() && b == null) ask.launch(missing.toTypedArray())
    }
    override fun onStart() {
        super.onStart(); top = this; tilt.enable(); multicast = (applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager)?.createMulticastLock("twinlane")?.apply { setReferenceCounted(false); runCatching { acquire() } }
        val id = prefs.getString("id", null) ?: UUID.randomUUID().toString().also { prefs.edit().putString("id", it).apply() }; val name = Settings.Global.getString(contentResolver, "device_name") ?: (Build.MANUFACTURER + " " + Build.MODEL)
        if (server == null) server = Server(id, name, { code }, { now }, { c -> top?.let { it.runOnUiThread { it.command(c) } } }, { top?.let { it.runOnUiThread { it.show() } } }).also { it.start() }; allowed(); if (mic == null) mic = Mic({ micOn && micAllowed && server?.wantsSound() == true }, { server?.hear(it) }); show()
        if (asked && camera == null && checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED) startCamera()
    }
    override fun onStop() { super.onStop(); tilt.disable(); if (!isChangingConfigurations) { server?.stop(); server = null; mic?.close(); mic = null }; if (top === this) top = null; runCatching { multicast?.release() } }
    override fun onDestroy() { super.onDestroy(); worker.shutdown() }
    private fun newCode(): String = String.format("%06d", SecureRandom().nextInt(1_000_000)).also { prefs.edit().putString("code", it).apply() }

    // ---- the camera
    private fun startCamera() { val f = ProcessCameraProvider.getInstance(this); f.addListener({ val p = runCatching { f.get() }.getOrNull(); if (p == null) { state.text = "The camera could not be opened"; return@addListener }; provider = p; infos = p.availableCameraInfos; val seen = HashMap<String, Int>(); names = infos.map { i -> val n = when (i.lensFacing) { CameraSelector.LENS_FACING_FRONT -> "Front"; CameraSelector.LENS_FACING_BACK -> "Back"; else -> "Other" }; val k = (seen[n] ?: 0) + 1; seen[n] = k; if (k > 1) "$n $k" else n }; bind() }, mainExecutor) }
    private fun bind() {
        val p = provider ?: return; if (infos.isEmpty()) { state.text = "This phone has no camera that can be used"; return }; if (lens !in infos.indices) lens = infos.indexOfFirst { it.lensFacing == CameraSelector.LENS_FACING_BACK }.coerceAtLeast(0); val want = infos[lens]
        val pick = ResolutionSelector.Builder().setResolutionStrategy(ResolutionStrategy(Size(height * 16 / 9, height), ResolutionStrategy.FALLBACK_RULE_CLOSEST_HIGHER_THEN_LOWER)).setAspectRatioStrategy(androidx.camera.core.resolutionselector.AspectRatioStrategy.RATIO_16_9_FALLBACK_AUTO_STRATEGY).build()
        val old = analysis?.targetRotation; val a = ImageAnalysis.Builder().setResolutionSelector(pick).setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST).build(); if (old != null) a.targetRotation = old; a.setAnalyzer(worker, ::look); val v = Preview.Builder().build(); v.surfaceProvider = view.surfaceProvider
        try { p.unbindAll(); camera = p.bindToLifecycle(this, CameraSelector.Builder().addCameraFilter { l -> l.filter { it == want }.ifEmpty { l } }.build(), v, a); analysis = a; camera?.cameraInfo?.zoomState?.observe(this) { note() }; camera?.cameraInfo?.torchState?.observe(this) { note() } } catch (e: Exception) { camera = null; state.text = "This camera could not be opened: ${e.message}" }
        prefs.edit().putInt("lens", lens).putInt("height", height).apply(); note()
    }
    private var nv = ByteArray(0); private var line = ByteArray(0); private val out = ByteArrayOutputStream(400_000)
    private fun look(i: ImageProxy) { i.use { if (server?.wanted() == true) runCatching { encode(it) } } }
    private fun encode(i: ImageProxy) {
        val s = server ?: return; val w = i.width and 1.inv(); val h = i.height and 1.inv(); if (nv.size != w * h * 3 / 2) nv = ByteArray(w * h * 3 / 2)
        val y = i.planes[0]; val yb = y.buffer; for (r in 0 until h) { yb.position(r * y.rowStride); yb.get(nv, r * w, w) }
        for (c in 0..1) { val p = i.planes[if (c == 0) 2 else 1]; val b = p.buffer; val step = p.pixelStride; val n = (w / 2 - 1) * step + 1; if (line.size < n) line = ByteArray(n); for (r in 0 until h / 2) { b.position(r * p.rowStride); b.get(line, 0, n); var o = w * h + r * w + c; var k = 0; while (k < n) { nv[o] = line[k]; o += 2; k += step } } }
        out.reset(); YuvImage(nv, ImageFormat.NV21, w, h, null).compressToJpeg(Rect(0, 0, w, h), if (height > 720) 78 else 84, out); s.send(Shot(out.toByteArray(), i.imageInfo.rotationDegrees, i.imageInfo.timestamp / 1_000_000))
    }
    private fun note() { val c = camera?.cameraInfo; val z = c?.zoomState?.value; now = JSONObject().put("lens", lens).put("lenses", JSONArray(names)).put("hasLight", c?.hasFlashUnit() == true).put("light", c?.torchState?.value == 1).put("zoom", (z?.zoomRatio ?: 1f).toDouble()).put("zoomMin", (z?.minZoomRatio ?: 1f).toDouble()).put("zoomMax", (z?.maxZoomRatio ?: 1f).toDouble()).put("height", height).put("mic", micOn && micAllowed); server?.tellStatus(); show() }
    private fun command(c: String) {
        val w = c.split(" "); val v = w.getOrNull(1) ?: return
        when (w[0]) { "LENS" -> v.toIntOrNull()?.let { if (it in infos.indices && it != lens) { lens = it; bind() } }; "MIC" -> setMic(v == "1"); "LIGHT" -> camera?.cameraControl?.enableTorch(v == "1"); "ZOOM" -> v.toFloatOrNull()?.let { z -> camera?.cameraInfo?.zoomState?.value?.let { s -> camera?.cameraControl?.setZoomRatio(z.coerceIn(s.minZoomRatio, s.maxZoomRatio)) } }; "HEIGHT" -> v.toIntOrNull()?.let { if ((it == 720 || it == 1080) && it != height) { height = it; bind() } } }
    }

    private fun setMic(on: Boolean) { micOn = on; prefs.edit().putBoolean("mic", on).apply(); if (on && !micAllowed) { if (asked && !shouldShowRequestPermissionRationale(Manifest.permission.RECORD_AUDIO)) startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", packageName, null))) else ask.launch(arrayOf(Manifest.permission.RECORD_AUDIO)) }; note() }

    // ---- the screen
    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()
    private fun text(size: Float, colour: Int = Color.WHITE) = TextView(this).apply { textSize = size; setTextColor(colour) }
    private fun button(t: String, f: () -> Unit) = Button(this).apply { text = t; isAllCaps = false; textSize = 13f; isSingleLine = true; setTextColor(Color.WHITE); minWidth = 0; minimumWidth = 0; stateListAnimator = null; background = GradientDrawable().apply { setColor(0xff383a3f.toInt()); cornerRadius = dp(4).toFloat() }; setPadding(dp(2), 0, dp(2), 0); setOnClickListener { f() } }
    private fun build() {
        val root = FrameLayout(this).apply { setBackgroundColor(0xff17181a.toInt()); fitsSystemWindows = true }; view = PreviewView(this).apply { scaleType = PreviewView.ScaleType.FIT_CENTER; contentDescription = "Camera picture" }; root.addView(view, FrameLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT))
        val top = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(dp(16), dp(12), dp(16), dp(12)); setBackgroundColor(0xd0222326.toInt()) }; state = text(15f); codeText = text(34f).apply { letterSpacing = 0.15f; typeface = android.graphics.Typeface.DEFAULT_BOLD }; address = text(14f, 0xffc8cace.toInt()); obs = text(13f, 0xffa9bfe6.toInt()).apply { setPadding(0, dp(6), 0, dp(4)); setOnClickListener { share() } }; val codeRow = LinearLayout(this).apply { gravity = Gravity.CENTER_VERTICAL }; codeRow.addView(codeText, LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f)); codeRow.addView(button("New code") { code = newCode(); server?.dropAll(); show() }, LinearLayout.LayoutParams(dp(92), dp(40))); top.addView(state); top.addView(codeRow); top.addView(address); top.addView(obs); val track = FrameLayout(this).apply { setBackgroundColor(0xff17181a.toInt()); contentDescription = "Microphone level" }; meter = View(this).apply { setBackgroundColor(0xff35c46a.toInt()); pivotX = 0f; scaleX = 0f }; track.addView(meter, FrameLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT)); top.addView(track, LinearLayout.LayoutParams(MATCH_PARENT, dp(6)).apply { topMargin = dp(4) }); val beat = object : Runnable { override fun run() { if (isDestroyed) return; val l = mic?.level ?: 0f; meter.pivotX = 0f; meter.scaleX = if (l < 0.001f) 0f else ((20 * kotlin.math.log10(l) + 60) / 60).coerceIn(0f, 1f); meter.setBackgroundColor(if (l > 0.98f) 0xffff4b55.toInt() else 0xff35c46a.toInt()); meter.postDelayed(this, 60) } }; meter.post(beat)
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; setPadding(dp(8), dp(8), dp(8), dp(8)); setBackgroundColor(0xd0222326.toInt()) }; light = button("Light") { camera?.let { it.cameraControl.enableTorch(it.cameraInfo.torchState.value != 1) } }; sound = button("Mic") { setMic(!(micOn && micAllowed)) }; quality = button("720p") { height = if (height == 720) 1080 else 720; bind() }
        for (x in listOf(button("Camera") { if (infos.size > 1) { lens = (lens + 1) % infos.size; bind() } }, light, quality, sound, button("Dim") { dim(true) })) row.addView(x, LinearLayout.LayoutParams(0, dp(46), 1f).apply { setMargins(dp(3), 0, dp(3), 0) })
        val all = FrameLayout(this); all.addView(top, FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT, Gravity.TOP)); all.addView(row, FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT, Gravity.BOTTOM)); panel = all; root.addView(all, FrameLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT))
        dark = text(15f, 0xff77797f.toInt()).apply { text = "Still sending. Tap to see the screen"; gravity = Gravity.CENTER; setBackgroundColor(Color.BLACK); visibility = View.GONE; setOnClickListener { dim(false) } }; root.addView(dark, FrameLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT)); setContentView(root)
    }
    private fun dim(on: Boolean) { dark.visibility = if (on) View.VISIBLE else View.GONE; window.attributes = window.attributes.apply { screenBrightness = if (on) 0.01f else WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE } }
    private fun addresses(): List<String> = runCatching { NetworkInterface.getNetworkInterfaces().toList().filter { it.isUp && !it.isLoopback }.sortedBy { if (it.name.startsWith("wlan")) 0 else if (it.name.startsWith("rmnet") || it.name.startsWith("ccmni")) 2 else 1 }.flatMap { n -> n.inetAddresses.toList().filterIsInstance<Inet4Address>().filter { it.isSiteLocalAddress }.map { it.hostAddress ?: "" } } }.getOrDefault(listOf()).filter { it.isNotEmpty() }
    private fun link() = addresses().firstOrNull()?.let { "http://$it:${Server.PORT}/obs?code=$code" }
    private fun share() { link()?.let { startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, it), "Send the OBS address to your computer")) } }
    private fun show() {
        val ok = checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED; val n = server?.watching ?: 0; codeText.text = code.chunked(3).joinToString(" ")
        state.text = when { !ok && asked -> "Allow the camera to go on. Tap here"; server?.problem != null -> server?.problem; n == 0 -> "Ready. In Twinlane Video press + Camera, and type this code:"; n == 1 -> "Sending to 1 place. Code:"; else -> "Sending to $n places. Code:" }; state.setTextColor(if (n > 0) 0xff4fe070.toInt() else Color.WHITE); state.setOnClickListener(if (!ok) View.OnClickListener { startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", packageName, null))) } else null); if (ok) state.isClickable = false
        val a = addresses(); address.text = if (a.isEmpty()) "Not on a network. Join the Wi-Fi your computer is on" else "This phone: " + a.take(2).joinToString(" or "); obs.text = link()?.let { "OBS browser source (tap to send): $it" } ?: ""; light.isEnabled = camera?.cameraInfo?.hasFlashUnit() == true; light.alpha = if (light.isEnabled) 1f else 0.4f; light.text = if (camera?.cameraInfo?.torchState?.value == 1) "Light off" else "Light"; quality.text = "${height}p"; val live = micOn && micAllowed; sound.text = if (live) "Mic on" else "Mic off"; (sound.background as GradientDrawable).setColor(if (live) 0xff2f6f49.toInt() else 0xff383a3f.toInt())
    }
    override fun onResume() { super.onResume(); show() }
}
