#include <jni.h>
#include <stdlib.h>
#include <string.h>
#include "tinyasr.h"

JNIEXPORT jlong JNICALL Java_com_nikeboss_ai_nova_NovaAsr_load(JNIEnv *env, jobject self, jstring asr, jstring vad) {
    const char *a = (*env)->GetStringUTFChars(env, asr, NULL);
    const char *v = (*env)->GetStringUTFChars(env, vad, NULL);
    char err[256] = "";
    tinyasr_models *m = tinyasr_load_file(a, v, err, sizeof err);
    (*env)->ReleaseStringUTFChars(env, asr, a);
    (*env)->ReleaseStringUTFChars(env, vad, v);
    return (jlong)(intptr_t)m;
}

/* События библиотеки: по одному JSON-массиву на строку, в UTF-8 */
static int append(const char *s, char **buf, size_t *len) {
    if (!s) return 0;
    size_t n = strlen(s);
    char *grown = realloc(*buf, *len + n + 1);
    if (!grown) return 0;
    memcpy(grown + *len, s, n);
    grown[*len + n] = '\n';
    *buf = grown;
    *len += n + 1;
    return 1;
}

JNIEXPORT jbyteArray JNICALL Java_com_nikeboss_ai_nova_NovaAsr_run(JNIEnv *env, jobject self, jlong handle, jfloatArray pcm) {
    char err[256] = "";
    tinyasr_session *q = tinyasr_session_new((tinyasr_models *)(intptr_t)handle, "ru", NULL, 0, 0, err, sizeof err);
    if (!q) return NULL;
    size_t count = (size_t)(*env)->GetArrayLength(env, pcm);
    jfloat *data = (*env)->GetFloatArrayElements(env, pcm, NULL);
    char *buf = NULL;
    size_t len = 0;
    int ok = 1;
    for (size_t i = 0; ok && i < count; i += 1600) {
        size_t n = count - i < 1600 ? count - i : 1600;
        ok = append(tinyasr_session_push(q, data + i, n), &buf, &len);
    }
    ok = ok && append(tinyasr_session_finish(q), &buf, &len);
    (*env)->ReleaseFloatArrayElements(env, pcm, data, JNI_ABORT);
    tinyasr_session_free(q);
    jbyteArray out = ok ? (*env)->NewByteArray(env, (jsize)len) : NULL;
    if (out && len) (*env)->SetByteArrayRegion(env, out, 0, (jsize)len, (const jbyte *)buf);
    free(buf);
    return out;
}
