#pragma once
#include "styles.h"
// Opt-in, single live composition only. Discard on focus changes and edits
// that move the caret in ways we cannot follow. Never persist drafts.
typedef struct {
    char text[AKS_MAX + 1];
    unsigned len;
    int pending, blocked;
    uint64_t due, changed;
} Draft;
static Draft draft;
static int writing;
static void discardDraft(void) {
    memset(&draft, 0, sizeof(draft));
    reset(&token);
}
static void writingMode(int mode) {
    discardDraft();
    writing = mode >= 0 && mode < FIRST_CUSTOM + styles.count ? mode : 0;
}
static void blockDraft(void) {
    discardDraft();
    draft.blocked = 1;
}
enum { PASS_KEY, HOLD_KEY, SCHEDULE_REWRITE };
static int draftKey(int c, uint64_t now) {
    if (!writing)
        return PASS_KEY;
    if (draft.changed && now > draft.changed + 180000)
        discardDraft();
    if (c == 27) {
        int was = draft.pending;
        discardDraft();
        return was ? HOLD_KEY : PASS_KEY;
    }
    if (c == '\r') {
        if (draft.pending)
            return HOLD_KEY;
        if (!draft.len || draft.blocked || !*skipSpace(draft.text) || *skipSpace(draft.text) == '/') {
            discardDraft();
            return PASS_KEY;
        }
        draft.due = now + 1000;
        draft.pending = 1;
        return SCHEDULE_REWRITE;
    }
    draft.pending = 0;
    draft.changed = now;
    if (c == '\b') {
        if (draft.len)
            draft.text[--draft.len] = 0;
        else
            blockDraft();
    } else if (c >= 32 && c <= 126) {
        if (draft.len == AKS_MAX)
            blockDraft();
        if (!draft.blocked) {
            draft.text[draft.len++] = (char)c;
            draft.text[draft.len] = 0;
        }
    } else if (c == '\t')
        discardDraft();
    else
        blockDraft();
    return PASS_KEY;
}
typedef struct {
    char text[AKS_OUT];
    unsigned erase;
} Rewrite;
static int finishDraft(uint64_t now, int sameTarget, Rewrite *result) {
    if (!draft.pending)
        return 0;
    if (!sameTarget || !writing || now > draft.due + 2000) {
        discardDraft();
        return 0;
    }
    if (now < draft.due)
        return 0;
    result->erase = draft.len;
    int ok = rewrite(writing, draft.text, result->text);
    if (ok && !strcmp(draft.text, result->text)) {
        result->erase = 0;
        result->text[0] = 0;
    }
    discardDraft();
    return ok;
}
