#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "dictionary.h"
#include "slang.h"

#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
#include "lexicon.h"
#define TOKEN_CAP 64
#define RESULT_CAP 160
#define SLOTS (1u << 18)
#define LIMIT 4096
typedef struct {
    uint32_t key, best, bestFreq, asTyped;
    const char *custom, *shortForm;
} Entry;
typedef struct {
    Entry table[SLOTS];
    char keys[sizeof(words) + 32768 + LIMIT * TOKEN_CAP], edits[LIMIT][RESULT_CAP];
    size_t used, count;
    int slang;
    unsigned ratio, missing;
} Engine;

static char lower(char c) {
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}
static char upper(char c) {
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int letter(char c) {
    return lower(c) >= 'a' && lower(c) <= 'z';
}
static unsigned bit(char c) {
    return letter(c) ? 1u << (lower(c) - 'a') : 0;
}
static unsigned mask(const char *s) {
    unsigned m = 0;
    for (; *s; s++)
        m |= bit(*s);
    return m;
}
static Entry *lookup(Engine *e, const char *s, int create) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        h = (h ^ *p) * 16777619u;
    for (;; h++) {
        Entry *x = &e->table[h & (SLOTS - 1)];
        if (!x->key) {
            if (!create)
                return NULL;
            size_t n = strlen(s) + 1;
            if (e->used + n > sizeof(e->keys))
                return NULL;
            x->key = (uint32_t)e->used;
            memcpy(e->keys + e->used, s, n);
            e->used += n;
            return x;
        }
        if (!strcmp(s, e->keys + x->key))
            return x;
    }
}
static int custom(Engine *e, const char *key, const char *val) {
    if (!*key || !*val || strlen(key) >= TOKEN_CAP || strlen(val) >= RESULT_CAP - 2 ||
        e->count >= LIMIT)
        return 0;
    Entry *x = lookup(e, key, 1);
    if (!x)
        return 0;
    x->custom = strcpy(e->edits[e->count++], val);
    return 1;
}
static Engine *build(const char *missing, unsigned ratio, int slang) {
    Engine *e = calloc(1, sizeof(*e));
    if (!e)
        return NULL;
    e->used = 1;
    e->missing = mask(missing);
    e->ratio = ratio;
    e->slang = slang;
    // Frequency order means the first match for a skeleton is always the best.
    const char *p = words;
    for (size_t i = 0; i < COUNT(freq); i++) {
        char key[TOKEN_CAP];
        size_t n = 0;
        const char *start = p;
        while (*p) {
            if (!(e->missing & bit(*p)))
                key[n++] = *p;
            p++;
        }
        key[n] = 0;
        p++;
        if (!n || *key == '\'')
            continue;
        Entry *x = lookup(e, key, 1);
        if (!x)
            goto fail;
        if (!x->bestFreq) {
            x->best = (uint32_t)(start - words);
            x->bestFreq = freq[i];
        }
        if (n == (size_t)(p - start - 1))
            x->asTyped = freq[i];
    }
    if (slang) {
        char list[sizeof(protected_words)];
        memcpy(list, protected_words, sizeof(list));
        for (char *k = strtok(list, " "); k; k = strtok(NULL, " ")) {
            Entry *x = lookup(e, k, 1);
            if (!x)
                goto fail;
            x->shortForm = e->keys + x->key;
        }
        if (e->missing == mask("edc")) {
            for (size_t i = 0; i < COUNT(aliases); i++) {
                Entry *x = lookup(e, aliases[i].typed, 1), *y = lookup(e, aliases[i].term, 0);
                if (!x || !y || !y->shortForm)
                    goto fail;
                x->shortForm = y->shortForm;
            }
        }
    }
    return e;
fail:
    free(e);
    return NULL;
}

