package it.priorbench.davidescript

import android.net.Uri
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File

@OptIn(ExperimentalMaterial3Api::class)
class MainActivity : ComponentActivity() {
    private val engine by lazy { NativeEngine() }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            var code by remember { mutableStateOf("mostra \"Ciao da DavideScript!\"\n") }
            var output by remember { mutableStateOf("Pronto.") }
            var error by remember { mutableStateOf("") }
            var currentFile by remember { mutableStateOf<File?>(null) }
            var busy by remember { mutableStateOf(false) }

            val openFile = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
                uri?.let {
                    contentResolver.openInputStream(it)?.bufferedReader()?.use { reader -> code = reader.readText() }
                    currentFile = File(filesDir, "workspace/imported.ScriptD")
                    currentFile?.parentFile?.mkdirs()
                    currentFile?.writeText(code)
                    output = "File importato."
                }
            }
            val saveFile = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("text/plain")) { uri: Uri? ->
                uri?.let {
                    contentResolver.openOutputStream(it)?.bufferedWriter()?.use { writer -> writer.write(code) }
                    output = "File esportato."
                }
            }

            MaterialTheme(colorScheme = darkColorScheme()) {
                Scaffold(topBar = { TopAppBar(title = { Text("DavideScript 3.0") }) }) { padding ->
                    Column(Modifier.fillMaxSize().padding(padding).padding(12.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(onClick = { code = ""; currentFile = null }) { Text("Nuovo") }
                            OutlinedButton(onClick = { openFile.launch(arrayOf("*/*")) }) { Text("Importa .ScriptD") }
                            OutlinedButton(onClick = { saveFile.launch("Nuovo.ScriptD") }) { Text("Esporta .ScriptD") }
                        }
                        OutlinedTextField(
                            value = code, onValueChange = { code = it; error = engine.nativeValidate(it) },
                            modifier = Modifier.weight(1f).fillMaxWidth(),
                            label = { Text(currentFile?.name ?: "Editor .ScriptD") },
                            textStyle = MaterialTheme.typography.bodyMedium,
                            minLines = 12
                        )
                        if (error.isNotBlank()) Text("Diagnostica parser: $error", color = MaterialTheme.colorScheme.error)
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(enabled = !busy, onClick = {
                                busy = true
                                lifecycleScope.launch {
                                    val file = currentFile ?: File(filesDir, "workspace/main.ScriptD").also { it.parentFile?.mkdirs() }
                                    file.writeText(code)
                                    val result = withContext(Dispatchers.IO) { engine.nativeRun(code, file.absolutePath) }
                                    val parts = result.split("\n", limit = 3)
                                    output = parts.getOrNull(1).orEmpty()
                                    error = parts.getOrNull(2).orEmpty()
                                    busy = false
                                }
                            }) { Text(if (busy) "Esecuzione..." else "▶ Esegui") }
                            OutlinedButton(onClick = { error = engine.nativeValidate(code) }) { Text("Controlla sintassi") }
                        }
                        Text("Console", style = MaterialTheme.typography.titleMedium)
                        Surface(Modifier.fillMaxWidth().heightIn(min = 90.dp, max = 180.dp), color = MaterialTheme.colorScheme.surfaceVariant) {
                            Text(output + if (error.isNotBlank()) "\n$error" else "", Modifier.padding(10.dp).verticalScroll(rememberScrollState()))
                        }
                    }
                }
            }
        }
    }
}
