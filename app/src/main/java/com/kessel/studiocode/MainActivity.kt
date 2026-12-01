package com.kessel.studiocode

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import android.content.Intent
import android.provider.DocumentsContract
import android.provider.DocumentsContract.Document
import android.graphics.Color
import android.graphics.Typeface
import android.net.Uri
import android.os.Bundle
import android.text.Editable
import android.text.TextWatcher
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputMethodManager
import android.widget.Button
import android.widget.EditText
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import java.io.BufferedReader
import java.io.InputStreamReader

class MainActivity : Activity() {
    private lateinit var editor: EditText
    private lateinit var fileTitle: TextView
    private lateinit var statusText: TextView
    private lateinit var explorer: LinearLayout
    private lateinit var tabs: LinearLayout
    private lateinit var terminalPanel: LinearLayout
    private lateinit var terminalOutput: TextView
    private lateinit var terminalInput: EditText

    private val files = linkedMapOf<String, String>()
    private val fileUris = mutableMapOf<String, Uri>()
    private var currentName = "main.cpp"
    private var isDirty = false
    private var suppressChanges = false
    private var terminalVisible = true
    private var projectTreeUri: Uri? = null
    private var projectRootDocumentId: String? = null
    private val expandedFolders = mutableSetOf<String>()

    companion object {
        private const val REQUEST_OPEN = 1001
        private const val REQUEST_SAVE_AS = 1002
        private const val REQUEST_OPEN_FOLDER = 1003
        private val BG = Color.rgb(30, 30, 30)
        private val SIDE = Color.rgb(37, 37, 38)
        private val PANEL = Color.rgb(45, 45, 48)
        private val TEXT = Color.rgb(220, 220, 220)
        private val MUTED = Color.rgb(150, 150, 150)
        private val ACCENT = Color.rgb(0, 122, 204)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        files["main.cpp"] = "#include <iostream>\n\nint main() {\n    std::cout << \"Hello from KESSEL!\" << std::endl;\n    return 0;\n}\n"
        files["player.nxs"] = "node Player : Character3D\n\n    var speed = 5.0\n\n    func ready():\n        print(\"Player ready\")\n"
        files["README.md"] = "# KESSEL PROJECT\n\nWelcome to Kessel Studio Code.\n"
        buildInterface()
        openProjectFile(currentName)
        appendTerminal("KESSEL Studio Code 0.2.0")
        appendTerminal("Integrated terminal ready. Type 'help'.")
    }

