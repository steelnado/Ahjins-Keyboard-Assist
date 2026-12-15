#pragma once
#include "styles.h"
#include "examples.h"
#ifdef AKS_FIXTURE
#include "fixture.h"
#else
#include "worker.h"
#endif
enum { SEND_AFTER = 340 };
// One active, opt-in composition. A cursor offset lets corrections in the
// middle of a line participate without selecting an entire document.
typedef struct {
    char text[AKS_MAX + 1];
    unsigned len, cursor;
    int pending, blocked;
    uint64_t due, changed;
} Draft;
static Draft draft;
static int writing;
static void discardDraft(void) {
    invalidateAI();
    memset(&draft, 0, sizeof(draft));
    reset(&token);
}
static void writingMode(int mode) {
    discardDraft();
    writing = mode >= 0 && mode < FIRST_CUSTOM + styles.count ? mode : 0;
    warmAI(writing != 0);
}
static void blockDraft(void) {
    discardDraft();
    draft.blocked = 1;
}
static inline int draftStatus(void) {
    return writing && draft.len && !draft.blocked ? readAI(writing, draft.text, NULL) : AI_NONE;
}
enum { PASS_KEY, HOLD_KEY, SCHEDULE_REWRITE, UNSAFE_DRAFT };
enum { MOVE_LEFT = 256, MOVE_RIGHT, DELETE_FORWARD };
static int draftKey(int c, uint64_t now) {
    if (!writing)
        return PASS_KEY;
    if (!draft.pending && draft.changed && now > draft.changed + 180000)
        blockDraft();
    if (c == 27) {
        if (draft.pending) {
            draft.pending = 0;
            invalidateAI();
            return HOLD_KEY;
        }
        int blocked = draft.blocked;
        discardDraft();
        return blocked ? HOLD_KEY : PASS_KEY;
    }
    if (c == '\t') {
        discardDraft();
        return PASS_KEY;
    }
    if (draft.blocked)
        return c == '\r' ? UNSAFE_DRAFT : PASS_KEY;
    if (c == '\r') {
        if (draft.pending)
            return HOLD_KEY;
        if (!draft.len || !*skipSpace(draft.text) || *skipSpace(draft.text) == '/') {
            discardDraft();
            return PASS_KEY;
        }
        draft.due = now + SEND_AFTER;
        draft.pending = 1;
        return SCHEDULE_REWRITE;
    }
    draft.pending = 0;
    draft.changed = now;
    invalidateAI();
    if (c == MOVE_LEFT) {
        if (draft.cursor)
            draft.cursor--;
        else if (draft.len)
            blockDraft();
    } else if (c == MOVE_RIGHT) {
        if (draft.cursor < draft.len)
            draft.cursor++;
    } else if (c == '\b' || c == DELETE_FORWARD) {
        if (c == '\b') {
            if (!draft.cursor) {
                if (draft.len)
                    blockDraft();
                return PASS_KEY;
            }
            draft.cursor--;
        }
        if (draft.cursor < draft.len) {
            memmove(draft.text + draft.cursor, draft.text + draft.cursor + 1, draft.len - draft.cursor);
            draft.text[draft.len--] = 0;
        }
    } else if (c >= 32 && c <= 126) {
        if (draft.len == AKS_MAX)
            blockDraft();
        else {
            memmove(draft.text + draft.cursor + 1, draft.text + draft.cursor,
                    draft.len - draft.cursor + 1);
            draft.text[draft.cursor++] = (char)c;
            draft.len++;
        }
    } else
        blockDraft();
    return PASS_KEY;
}
typedef struct {
    char text[AKS_OUT];
    unsigned erase, advance;
} Rewrite;
// due is the earliest dispatch time. Only a matching, completed job can consume Enter.
static inline int waitingForDraft(uint64_t now) {
    return draft.pending && (now < draft.due || draftStatus() == AI_WAIT);
}
static int finishDraft(uint64_t now, int sameTarget, Rewrite *result) {
    if (!draft.pending)
        return 0;
    if (!sameTarget || !writing) {
        discardDraft();
        return 0;
    }
    if (now < draft.due)
        return 0;
    int state = readAI(writing, draft.text, result->text);
    if (state == AI_WAIT)
        return 0;
    if (state != AI_READY || !differentWords(draft.text, result->text)) {
        memset(result, 0, sizeof *result);
        draft.pending = 0;
        return 0;
    }
    result->advance = draft.len - draft.cursor;
    result->erase = draft.len;
    discardDraft();
    return 1;
}
