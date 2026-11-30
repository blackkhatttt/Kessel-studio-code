package com.kessel.studiocode

import android.app.Activity
import android.content.Intent
import android.graphics.Color
import android.graphics.Typeface
import android.net.Uri
import android.os.Bundle
import android.text.Editable
import android.text.TextWatcher
import android.view.Gravity
import android.view.ViewGroup
import android.view.inputmethod.InputMethodManager
import android.content.Context
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import java.io.BufferedReader
import java.io.InputStreamReader

class MainActivity : Activity() {

    private lateinit var editor: EditText
    private lateinit var fileTitle: TextView
    private lateinit var statusText: TextView

    private var currentUri: Uri? = null
    private var currentName: String = "untitled.txt"
    private var isDirty: Boolean = false
    private var suppressDirtyChange: Boolean = false

    companion object {
        private const val REQUEST_OPEN = 1001
        private const val REQUEST_SAVE_AS = 1002

        private const val BG = Color.rgb(21, 25, 35)
        private const val PANEL = Color.rgb(32, 41, 56)
        private const val PANEL_DARK = Color.rgb(27, 34, 47)
        private const val TEXT = Color.rgb(225, 232, 241)
        private const val MUTED = Color.rgb(151, 166, 186)
        private const val ACCENT = Color.rgb(128, 197, 255)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildInterface()
        updateStatus("Ready")
    }

    private fun buildInterface() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(BG)
            setPadding(dp(12), dp(10), dp(12), dp(8))
        }

        val header = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }

        val brand = TextView(this).apply {
            text = "KESSEL"
            textSize = 21f
            setTextColor(Color.WHITE)
            typeface = Typeface.DEFAULT_BOLD
        }

        val subtitle = TextView(this).apply {
            text = "  STUDIO CODE"
            textSize = 11f
            setTextColor(ACCENT)
            typeface = Typeface.DEFAULT_BOLD
        }

        header.addView(brand)
        header.addView(subtitle)
        root.addView(header, LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, dp(42)
        ))

        fileTitle = TextView(this).apply {
            text = currentName
            textSize = 13f
            setTextColor(TEXT)
            setPadding(dp(10), dp(10), dp(10), dp(10))
            setBackgroundColor(PANEL)
        }
        val titleParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT
        )
        titleParams.topMargin = dp(8)
        root.addView(fileTitle, titleParams)

        val toolbar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }

        toolbar.addView(makeButton("New") { createNewDocument() })
        toolbar.addView(makeButton("Open") { openDocument() })
        toolbar.addView(makeButton("Save") { saveDocument() })
        val toolbarParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, dp(48)
        )
        toolbarParams.topMargin = dp(8)
        root.addView(toolbar, toolbarParams)

        editor = EditText(this).apply {
            setTextColor(TEXT)
            setHintTextColor(MUTED)
            hint = "// Start writing code..."
            textSize = 14f
            typeface = Typeface.MONOSPACE
            gravity = Gravity.TOP or Gravity.START
            setPadding(dp(12), dp(12), dp(12), dp(12))
            setBackgroundColor(PANEL_DARK)
            setSingleLine(false)
            isHorizontallyScrolling = true
            inputType = android.text.InputType.TYPE_CLASS_TEXT or
                android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE or
                android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
            setText("")
        }

        val editorParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f
        )
        editorParams.topMargin = dp(8)
        root.addView(editor, editorParams)

        statusText = TextView(this).apply {
            textSize = 11f
            setTextColor(MUTED)
            setPadding(dp(4), dp(8), dp(4), dp(4))
            text = "Kessel 0.1.0  |  Plain text"
        }
        root.addView(statusText)

        editor.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) = Unit
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                if (!suppressDirtyChange) {
                    isDirty = true
                    updateTitle()
                    updateStatus("Modified")
                }
            }
            override fun afterTextChanged(s: Editable?) = Unit
        })

        setContentView(root)
    }

    private fun makeButton(label: String, action: () -> Unit): Button {
        return Button(this).apply {
            text = label
            textSize = 12f
            isAllCaps = false
            setTextColor(TEXT)
            setBackgroundColor(PANEL)
            setPadding(dp(8), 0, dp(8), 0)
            setOnClickListener { action() }
            val params = LinearLayout.LayoutParams(0, dp(42), 1f)
            params.marginEnd = dp(5)
            layoutParams = params
        }
    }

    private fun createNewDocument() {
        currentUri = null
        currentName = "untitled.txt"
        suppressDirtyChange = true
        editor.setText("")
        suppressDirtyChange = false
        isDirty = false
        updateTitle()
        updateStatus("New document")
        editor.requestFocus()
        showKeyboard()
    }

    private fun openDocument() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "text/*"
        }
        startActivityForResult(intent, REQUEST_OPEN)
    }

    private fun saveDocument() {
        val uri = currentUri
        if (uri == null) {
            saveAs()
            return
        }
        writeToUri(uri)
    }

    private fun saveAs() {
        val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "text/plain"
            putExtra(Intent.EXTRA_TITLE, currentName)
        }
        startActivityForResult(intent, REQUEST_SAVE_AS)
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK) return
        val uri = data?.data ?: return

        when (requestCode) {
            REQUEST_OPEN -> readFromUri(uri)
            REQUEST_SAVE_AS -> {
                currentUri = uri
                currentName = queryDisplayName(uri) ?: currentName
                writeToUri(uri)
            }
        }
    }

    private fun readFromUri(uri: Uri) {
        try {
            val content = contentResolver.openInputStream(uri)?.use { input ->
                BufferedReader(InputStreamReader(input, Charsets.UTF_8)).readText()
            } ?: ""
            currentUri = uri
            currentName = queryDisplayName(uri) ?: "document.txt"
            suppressDirtyChange = true
            editor.setText(content)
            editor.setSelection(editor.text.length)
            suppressDirtyChange = false
            isDirty = false
            updateTitle()
            updateStatus("Opened")
            editor.requestFocus()
        } catch (error: Exception) {
            showMessage("Could not open file: ${error.message}")
        }
    }

    private fun writeToUri(uri: Uri) {
        try {
            contentResolver.openOutputStream(uri, "wt")?.use { output ->
                output.write(editor.text.toString().toByteArray(Charsets.UTF_8))
                output.flush()
            } ?: throw IllegalStateException("Could not open destination")
            isDirty = false
            updateTitle()
            updateStatus("Saved")
            showMessage("File saved")
        } catch (error: Exception) {
            showMessage("Could not save file: ${error.message}")
        }
    }

    private fun queryDisplayName(uri: Uri): String? {
        return try {
            contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME),
                null, null, null)?.use { cursor ->
                if (cursor.moveToFirst()) {
                    cursor.getString(0)
                } else null
            }
        } catch (_: Exception) {
            null
        }
    }

    private fun updateTitle() {
        fileTitle.text = currentName + if (isDirty) "  •" else ""
    }

    private fun updateStatus(message: String) {
        statusText.text = "Kessel 0.1.0  |  $message"
    }

    private fun showKeyboard() {
        val manager = getSystemService(Context.INPUT_METHOD_SERVICE) as InputMethodManager
        manager.showSoftInput(editor, InputMethodManager.SHOW_IMPLICIT)
    }

    private fun showMessage(message: String) {
        Toast.makeText(this, message, Toast.LENGTH_SHORT).show()
    }

    private fun dp(value: Int): Int =
        (value * resources.displayMetrics.density).toInt()
}
