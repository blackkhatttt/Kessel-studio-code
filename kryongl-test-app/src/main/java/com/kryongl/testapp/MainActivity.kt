package com.kryongl.testapp

import android.app.Activity
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.os.Bundle
import android.view.Gravity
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
    private lateinit var preview: GraphicsPreview
    private var previewRunning = true

    private val colorBackground = 0xFF10151F.toInt()
    private val colorPanel = 0xFF1B2636.toInt()
    private val colorAccent = 0xFF78C7FF.toInt()
    private val colorForeground = 0xFFE7EDF5.toInt()
    private val muted = 0xFF9EADBF.toInt()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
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
            "Android Canvas preview — measures the device's UI drawing path. " +
                "This is not yet a KryonGL Vulkan rendering benchmark.",
            12f, muted, false
        ).apply { setPadding(0, 0, 0, dp(10)) })

        previewStats = text("FPS: --   |   Frame: -- ms", 12f, colorAccent, true)
        content.addView(previewStats)

        preview = GraphicsPreview().apply {
            setBackgroundColor(0xFF0B1018.toInt())
        }
        val previewParams = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, dp(230)
        ).apply { topMargin = dp(8) }
        content.addView(preview, previewParams)

        content.addView(actionButton("PAUSE / RESUME PREVIEW") {
            previewRunning = !previewRunning
            preview.running = previewRunning
            Toast.makeText(
                this,
                if (previewRunning) "Preview resumed" else "Preview paused",
                Toast.LENGTH_SHORT
            ).show()
        })

        content.addView(sectionTitle("TEST PLAN"))
        content.addView(text(
            "1. Vulkan instance creation\n" +
                "2. Physical GPU enumeration\n" +
                "3. Android graphics preview and frame timing\n" +
                "4. Next: Android surface, swapchain and native Vulkan draw calls",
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

    private inner class GraphicsPreview : View(this@MainActivity) {
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
        private var lastFrameNs = 0L
        private var frameCount = 0
        private var fpsWindowStart = System.nanoTime()
        private var angle = 0f
        var running = true

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            val frameStart = System.nanoTime()
            val widthF = width.toFloat()
            val heightF = height.toFloat()
            val centerX = widthF / 2f
            val centerY = heightF / 2f

            paint.style = Paint.Style.STROKE
            paint.strokeWidth = 2f
            paint.color = 0xFF34475F.toInt()
            val spacing = dp(28).toFloat()
            var x = 0f
            while (x < widthF) {
                canvas.drawLine(x, 0f, x, heightF, paint)
                x += spacing
            }
            var y = 0f
            while (y < heightF) {
                canvas.drawLine(0f, y, widthF, y, paint)
                y += spacing
            }

            val radius = min(widthF, heightF) * 0.22f
            paint.style = Paint.Style.STROKE
            paint.strokeWidth = dp(3).toFloat()
            paint.color = colorAccent
            canvas.drawCircle(centerX, centerY, radius, paint)

            paint.style = Paint.Style.FILL
            paint.color = 0xFFB7E4FF.toInt()
            val orbit = radius * 1.45f
            val radians = Math.toRadians(angle.toDouble())
            val dotX = centerX + kotlin.math.cos(radians).toFloat() * orbit
            val dotY = centerY + kotlin.math.sin(radians).toFloat() * orbit
            canvas.drawCircle(dotX, dotY, dp(8).toFloat(), paint)

            paint.color = 0xFF9BB5D1.toInt()
            paint.textSize = dp(12).toFloat()
            canvas.drawText("KRYONGL / 2D PREVIEW", dp(12).toFloat(), dp(22).toFloat(), paint)

            if (running) {
                angle = (angle + 1.8f) % 360f
                frameCount++
                val now = System.nanoTime()
                if (now - fpsWindowStart >= 1_000_000_000L) {
                    val fps = frameCount * 1_000_000_000.0 / (now - fpsWindowStart)
                    val frameMs = if (lastFrameNs == 0L) 0.0
                        else (frameStart - lastFrameNs) / 1_000_000.0
                    previewStats.text = "FPS: ${"%.1f".format(fps)}   |   Frame interval: ${"%.2f".format(frameMs)} ms"
                    frameCount = 0
                    fpsWindowStart = now
                }
                lastFrameNs = frameStart
                postInvalidateOnAnimation()
            }
        }
    }
}
