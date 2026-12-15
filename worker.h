#pragma once
#include "ai-text.h"
#include <stdatomic.h>
#ifdef _WIN32
static SRWLOCK aiLock = SRWLOCK_INIT;
static HANDLE aiThread;
#define LOCK() AcquireSRWLockExclusive(&aiLock)
#define UNLOCK() ReleaseSRWLockExclusive(&aiLock)
#define sleepMs(ms) Sleep(ms)
#define clockMs() GetTickCount64()
#else
#include <pthread.h>
#include <unistd.h>
#include <time.h>
static pthread_mutex_t aiLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t aiThread;
#define LOCK() pthread_mutex_lock(&aiLock)
#define UNLOCK() pthread_mutex_unlock(&aiLock)
#define sleepMs(ms) usleep((ms) * 1000)
static uint64_t clockMs(void) { return clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1000000; }
#endif
// Single-slot mailbox. IDs prevent obsolete inference from committing after
// edits, a cancellation, a mode change or a switch of the focused field.
enum { AI_NONE, AI_WAIT, AI_READY, AI_REFUSED, AI_ERROR };
static struct {
    Message request;
    char output[AKS_MAX + 1];
    int state, load, failed;
    uint64_t updated;
} box;
static char modelFile[16384];
static atomic_uint revision;
static atomic_int stopping;
static unsigned runningId;
static int started;
static int canceled(void) { return stopping || revision != runningId; }
static void invalidateAI(void) {
    if (!started)
        return;
    LOCK();
    if (box.state) {
        revision++;
        memset(&box, 0, sizeof box);
    }
    UNLOCK();
}
static void warmAI(int enable) {
    if (!started)
        return;
    LOCK();
    revision++;
    memset(&box, 0, sizeof box);
    box.load = enable ? 1 : -1;
    UNLOCK();
}
static void submitAI(int mode, const char *input) {
    if (!started)
        return;
    LOCK();
    int current = box.state && box.request.mode == mode && !strcmp(box.request.original, input);
    UNLOCK();
    if (current)
        return;
    Message job;
    int valid = prepareMessage(&job, mode, input);
    LOCK();
    revision++;
    memset(&box, 0, sizeof box);
    box.request = job;
    box.updated = clockMs();
    box.state = valid ? AI_WAIT : AI_REFUSED;
    UNLOCK();
}
static int readAI(int mode, const char *input, char *out) {
    if (!started)
        return AI_ERROR;
    LOCK();
    int value =
        (mode == box.request.mode && !strcmp(input, box.request.original)) ? box.state : AI_NONE;
    if (value == AI_READY && out)
        strcpy(out, box.output);
    UNLOCK();
    return value;
}
#ifdef _WIN32
static DWORD WINAPI workAI(void *arg)
#else
static void *workAI(void *arg)
#endif
{
    (void)arg;
    uint64_t last = 0;
    unsigned done = 0;
    while (!stopping) {
        Message m = {0};
        int warm = 0, active = 0;
        LOCK();
        if (box.state != AI_WAIT && box.updated && clockMs() > box.updated + 60000) {
            memset(&box, 0, sizeof box);
            revision++;
        }
        if (revision != done) {
            done = runningId = revision;
            warm = box.load;
            box.load = 0;
            if (box.state == AI_WAIT) {
                m = box.request;
                active = 1;
            }
        }
        UNLOCK();
        if (warm < 0 || (last && clockMs() > last + 60000)) {
            modelClose();
            last = 0;
        }
        if (!active && warm != 1) {
            sleepMs(last ? 12 : 55);
            continue;
        }
        int ready = m.exact || modelOpen(modelFile, 1);
        if (!ready && !m.exact)
            ready = modelOpen(modelFile, 0);
        last = clockMs();
        if (warm == 1 && ready && !canceled()) {
            char scratch[32];
            generate("<|im_start|>user\nHello<|im_end|>\n<|im_start|>assistant\n", scratch,
                     sizeof scratch, 2, canceled);
        }
        if (!active || canceled())
            continue;
        char output[AKS_MAX + 1] = {0};
        int ok = ready && aiRewrite(&m, output, canceled);
        LOCK();
        if (!canceled()) {
            box.failed = ready && !ok ? heldSentence : 0;
            box.state = ok ? AI_READY : ready ? AI_REFUSED : AI_ERROR;
            if (ok)
                strcpy(box.output, output);
            box.updated = clockMs();
        }
        UNLOCK();
        last = clockMs();
    }
    modelClose();
    return 0;
}
static int startAI(const char *path) {
    if (!path || strlen(path) >= sizeof modelFile)
        return 0;
    if (started)
        return 1;
    strcpy(modelFile, path);
#ifdef _WIN32
    aiThread = CreateThread(NULL, 0, workAI, NULL, 0, NULL);
    started = aiThread != NULL;
#else
    started = pthread_create(&aiThread, NULL, workAI, NULL) == 0;
#endif
    return started;
}
static void stopAI(void) {
    if (!started)
        return;
    stopping = 1;
#ifdef _WIN32
    WaitForSingleObject(aiThread, INFINITE);
    CloseHandle(aiThread);
#else
    pthread_join(aiThread, NULL);
#endif
    started = 0;
}
static const char *previewAI(int mode, const char *text, char *out) {
    if (!*text) {
        invalidateAI();
        return "Type a message for a private AI preview.";
    }
    if (strlen(text) > AKS_MAX)
        return "This message is too long.";
    submitAI(mode, text);
    switch (readAI(mode, text, out)) {
    case AI_READY:
        return out;
    case AI_ERROR:
        return "AI unavailable. Check that AKA.gguf is installed with AKA.";
    case AI_REFUSED: {
        LOCK();
        int failed = box.failed;
        UNLOCK();
        if (!failed)
            return "Use a shorter, single-line draft without commands.";
        snprintf(out, AKS_OUT,
                 "No reliable rewrite for sentence %d. Try another mode or save a replacement.",
                 failed);
        return out;
    }
    default:
        return "Rewriting locally...";
    }
}
