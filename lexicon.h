#pragma once
#include "english.h"
// Binary search on sorted blocks, then check up to 24 exact spellings.
// Unlike the frequency index, these read-only strings need no launch-time allocation.
enum {
    HISTORIC_WORD = 2,
    NOUN_WORD = 4,
    VERB_WORD = 8,
    ADJ_WORD = 16,
    ADV_WORD = 32,
    IRREGULAR_VERB = 64,
    RANKED_WORD = 128
};
static const char *lexSearch(const char *key, const char *data, const unsigned *block, size_t n,
                             int pairs) {
    size_t lo = 0, hi = n;
    while (lo + 1 < hi) {
        size_t m = lo + (hi - lo) / 2;
        if (strcmp(data + block[m], key) <= 0)
            lo = m;
        else
            hi = m;
    }
    const char *p = data + block[lo];
    for (int j = 0; j < 24 && *p; j++) {
        int cmp = strcmp(p, key);
        if (cmp > 0)
            break;
        p += strlen(p) + 1;
        if (!cmp)
            return p;
        p += pairs ? strlen(p) + 1 : 1;
    }
    return NULL;
}
static unsigned lexFlags(const char *key) {
    const char *p = lexSearch(key, englishData, englishBlocks, COUNT(englishBlocks), 0);
    return p ? (unsigned char)*p : 0;
}
static const char *rareFix(const char *key) {
    return lexSearch(key, restoredData, restoredBlocks, COUNT(restoredBlocks), 1);
}