// Returns 0 when no edit is needed. Only the active token is considered.
static int correct(Engine *e, const char *raw, char out[RESULT_CAP]) {
    size_t n = strlen(raw), tail = 0;
    if (!n || n >= TOKEN_CAP)
        return 0;
    while (n && raw[n - 1] == '\'') {
        n--;
        tail++;
    }
    if (!n)
        return 0;
    char key[TOKEN_CAP];
    int caps = 0, small = 0, innerCaps = 0;
    for (size_t i = 0; i < n; i++) {
        key[i] = lower(raw[i]);
        if (letter(raw[i])) {
            if (raw[i] != key[i]) {
                caps++;
                if (i)
                    innerCaps++;
            } else
                small++;
        }
    }
    key[n] = 0;
    Entry *x = lookup(e, key, 0);
    const char *to = x ? x->custom : NULL;
    // Custom rules and explicit chat keys always have precedence.
    if (!x) {
        if (n < 6 || caps || e->missing != mask("edc") || !(to = rareFix(key)))
            return 0;
    }
    if (!to) {
        if (small && innerCaps)
            return 0;
        if (e->slang && !strcmp(raw, "W"))
            return 0;
        if (x->shortForm)
            to = x->shortForm;
        else {
            if (n >= 5 && !x->asTyped && lexFlags(key))
                return 0;
            if (!x->bestFreq || x->bestFreq < (uint64_t)e->ratio * x->asTyped)
                return 0;
            to = words + x->best;
        }
    }
    if (!strcmp(to, key))
        return 0;
    size_t m = strlen(to);
    if (m + tail >= RESULT_CAP)
        return 0;
    memcpy(out, to, m);
    if (caps && !small && (caps > 1 || n == 1)) {
        for (size_t i = 0; i < m; i++)
            out[i] = upper(out[i]);
    } else if (caps && !innerCaps)
        out[0] = upper(out[0]);
    memcpy(out + m, raw + n, tail + 1);
    return strcmp(out, raw) != 0;
}
typedef struct {
    char raw[TOKEN_CAP], fixed[RESULT_CAP];
    unsigned n;
    int skip, undo;
} Token;
typedef struct {
    unsigned erase;
    char insert[RESULT_CAP];
    int boundary;
} Edit;
static void reset(Token *t) {
    memset(t, 0, sizeof(*t));
}
static int plan(const char *from, const char *to, int boundary, Edit *op) {
    while (*from && *from == *to) {
        from++;
        to++;
    }
    op->erase = (unsigned)strlen(from);
    strcpy(op->insert, to);
    op->boundary = boundary;
    return 1;
}
// c is a printable ASCII character, tab, return or backspace. Zero marks
// untranslatable/non-ASCII input. The caller clears state on focus changes.
static int step(Engine *e, Token *t, int c, Edit *op) {
    if (c == '\b') {
        if (t->undo) {
            plan(t->fixed, t->raw, 0, op);
            op->erase++; // the separator
            t->undo = 0;
            t->skip = 1;
            return 1;
        }
        if (t->n)
            t->raw[--t->n] = 0;
        else
            t->skip = 1; // now editing an unknown preceding token
        return 0;
    }
    if (t->undo)
        reset(t);
    if (!c || c > 127 || c == '@' || c == '#' || c == '_' || c == '\\' || c == '/' || c == '=') {
        t->skip = 1;
        return 0;
    }
    if (letter((char)c) || (c >= '0' && c <= '9') || (c == '\'' && t->n)) {
        if (!t->skip && t->n < TOKEN_CAP - 1) {
            t->raw[t->n++] = (char)c;
            t->raw[t->n] = 0;
        } else
            t->skip = 1;
        return 0;
    }
    int space = c == ' ' || c == '\r' || c == '\t' || c == '\n';
    if (!t->skip && t->n && correct(e, t->raw, t->fixed)) {
        plan(t->raw, t->fixed, c, op);
        if (c == '\r' || c == '\t')
            reset(t);
        else
            t->undo = 1;
        return 1;
    }
    if (!t->skip || space)
        reset(t);
    return 0;
}
