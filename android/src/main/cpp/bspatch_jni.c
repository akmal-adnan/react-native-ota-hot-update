#include <jni.h>
#include "bspatch.h"

JNIEXPORT jboolean JNICALL
Java_com_otahotupdate_BsPatch_nativeApplyPatch(JNIEnv *env, jobject thiz,
                                                jstring oldFilePath,
                                                jstring patchFilePath,
                                                jstring newFilePath)
{
    const char *oldPath = (*env)->GetStringUTFChars(env, oldFilePath, NULL);
    const char *patchPath = (*env)->GetStringUTFChars(env, patchFilePath, NULL);
    const char *newPath = (*env)->GetStringUTFChars(env, newFilePath, NULL);

    if (oldPath == NULL || patchPath == NULL || newPath == NULL) {
        if (oldPath) (*env)->ReleaseStringUTFChars(env, oldFilePath, oldPath);
        if (patchPath) (*env)->ReleaseStringUTFChars(env, patchFilePath, patchPath);
        if (newPath) (*env)->ReleaseStringUTFChars(env, newFilePath, newPath);
        return JNI_FALSE;
    }

    int result = bspatch_apply_file(oldPath, patchPath, newPath);

    (*env)->ReleaseStringUTFChars(env, oldFilePath, oldPath);
    (*env)->ReleaseStringUTFChars(env, patchFilePath, patchPath);
    (*env)->ReleaseStringUTFChars(env, newFilePath, newPath);

    return result == 0 ? JNI_TRUE : JNI_FALSE;
}
