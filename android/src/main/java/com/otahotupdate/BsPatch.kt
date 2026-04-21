package com.otahotupdate

object BsPatch {
    init {
        System.loadLibrary("bspatch")
    }

    external fun nativeApplyPatch(
        oldFilePath: String,
        patchFilePath: String,
        newFilePath: String
    ): Boolean
}
