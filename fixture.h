#pragma once
// Deterministic test double used only in existing keyboard delivery tests.
enum { AI_NONE, AI_WAIT, AI_READY, AI_REFUSED, AI_ERROR };
static void invalidateAI(void) {
}
static void warmAI(int on) {
    (void)on;
}
static inline void submitAI(int mode, const char *s) {
    (void)mode;
    (void)s;
}
static int fixtureWaiting;
static int readAI(int mode, const char *s, char *out) {
    if (fixtureWaiting)
        return AI_WAIT;
    return !out || rewrite(mode, s, out) ? AI_READY : AI_REFUSED;
}
static inline const char *previewAI(int mode, const char *s, char *out) {
    return rewrite(mode, s, out) ? out : "";
}
static inline int startAI(const char *path) {
    return path != NULL;
}
static inline void stopAI(void) {
}