    private fun buildInterface() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(BG)
        }
        val toolbar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(8), 0, dp(5), 0)
            setBackgroundColor(BG)
        }
        toolbar.addView(label("KESSEL", 17f, Color.WHITE, true),
            LinearLayout.LayoutParams(0, dp(46), 1f))
        toolbar.addView(actionButton("+", dp(40)) { createProjectFile() })
        toolbar.addView(actionButton("Folder", dp(66)) { openProjectFolder() })
        toolbar.addView(actionButton("Open", dp(58)) { openDocument() })
        toolbar.addView(actionButton("Find", dp(52)) { showFindReplace() })
        toolbar.addView(actionButton("Save", dp(58)) { saveDocument() })
        toolbar.addView(actionButton("Terminal", dp(76)) { toggleTerminal() })
        root.addView(toolbar)

        val workspace = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val sidebar = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(SIDE)
        }
        sidebar.addView(label("EXPLORER", 11f, TEXT, true).apply {
            setPadding(dp(12), dp(14), dp(4), dp(12))
        })
        sidebar.addView(label("▾  PROJECT FILES", 10f, MUTED, true).apply {
            setPadding(dp(10), dp(5), dp(4), dp(8))
        })
        explorer = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        sidebar.addView(ScrollView(this).apply { addView(explorer) },
            LinearLayout.LayoutParams(-1, 0, 1f))
        workspace.addView(sidebar, LinearLayout.LayoutParams(dp(155), -1))

        val center = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(BG)
        }
        tabs = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            setBackgroundColor(SIDE)
        }
        center.addView(HorizontalScrollView(this).apply {
            isHorizontalScrollBarEnabled = false
            addView(tabs)
        }, LinearLayout.LayoutParams(-1, dp(40)))
        fileTitle = label(currentName, 11f, TEXT, false).apply {
            setPadding(dp(12), dp(7), dp(6), dp(7))
            setBackgroundColor(BG)
        }
        center.addView(fileTitle)

        editor = EditText(this).apply {
            setTextColor(TEXT)
            setHintTextColor(MUTED)
            hint = "// Write your code here"
            textSize = 14f
            typeface = Typeface.MONOSPACE
            gravity = Gravity.TOP or Gravity.START
            setPadding(dp(14), dp(12), dp(14), dp(12))
            setBackgroundColor(BG)
            setSingleLine(false)
            setHorizontallyScrolling(true)
            inputType = android.text.InputType.TYPE_CLASS_TEXT or
                android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE or
                android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
        }
        center.addView(editor, LinearLayout.LayoutParams(-1, 0, 1f))
        terminalPanel = buildTerminal()
        center.addView(terminalPanel, LinearLayout.LayoutParams(-1, dp(170)))
        workspace.addView(center, LinearLayout.LayoutParams(0, -1, 1f))
        root.addView(workspace, LinearLayout.LayoutParams(-1, 0, 1f))

        statusText = label("KESSEL 0.2.0  |  UTF-8", 10f, Color.WHITE, false).apply {
            setPadding(dp(10), dp(5), dp(8), dp(5))
            setBackgroundColor(ACCENT)
        }
        root.addView(statusText)
        setContentView(root)

        editor.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) = Unit
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                if (!suppressChanges) {
                    files[currentName] = s?.toString() ?: ""
                    isDirty = true
                    refreshTabs()
                    refreshExplorer()
                    updateStatus("Modified")
                }
            }
            override fun afterTextChanged(s: Editable?) = Unit
        })
    }

    private fun buildTerminal(): LinearLayout {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(24, 24, 24))
        }
        val heading = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(10), 0, dp(5), 0)
            setBackgroundColor(SIDE)
        }
        heading.addView(label("TERMINAL", 11f, TEXT, true),
            LinearLayout.LayoutParams(0, dp(32), 1f))
        heading.addView(actionButton("Clear", dp(58)) { terminalOutput.text = "" })
        panel.addView(heading)
        terminalOutput = label("", 11f, TEXT, false).apply {
            typeface = Typeface.MONOSPACE
            setPadding(dp(10), dp(6), dp(8), dp(5))
        }
        panel.addView(ScrollView(this).apply { addView(terminalOutput) },
            LinearLayout.LayoutParams(-1, 0, 1f))
        val row = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(8), 0, dp(7), dp(4))
        }
        row.addView(label(">", 14f, Color.rgb(110, 190, 130), true))
        terminalInput = EditText(this).apply {
            hint = "Enter command..."
            textSize = 12f
            typeface = Typeface.MONOSPACE
            setTextColor(TEXT)
            setHintTextColor(MUTED)
            setSingleLine(true)
            setBackgroundColor(Color.TRANSPARENT)
            imeOptions = EditorInfo.IME_ACTION_DONE
            setOnEditorActionListener { _, _, _ ->
                executeTerminalCommand()
                true
            }
        }
        row.addView(terminalInput, LinearLayout.LayoutParams(0, dp(40), 1f))
        row.addView(actionButton("Run", dp(52)) { executeTerminalCommand() })
        panel.addView(row)
        return panel
    }

    private fun refreshExplorer() {
        if (!::explorer.isInitialized) return
        explorer.removeAllViews()
        val treeUri = projectTreeUri
        val rootId = projectRootDocumentId
        if (treeUri != null && rootId != null) {
            val rootName = queryDisplayName(treeUri) ?: "PROJECT"
            explorer.addView(label("▾  $rootName", 10f, MUTED, true).apply {
                setPadding(dp(8), dp(8), dp(2), dp(8))
            })
            appendTreeChildren(treeUri, rootId, "", 0)
            return
        }
        files.keys.forEach { name ->
            val kind = when {
                name.endsWith(".cpp") || name.endsWith(".hpp") || name.endsWith(".h") -> "C++"
                name.endsWith(".nxs") -> "NXS"
                name.endsWith(".md") -> "MD"
                else -> "TXT"
            }
            explorer.addView(label("  $kind   $name", 11f, TEXT, false).apply {
                setPadding(dp(6), dp(10), dp(2), dp(10))
                setBackgroundColor(if (name == currentName) Color.rgb(55, 55, 58) else SIDE)
                setOnClickListener { openProjectFile(name) }
            })
        }
    }

    private fun appendTreeChildren(treeUri: Uri, parentId: String, parentPath: String, depth: Int) {
        if (depth > 8) return
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, parentId)
        val entries = mutableListOf<Triple<String, String, Boolean>>()
        try {
            contentResolver.query(
                childrenUri,
                arrayOf(Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME, Document.COLUMN_MIME_TYPE),
                null, null, null
            )?.use { cursor ->
                val idColumn = cursor.getColumnIndexOrThrow(Document.COLUMN_DOCUMENT_ID)
                val nameColumn = cursor.getColumnIndexOrThrow(Document.COLUMN_DISPLAY_NAME)
                val mimeColumn = cursor.getColumnIndexOrThrow(Document.COLUMN_MIME_TYPE)
                while (cursor.moveToNext()) {
                    val id = cursor.getString(idColumn)
                    val name = cursor.getString(nameColumn) ?: continue
                    val isDirectory = cursor.getString(mimeColumn) == Document.MIME_TYPE_DIR
                    entries.add(Triple(id, name, isDirectory))
                }
            }
        } catch (error: Exception) {
            explorer.addView(label("  Unable to read folder: ${error.message}", 10f, MUTED, false))
            return
        }

        entries.sortWith(compareByDescending<Triple<String, String, Boolean>> { it.third }.thenBy { it.second.lowercase() })
        entries.forEach { (documentId, name, isDirectory) ->
            val relativePath = if (parentPath.isEmpty()) name else "$parentPath/$name"
            val prefix = "  ".repeat(depth + 1)
            val documentUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, documentId)
            if (isDirectory) {
                val expanded = expandedFolders.contains(documentId)
                explorer.addView(label(prefix + (if (expanded) "▾  " else "▸  ") + name, 11f, TEXT, false).apply {
                    setPadding(dp(5), dp(9), dp(2), dp(9))
                    setOnClickListener {
                        if (expanded) expandedFolders.remove(documentId) else expandedFolders.add(documentId)
                        refreshExplorer()
                    }
                })
                if (expanded) appendTreeChildren(treeUri, documentId, relativePath, depth + 1)
            } else {
                val kind = when {
                    name.endsWith(".cpp", true) || name.endsWith(".hpp", true) || name.endsWith(".h", true) -> "C++"
                    name.endsWith(".nxs", true) -> "NXS"
                    name.endsWith(".md", true) -> "MD"
                    name.endsWith(".kt", true) -> "KT"
                    else -> "FILE"
                }
                explorer.addView(label(prefix + "  $kind  $name", 10f, TEXT, false).apply {
                    setPadding(dp(5), dp(9), dp(2), dp(9))
                    setBackgroundColor(if (relativePath == currentName) Color.rgb(55, 55, 58) else SIDE)
                    setOnClickListener { openTreeFile(relativePath, documentUri) }
                })
            }
        }
    }

    private fun openTreeFile(relativePath: String, uri: Uri) {
        try {
            val content = contentResolver.openInputStream(uri)?.use {
                BufferedReader(InputStreamReader(it, Charsets.UTF_8)).readText()
            } ?: ""
            files[relativePath] = content
            fileUris[relativePath] = uri
            openProjectFile(relativePath)
            updateStatus("Opened $relativePath")
        } catch (error: Exception) {
            toast("Open failed: ${error.message}")
        }
    }

    private fun openProjectFolder() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).apply {
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or
                Intent.FLAG_GRANT_WRITE_URI_PERMISSION or
                Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION)
        }
        startActivityForResult(intent, REQUEST_OPEN_FOLDER)
    }

    private fun refreshTabs() {
        if (!::tabs.isInitialized) return
        tabs.removeAllViews()
        files.keys.forEach { name ->
            tabs.addView(label((if (name == currentName && isDirty) "● " else "") + name,
                11f, if (name == currentName) TEXT else MUTED, false).apply {
                setPadding(dp(12), dp(12), dp(12), dp(9))
                setBackgroundColor(if (name == currentName) BG else SIDE)
                setOnClickListener { openProjectFile(name) }
            })
        }
    }

    private fun openProjectFile(name: String) {
        if (::editor.isInitialized && files.containsKey(currentName)) {
            files[currentName] = editor.text.toString()
        }
        currentName = name
        isDirty = false
        suppressChanges = true
        editor.setText(files[name] ?: "")
        editor.setSelection(editor.text.length)
        suppressChanges = false
        fileTitle.text = name
        refreshExplorer()
        refreshTabs()
        updateStatus("Editing " + name)
    }

    private fun createProjectFile() {
        val name = "new_file_" + (files.size + 1) + ".txt"
        val treeUri = projectTreeUri
        val rootId = projectRootDocumentId
        if (treeUri != null && rootId != null) {
            try {
                val parentUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, rootId)
                val createdUri = DocumentsContract.createDocument(
                    contentResolver, parentUri, "text/plain", name
                ) ?: throw IllegalStateException("The selected provider could not create the file")
                fileUris[name] = createdUri
                files[name] = ""
                openProjectFile(name)
                refreshExplorer()
                updateStatus("Created $name in project folder")
            } catch (error: Exception) {
                toast("Create failed: ${error.message}")
                return
            }
        } else {
            files[name] = ""
            openProjectFile(name)
            updateStatus("Created temporary file — open a project folder to create real files")
        }
        editor.requestFocus()
        showKeyboard()
    }

    private fun openDocument() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
        }
        startActivityForResult(intent, REQUEST_OPEN)
    }


    private fun showFindReplace() {
        val searchInput = EditText(this).apply {
            hint = "Find text"
            setSingleLine(true)
        }
        val replacementInput = EditText(this).apply {
            hint = "Replace with"
            setSingleLine(true)
        }
        val fields = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(8), dp(20), 0)
            addView(searchInput)
            addView(replacementInput)
        }
        val dialog = AlertDialog.Builder(this)
            .setTitle("Find and replace")
            .setView(fields)
            .setNeutralButton("Find next", null)
            .setPositiveButton("Replace all", null)
            .setNegativeButton("Close", null)
            .create()
        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener {
                val query = searchInput.text.toString()
                if (query.isEmpty()) {
                    toast("Enter text to find")
                } else {
                    val source = editor.text.toString()
                    val startAt = if (editor.selectionEnd >= 0) editor.selectionEnd else 0
                    val found = source.indexOf(query, startAt).takeIf { it >= 0 }
                        ?: source.indexOf(query)
                    if (found >= 0) {
                        editor.requestFocus()
                        editor.setSelection(found, found + query.length)
                        updateStatus("Match found")
                    } else {
                        toast("No matches found")
                    }
                }
            }
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
                val query = searchInput.text.toString()
                if (query.isEmpty()) {
                    toast("Enter text to find")
                } else {
                    val updated = editor.text.toString().replace(query, replacementInput.text.toString())
                    editor.setText(updated)
                    updateStatus("Replaced all matches")
                    dialog.dismiss()
                }
            }
        }
        dialog.show()
    }

    private fun saveDocument() {
        val uri = fileUris[currentName]
        if (uri != null) {
            writeToUri(uri)
        } else {
            val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "text/plain"
                putExtra(Intent.EXTRA_TITLE, currentName)
            }
            startActivityForResult(intent, REQUEST_SAVE_AS)
        }
    }

    @Deprecated("Deprecated in Android API")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK) return
        val uri = data?.data ?: return
        if (requestCode == REQUEST_OPEN_FOLDER) {
            try {
                contentResolver.takePersistableUriPermission(
                    uri,
                    Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                )
                projectTreeUri = uri
                projectRootDocumentId = DocumentsContract.getTreeDocumentId(uri)
                expandedFolders.clear()
                refreshExplorer()
                updateStatus("Project folder opened")
                toast("Project folder connected")
            } catch (error: Exception) {
                toast("Folder access failed: ${error.message}")
            }
        } else if (requestCode == REQUEST_OPEN) {
            try {
                val content = contentResolver.openInputStream(uri)?.use {
                    BufferedReader(InputStreamReader(it, Charsets.UTF_8)).readText()
                } ?: ""
                val name = queryDisplayName(uri) ?: "opened_file.txt"
                files[name] = content
                fileUris[name] = uri
                openProjectFile(name)
                updateStatus("Opened " + name)
            } catch (error: Exception) {
                toast("Open failed: " + error.message)
            }
        } else if (requestCode == REQUEST_SAVE_AS) {
            fileUris[currentName] = uri
            writeToUri(uri)
        }
    }

    private fun writeToUri(uri: Uri) {
        try {
            contentResolver.openOutputStream(uri, "wt")?.use {
                it.write(editor.text.toString().toByteArray(Charsets.UTF_8))
                it.flush()
            } ?: error("Unable to open destination")
            files[currentName] = editor.text.toString()
            isDirty = false
            refreshTabs()
            refreshExplorer()
            updateStatus("Saved " + currentName)
            toast("Saved " + currentName)
        } catch (error: Exception) {
            toast("Save failed: " + error.message)
        }
    }

    private fun queryDisplayName(uri: Uri): String? = try {
        contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME),
            null, null, null)?.use { if (it.moveToFirst()) it.getString(0) else null }
    } catch (_: Exception) { null }

    private fun executeTerminalCommand() {
        val command = terminalInput.text.toString().trim()
        if (command.isEmpty()) return
        appendTerminal("kessel> " + command)
        terminalInput.setText("")
        val args = command.split(Regex("\\s+"), limit = 2)
        when (args[0].lowercase()) {
            "help" -> {
                appendTerminal("help     Show commands")
                appendTerminal("clear    Clear terminal")
                appendTerminal("version  Show KESSEL version")
                appendTerminal("files    List project files")
                appendTerminal("cat NAME Print a project file")
                appendTerminal("echo TXT Print text")
                appendTerminal("run      Check build integration")
            }
            "clear", "cls" -> terminalOutput.text = ""
            "version" -> appendTerminal("KESSEL Studio Code 0.2.0")
            "files", "ls" -> files.keys.forEach { appendTerminal(it) }
            "cat" -> appendTerminal(args.getOrNull(1)?.let { files[it] } ?: "File not found.")
            "echo" -> appendTerminal(args.getOrNull(1) ?: "")
            "run" -> appendTerminal("Compiler/runtime is not connected yet.")
            else -> appendTerminal("Unknown command. Type help.")
        }
    }

    private fun appendTerminal(line: String) {
        if (::terminalOutput.isInitialized) terminalOutput.append(line + "\n")
    }

    private fun toggleTerminal() {
        terminalVisible = !terminalVisible
        terminalPanel.visibility = if (terminalVisible) View.VISIBLE else View.GONE
    }

    private fun actionButton(title: String, width: Int, action: () -> Unit): Button =
        Button(this).apply {
            text = title
            textSize = 10f
            isAllCaps = false
            setTextColor(TEXT)
            setPadding(dp(2), 0, dp(2), 0)
            setBackgroundColor(PANEL)
            setOnClickListener { action() }
            layoutParams = LinearLayout.LayoutParams(width, dp(34)).apply {
                marginEnd = dp(4)
            }
        }

    private fun label(value: String, size: Float, color: Int, bold: Boolean): TextView =
        TextView(this).apply {
            text = value
            textSize = size
            setTextColor(color)
            if (bold) typeface = Typeface.DEFAULT_BOLD
        }

    private fun updateStatus(message: String) {
        statusText.text = "KESSEL 0.2.0  |  " + message
    }

    private fun showKeyboard() {
        val manager = getSystemService(Context.INPUT_METHOD_SERVICE) as InputMethodManager
        manager.showSoftInput(editor, InputMethodManager.SHOW_IMPLICIT)
    }

    private fun toast(message: String) =
        Toast.makeText(this, message, Toast.LENGTH_SHORT).show()

    private fun dp(value: Int): Int =
        (value * resources.displayMetrics.density).toInt()
}
