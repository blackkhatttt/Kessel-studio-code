package com.kryongl.testapp

import android.view.Surface

object NativeBridge {
    init {
        System.loadLibrary("kryongl_android")
    }

    external fun runDiagnostics(): String
    external fun startRenderer(surface: Surface): String
    external fun drawFrame(): String
    external fun stopRenderer()
}
