package it.priorbench.davidescript

import android.net.Uri
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import androidx.documentfile.provider.DocumentFile
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File

private data class ProjectFile(val file: File, val relativePath: String)

@OptIn(ExperimentalMaterial3Api::class)
class MainActivity : ComponentActivity() {
    private val engine by lazy { NativeEngine() }
    private val workspace by lazy { File(filesDir, "workspace").apply { mkdirs() } }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            var code by remember { mutableStateOf("mostra \"Ciao da DavideScript!\"\n") }
            var output by remember { mutableStateOf("Pronto. Apri un file o importa un progetto.") }
            var diagnostic by remember { mutableStateOf("") }
            var currentFile by remember { mutableStateOf<File?>(null) }
            var projectDir by remember { mutableStateOf<File?>(null) }
            var files by remember { mutableStateOf<List<ProjectFile>>(emptyList()) }
            var busy by remember { mutableStateOf(false) }
            var showFiles by remember { mutableStateOf(true) }

            fun refreshFiles() {
                val root = projectDir ?: workspace
                files = root.walkTopDown().filter { it.isFile }.map {
                    ProjectFile(it, it.relativeTo(root).invariantSeparatorsPath)
                }.sortedBy { it.relativePath.lowercase() }.toList()
            }

            fun openInternalFile(file: File) {
                if (currentFile?.exists() == true && currentFile != file) currentFile?.writeText(code)
                currentFile = file
                code = file.readText()
                diagnostic = engine.nativeValidate(code)
                output = "Aperto: ${file.name}"
            }

