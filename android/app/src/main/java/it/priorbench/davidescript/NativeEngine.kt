package it.priorbench.davidescript

internal class NativeEngine {
    external fun nativeRun(source: String, scriptPath: String): String
    external fun nativeValidate(source: String): String

    companion object {
        init { System.loadLibrary("davidescript_engine") }
    }
}
