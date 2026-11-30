package com.kryongl.testapp

object NativeBridge {
    init {
        System.loadLibrary("kryongl_android")
    }

    external fun runDiagnostics(): String
}