            val openFile = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
                uri?.let { selected ->
                    runCatching {
                        val target = File(workspace, "imported/${System.currentTimeMillis()}-${safeName(queryName(selected))}").apply { parentFile?.mkdirs() }
                        contentResolver.openInputStream(selected)?.use { input -> target.outputStream().use { out -> input.copyTo(out) } }
                        projectDir = target.parentFile
                        refreshFiles()
                        openInternalFile(target)
                    }.onFailure { output = "Importazione non riuscita: ${it.message}" }
                }
            }

            val openProject = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri: Uri? ->
                uri?.let { selected ->
                    runCatching {
                        contentResolver.takePersistableUriPermission(selected, android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION)
                        val source = DocumentFile.fromTreeUri(this, selected) ?: error("Cartella non accessibile")
                        val name = safeName(source.name ?: "Progetto")
                        val destination = File(workspace, "projects/$name")
                        destination.deleteRecursively()
                        destination.mkdirs()
                        copyDocumentTree(source, destination)
                        projectDir = destination
                        refreshFiles()
                        val main = File(destination, "main.ScriptD")
                        val first = if (main.isFile) main else destination.walkTopDown().firstOrNull { it.isFile && it.extension.equals("ScriptD", true) }
                        if (first != null && first.isFile) openInternalFile(first)
                        else { currentFile = null; code = ""; output = "Progetto importato. Crea o apri un file .ScriptD." }
                    }.onFailure { output = "Importazione progetto non riuscita: ${it.message}" }
                }
            }

            val importPlugin = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri: Uri? ->
                uri?.let { selected ->
                    runCatching {
                        val source = DocumentFile.fromTreeUri(this, selected) ?: error("Cartella plugin non accessibile")
                        val name = safeName(source.name ?: "Plugin")
                        val root = projectDir ?: File(workspace, "projects/Progetto").apply { mkdirs() }.also { projectDir = it }
                        val destination = File(root, "plugins/$name")
                        destination.deleteRecursively()
                        destination.mkdirs()
                        copyDocumentTree(source, destination)
                        val entry = File(destination, "main.ScriptD")
                        if (!entry.isFile) error("Il plugin deve contenere main.ScriptD")
                        refreshFiles()
                        val relative = "plugins/$name"
                        val directive = "usa_plugin \"$relative\""
                        code = if (code.lineSequence().any { it.trim() == directive }) code else directive + "\n" + code
                        currentFile?.writeText(code)
                        diagnostic = engine.nativeValidate(code)
                        output = "Plugin importato in $relative. Il comando usa_plugin è stato aggiunto all'inizio dello script."
                    }.onFailure { output = "Importazione plugin non riuscita: ${it.message}" }
                }
            }

            val exportProject = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri: Uri? ->
                uri?.let { selected ->
                    runCatching {
                        currentFile?.writeText(code)
                        val target = DocumentFile.fromTreeUri(this, selected) ?: error("Cartella di destinazione non accessibile")
                        val source = projectDir ?: workspace
                        copyFileTreeToDocuments(source, target)
                        output = "Progetto esportato."
                    }.onFailure { output = "Esportazione progetto non riuscita: ${it.message}" }
                }
            }

            MaterialTheme(colorScheme = darkColorScheme()) {
                Scaffold(
                    topBar = { TopAppBar(title = { Text("DavideScript 3.0") }) }
                ) { padding ->
                    Column(
                        Modifier.fillMaxSize().padding(padding).padding(10.dp),
                        verticalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                            Button(onClick = {
                                val root = projectDir ?: File(workspace, "projects/Progetto").apply { mkdirs() }.also { projectDir = it }
                                val file = File(root, "main.ScriptD")
                                if (!file.exists()) file.writeText("")
                                openInternalFile(file)
                                refreshFiles()
                            }) { Text("Nuovo") }
                            OutlinedButton(onClick = { openFile.launch(arrayOf("*/*")) }) { Text("File") }
                            OutlinedButton(onClick = { openProject.launch(null) }) { Text("Progetto") }
                            OutlinedButton(onClick = { exportProject.launch(null) }) { Text("Esporta") }
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                            OutlinedButton(onClick = { importPlugin.launch(null) }) { Text("Importa plugin") }
                            OutlinedButton(onClick = { showFiles = !showFiles }) { Text(if (showFiles) "Nascondi file" else "Mostra file") }
                        }
                        if (showFiles) {
                            Text(projectDir?.name ?: "Workspace", style = MaterialTheme.typography.labelLarge)
                            Surface(Modifier.fillMaxWidth().heightIn(max = 112.dp), color = MaterialTheme.colorScheme.surfaceVariant) {
                                LazyColumn(contentPadding = PaddingValues(6.dp)) {
                                    items(files, key = { it.relativePath }) { item ->
                                        TextButton(
                                            onClick = { runCatching { openInternalFile(item.file) }.onFailure { output = "Apertura non riuscita: ${it.message}" } },
                                            contentPadding = PaddingValues(horizontal = 8.dp, vertical = 0.dp)
                                        ) { Text(item.relativePath, fontFamily = FontFamily.Monospace) }
                                    }
                                }
                            }
                        }
                        Text(currentFile?.name ?: "Editor .ScriptD", style = MaterialTheme.typography.labelLarge)
                        Surface(
                            Modifier.weight(1f).fillMaxWidth(),
                            color = MaterialTheme.colorScheme.surfaceVariant,
                            shape = MaterialTheme.shapes.medium
                        ) {
                            BasicTextField(
                                value = code,
                                onValueChange = {
                                    code = it
                                    diagnostic = engine.nativeValidate(it)
                                },
                                modifier = Modifier.fillMaxSize().padding(12.dp),
                                textStyle = MaterialTheme.typography.bodyMedium.copy(fontFamily = FontFamily.Monospace),
                                decorationBox = { inner ->
                                    Box(Modifier.fillMaxSize()) {
                                        if (code.isEmpty()) Text("Scrivi DavideScript qui...", color = MaterialTheme.colorScheme.onSurfaceVariant)
                                        inner()
                                    }
                                }
                            )
                        }
                        if (diagnostic.isNotBlank()) {
                            Text("Errore parser: $diagnostic", color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall)
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(enabled = !busy, onClick = {
                                busy = true
                                lifecycleScope.launch {
                                    try {
                                        val file = currentFile ?: File(projectDir ?: workspace, "main.ScriptD").also {
                                            it.parentFile?.mkdirs()
                                            currentFile = it
                                        }
                                        file.writeText(code)
                                        val result = withContext(Dispatchers.IO) { engine.nativeRun(code, file.absolutePath) }
                                        val split = result.indexOf('\n')
                                        val exitCode = if (split >= 0) result.substring(0, split).toIntOrNull() ?: 1 else 1
                                        val body = if (split >= 0) result.substring(split + 1) else result
                                        output = if (exitCode == 0) body.ifBlank { "Esecuzione completata." } else body.ifBlank { "Esecuzione terminata con codice $exitCode." }
                                        refreshFiles()
                                    } catch (e: Exception) {
                                        output = "Errore: ${e.message}"
                                    } finally { busy = false }
                                }
                            }) { Text(if (busy) "Esecuzione..." else "▶ Esegui") }
                            OutlinedButton(onClick = { diagnostic = engine.nativeValidate(code); output = if (diagnostic.isBlank()) "Sintassi valida." else "Controllo sintassi completato." }) { Text("Verifica") }
                            OutlinedButton(onClick = {
                                val file = currentFile ?: File(projectDir ?: workspace, "main.ScriptD").also { currentFile = it }
                                file.parentFile?.mkdirs()
                                file.writeText(code)
                                refreshFiles()
                                output = "Salvato: ${file.name}"
                            }) { Text("Salva") }
                        }
                        Text("Console", style = MaterialTheme.typography.titleSmall)
                        Surface(Modifier.fillMaxWidth().heightIn(min = 70.dp, max = 130.dp), color = MaterialTheme.colorScheme.surface) {
                            Text(output, Modifier.padding(10.dp).verticalScroll(rememberScrollState()), style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace)
                        }
                    }
                }
            }
        }
    }

    private fun queryName(uri: Uri): String {
        val cursor = contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME), null, null, null)
        return cursor?.use {
            if (it.moveToFirst()) it.getString(0) else "import.ScriptD"
        } ?: "import.ScriptD"
    }

    private fun safeName(value: String): String =
        value.replace(Regex("[^A-Za-z0-9._ -]"), "_").trim().ifBlank { "Progetto" }

    private fun copyDocumentTree(source: DocumentFile, destination: File) {
        source.listFiles().forEach { child ->
            val name = safeName(child.name ?: "file")
            if (child.isDirectory) {
                val dir = File(destination, name).apply { mkdirs() }
                copyDocumentTree(child, dir)
            } else if (child.isFile) {
                val out = File(destination, name)
                contentResolver.openInputStream(child.uri)?.use { input -> out.outputStream().use { output -> input.copyTo(output) } }
            }
        }
    }

    private fun copyFileTreeToDocuments(source: File, destination: DocumentFile) {
        source.listFiles()?.forEach { item ->
            if (item.isDirectory) {
                val dir = destination.findFile(item.name) ?: destination.createDirectory(item.name)
                    ?: error("Impossibile creare la cartella ${item.name}")
                copyFileTreeToDocuments(item, dir)
            } else {
                val target = destination.findFile(item.name) ?: destination.createFile("application/octet-stream", item.name)
                    ?: error("Impossibile creare il file ${item.name}")
                contentResolver.openOutputStream(target.uri, "wt")?.use { out -> item.inputStream().use { input -> input.copyTo(out) } }
            }
        }
    }
}
