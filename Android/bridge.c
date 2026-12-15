#include <jni.h>
#include <stdatomic.h>
#include "core/engine.h"
typedef char PathChar;
static const char *settings="", *fixes="";
static Engine *engine;
static Token token;
static int seed(const char *path, const char *text) { return 0; }
#include "core/ai-text.h"

// Model operations are serialized on a single background executor. The UI can
// invalidate the current job at any time without entering the model context.
static atomic_llong ticket;
static jlong running;
static int canceled(void) { return atomic_load(&ticket) != running; }
#define METHOD(name) Java_app_ahjin_aks_Local_##name
JNIEXPORT void JNICALL METHOD(selectJob)(JNIEnv *env, jclass c, jlong id) {
    atomic_store(&ticket, id);
}
JNIEXPORT void JNICALL METHOD(unload)(JNIEnv *env, jclass c) {
    modelClose();
    free(engine);
    engine = NULL;
}
JNIEXPORT jstring JNICALL METHOD(run)(JNIEnv *env, jclass c, jlong id, jstring file,
                                     jint mode, jstring input, jstring tone) {
    running = id;
    if (canceled() || mode < 1 || mode > FIRST_CUSTOM) return NULL;
    if (!engine) engine = build("edc", 5, 1);
    if (!engine) return NULL;
    const char *s = (*env)->GetStringUTFChars(env, input, NULL);
    if (!s) return NULL;
    const char *t = (*env)->GetStringUTFChars(env, tone, NULL);
    if (!t) { (*env)->ReleaseStringUTFChars(env, input, s); return NULL; }
    styles.count = 1;
    styles.p[0].base = PLAIN;
    snprintf(styles.p[0].tone, sizeof styles.p[0].tone, "%s", t);
    Message m;
    int valid = prepareMessage(&m, mode, s);
    (*env)->ReleaseStringUTFChars(env, input, s);
    (*env)->ReleaseStringUTFChars(env, tone, t);
    if (!valid || canceled()) return NULL;
    const char *path = (*env)->GetStringUTFChars(env, file, NULL);
    if (!path) return NULL;
    int opened = modelOpen(path,0);
    (*env)->ReleaseStringUTFChars(env, file, path);
    if (!opened) return (*env)->NewStringUTF(env,"");
    char out[AKS_MAX+1] = {0};
    if (!aiRewrite(&m, out, canceled) || canceled()) return NULL;
    for (const unsigned char *p=(unsigned char*)out;*p;++p)
        if (*p < 32 || *p > 126) return NULL;
    return (*env)->NewStringUTF(env, out);
}
