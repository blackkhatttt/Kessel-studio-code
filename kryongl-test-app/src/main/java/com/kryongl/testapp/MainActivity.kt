package com.kryongl.testapp

import android.app.Activity
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.os.Bundle
import android.os.Handler
import android.os.HandlerThread
import android.view.Gravity
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import kotlin.math.min

class MainActivity : Activity() {
    private lateinit var diagnosticsText: TextView
    private lateinit var previewStats: TextView
    private lateinit var preview: SurfaceView
    private lateinit var renderThread: HandlerThread
    private lateinit var renderHandler: Handler
    @Volatile private var previewRunning = true

    private val colorBackground = 0xFF10151F.toInt()
    private val colorPanel = 0xFF1B2636.toInt()
    private val colorAccent = 0xFF78C7FF.toInt()
    private val colorForeground = 0xFFE7EDF5.toInt()
    private val muted = 0xFF9EADBF.toInt()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        renderThread = HandlerThread("KryonGL-Vulkan-Render").apply { start() }
        renderHandler = Handler(renderThread.looper)
        buildUi()
        runDiagnostics()
    }

    private fun buildUi() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(colorBackground)
        }

        val scroll = ScrollView(this)
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(18), dp(22), dp(18), dp(24))
        }

        content.addView(text("KRYONGL", 26f, colorForeground, true))
        content.addView(text("ANDROID TEST LAB  •  0.1.0", 11f, colorAccent, true).apply {
            setPadding(0, dp(3), 0, dp(18))
        })

        content.addView(sectionTitle("VULKAN DIAGNOSTICS"))
        diagnosticsText = text("Checking Vulkan...", 13f, colorForeground, false).apply {
            setPadding(dp(14), dp(14), dp(14), dp(14))
            setBackgroundColor(colorPanel)
        }
        content.addView(diagnosticsText, matchWrap())
        content.addView(actionButton("RUN GPU DIAGNOSTICS") { runDiagnostics() })

        content.addView(sectionTitle("GRAPHICS PREVIEW"))
        content.addView(text(
            "Native Vulkan output presented through an Android SurfaceView.",
            12f, muted, false
        ).apply { setPadding(0, 0, 0, dp(10)) })

        previewStats = text("FPS: --   |   Frame: -- ms", 12f, colorAccent, true)
        content.addView(previewStats)

        preview = SurfaceView(this).apply {
            setBackgroundColor(0xFF0B1018.toInt())
        }
        val previewParams = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, dp(230)
        ).apply { topMargin = dp(8) }
        content.addView(preview, previewParams)
        preview.holder.addCallback(object : SurfaceHolder.Callback {
            override fun surfaceCreated(holder: SurfaceHolder) {
                renderHandler.post {
                    val status = try {
                        NativeBridge.startRenderer(holder.surface)
                    } catch (error: Throwable) {
                        "Vulkan renderer error: ${error.message ?: error.javaClass.simpleName}"
                    }
                    runOnUiThread {
                        diagnosticsText.text = status
                        previewRunning = status.startsWith("Vulkan renderer ready")
                        previewStats.text = if (previewRunning) "Rendering: Vulkan / swapchain" else "Rendering unavailable"
                    }
                    if (status.startsWith("Vulkan renderer ready")) {
                        renderHandler.removeCallbacks(renderLoop)
                        renderHandler.post(renderLoop)
                    }
                }
            }

            override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) = Unit

            override fun surfaceDestroyed(holder: SurfaceHolder) {
                previewRunning = false
                renderHandler.removeCallbacks(renderLoop)
                renderHandler.post { NativeBridge.stopRenderer() }
            }
        })

        content.addView(actionButton("PAUSE / RESUME PREVIEW") {
            previewRunning = !previewRunning
            if (previewRunning) renderHandler.post(renderLoop)
            else renderHandler.removeCallbacks(renderLoop)
            Toast.makeText(
                this,
                if (previewRunning) "Vulkan rendering resumed" else "Vulkan rendering paused",
                Toast.LENGTH_SHORT
            ).show()
        })

        content.addView(sectionTitle("TEST PLAN"))
        content.addView(text(
            "1. Vulkan instance creation\n" +
                "2. Physical GPU enumeration\n" +
                "3. Android SurfaceView + Vulkan surface\n" +
                "4. Swapchain, render pass, command buffers and presentation",
            12f, muted, false
        ))

        content.addView(text(
            "KryonGL is an independent graphics API. Vulkan is accessed by its native backend.",
            11f, muted, false
        ).apply { setPadding(0, dp(20), 0, 0) })

        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
        ))
        setContentView(root)
    }

    private fun runDiagnostics() {
        diagnosticsText.text = "Running native Vulkan diagnostics..."
        Thread {
            val result = try {
                NativeBridge.runDiagnostics()
            } catch (error: Throwable) {
                "Native bridge error: ${error.message ?: error.javaClass.simpleName}"
            }
            runOnUiThread { diagnosticsText.text = result }
        }.start()
    }

    private fun sectionTitle(value: String): TextView =
        text(value, 12f, colorAccent, true).apply {
            setPadding(0, dp(22), 0, dp(9))
        }

    private fun text(value: String, size: Float, color: Int, bold: Boolean): TextView =
        TextView(this).apply {
            text = value
            textSize = size
            setTextColor(color)
            if (bold) setTypeface(typeface, android.graphics.Typeface.BOLD)
        }

    private fun actionButton(label: String, action: () -> Unit): Button =
        Button(this).apply {
            text = label
            textSize = 11f
            isAllCaps = false
            setTextColor(colorForeground)
            setBackgroundColor(colorPanel)
            setOnClickListener { action() }
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(48)
            ).apply { topMargin = dp(8) }
        }

    private fun matchWrap() = LinearLayout.LayoutParams(
        LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
    )

    private fun dp(value: Int) = (value * resources.displayMetrics.density).toInt()

    private val renderLoop = object : Runnable {
        private var frameCount = 0
        private var lastStatsTime = System.nanoTime()

        override fun run() {
            if (!previewRunning) return

            try {
                val frameError = NativeBridge.drawFrame()
                if (frameError.isNotEmpty()) {
                    previewRunning = false
                    runOnUiThread {
                        previewStats.text = "Vulkan frame error: $frameError"
                        diagnosticsText.text = "Renderer stopped while drawing a frame.\\n$frameError"
                    }
                    return
                }
            } catch (error: Throwable) {
                previewRunning = false
                runOnUiThread {
                    previewStats.text = "Native rendering error"
                    diagnosticsText.text = "Native frame call failed: ${error.message ?: error.javaClass.simpleName}"
                }
                return
            }

            frameCount += 1
            val now = System.nanoTime()
            val elapsed = now - lastStatsTime
            if (elapsed >= 1_000_000_000L) {
                val fps = frameCount * 1_000_000_000.0 / elapsed.toDouble()
                val frameMs = 1000.0 / fps
                runOnUiThread {
                    previewStats.text = "Vulkan: %.1f FPS  |  %.2f ms/frame".format(fps, frameMs)
                }
                frameCount = 0
                lastStatsTime = now
            }

            renderHandler.postDelayed(this, 16L)
        }
    }

    override fun onDestroy() {
        if (::renderHandler.isInitialized) {
            renderHandler.removeCallbacks(renderLoop)
            renderHandler.post { NativeBridge.stopRenderer() }
        }
        if (::renderThread.isInitialized) renderThread.quitSafely()
        super.onDestroy()
    }
}
