#pragma once
#include "styles.h"
#include "infer.h"
typedef struct {
    int mode, exact;
    char original[AKS_MAX + 1], clean[AKS_MAX + 1], style[128], before[160], after[160];
} Message;
static const char *const directions[FIRST_CUSTOM] = {
    [ANCIENT] = "archaic English",
    [FORMAL] = "formal professional English",
    [POLITE] = "courteous, considerate English",
    [BARD] = "Shakespearean English",
    [CASUAL] = "casual Gen Z slang",
    [BRIEF] = "concise English with fewer words",
    [PIRATE] = "pirate English",
    [BUSINESS] = "professional workplace English",
    [DIPLOMAT] = "tactful diplomatic English",
    [ACADEMIC] = "precise academic English",
    [DIRECT] = "clear, direct English",
    [PLAIN] = "simple everyday English",
    [WARM] = "warm, friendly English",
    [CHILL] = "relaxed conversational English",
    [EXCITED] = "energetic and enthusiastic English",
    [TEXTING] = "short lowercase texting slang",
    [VICTORIAN] = "elegant Victorian English",
    [COURT] = "royal court English",
    [KNIGHT] = "the courteous English of a medieval knight",
    [MAGE] = "the mystical English of a fantasy wizard",
    [POET] = "lyrical poetic English",
    [NOIR] = "hardboiled film noir dialogue",
    [ROBOT] = "brief robotic English",
    [SPACE] = "space crew radio English",
    [NEWS] = "factual newspaper English",
    [COACH] = "an encouraging coach's English",
    [GENTLE] = "gentle, reassuring English",
    [DETECTIVE] = "a detective's precise English"};
// Only this main-thread step sees mutable keyboard dictionaries and custom rules.
// The single worker receives a value copy without pointers to application state.
static int prepareMessage(Message *m, int mode, const char *input) {
    memset(m, 0, sizeof *m);
    if (!input || !*input || strlen(input) > AKS_MAX || mode <= 0 ||
        mode >= FIRST_CUSTOM + styles.count || strstr(input, "<|") || strpbrk(input, "\r\n") ||
        *skipSpace(input) == '/')
        return 0;
    m->mode = mode;
    strcpy(m->original, input);
    const Preset *p = mode < FIRST_CUSTOM ? NULL : &styles.p[mode - FIRST_CUSTOM];
    int base = p ? p->base : mode;
    snprintf(m->style, sizeof m->style, "%s",
             base ? directions[base] : "natural conversational English");
    Text a = {0}, b = {0};
    go(&a, input, 0, base, p);
    if (a.fail)
        return 0;
    if (p) {
        if (*p->tone)
            strcpy(m->style, p->tone);
        strcpy(m->before, p->pre);
        strcpy(m->after, p->post);
        for (int i = p->n - 1; i >= 0; i--)
            if (same(input, p->rules[i].src) || same(a.s, p->rules[i].src)) {
                add(&b, p->rules[i].dst);
                m->exact = 1;
                break;
            }
        if (!m->exact)
            go(&b, a.s, 1, base, p);
        if (b.fail)
            return 0;
    }
    char *s = trim(p ? b.s : a.s);
    if (!*s || strlen(s) > AKS_MAX || strstr(s, "<|"))
        return 0;
    strcpy(m->clean, s);
    return 1;
}
static int tidy(char *s) {
    char *d = s;
    for (const unsigned char *p = (unsigned char *)s; *p;) {
        if (*p >= 32 && *p <= 126) {
            *d++ = *p++;
            continue;
        }
        if (*p == 10 || *p == 13 || *p == 9) {
            if (d > s && d[-1] != ' ')
                *d++ = ' ';
            p++;
            continue;
        }
        if (*p == 226 && p[1] == 128) {
            int c = p[2];
            p += 3;
            if (c == 152 || c == 153)
                *d++ = '\'';
            else if (c == 156 || c == 157)
                *d++ = '"';
            else if (c == 147 || c == 148)
                *d++ = '-';
            else if (c == 166) {
                *d++ = '.';
                *d++ = '.';
                *d++ = '.';
            } else
                return 0;
        } else
            return 0;
    }
    *d = 0;
    char *clean = trim(s);
    size_t n = strlen(clean);
    if (n >= 2 && *clean == '"' && clean[n - 1] == '"') {
        clean[n - 1] = 0;
        clean++;
    }
    memmove(s, clean, strlen(clean) + 1);
    return *s != 0;
}
typedef struct {
    const char *s;
    unsigned n;
} Unit;
static int units(const char *s, Unit *words) {
    int count = 0;
    while (*s) {
        if (!wordChar(*s)) {
            s++;
            continue;
        }
        if (count >= 512)
            return 0;
        const char *a = s;
        while (wordChar(*s))
            s++;
        words[count++] = (Unit){a, (unsigned)(s - a)};
    }
    return count;
}
// Reject an unchanged sentence anywhere, a copied draft inside a wrapper, or
// a near-copy with just one or two substituted words. Compare token sequences.
static int substantial(const char *a, const char *b) {
    Unit x[512], y[512];
    int n = units(a, x), m = units(b, y);
    if (!n || !m || m > 2 * n + 6 || m * 2 + 1 < n)
        return 0;
    int seq[513] = {0}, run[513] = {0}, longest = 0;
    for (int i = 1; i <= n; i++) {
        int prev = 0, streak = 0;
        for (int j = 1; j <= m; j++) {
            int old = seq[j], last = run[j];
            if (x[i - 1].n == y[j - 1].n && ieqN(x[i - 1].s, y[j - 1].s, x[i - 1].n)) {
                seq[j] = prev + 1;
                run[j] = streak + 1;
                if (run[j] > longest)
                    longest = run[j];
            } else {
                if (seq[j - 1] > seq[j])
                    seq[j] = seq[j - 1];
                run[j] = 0;
            }
            prev = old;
            streak = last;
        }
    }
    if (longest == n || (n >= 5 && longest * 5 >= n * 4))
        return 0;
    if (n >= 6 && seq[m] * 100 >= n * 81)
        return 0;
    return 1;
}
static int anchored(const char *a, const char *b) {
    for (const char *p = a; *p;) {
        if (*p == ' ') {
            p++;
            continue;
        }
        size_t n = strcspn(p, " ");
        size_t k = n;
        while (k && strchr(".,!?)", p[k - 1]))
            k--;
        if (k && (memchr(p, '@', k) || memchr(p, '#', k) || memchr(p, '/', k) || memchr(p, '_', k) ||
                  memchr(p, 96, k) || strcspn(p, "0123456789") < k)) {
            char item[AKS_MAX + 1];
            if (k > AKS_MAX)
                return 0;
            memcpy(item, p, k);
            item[k] = 0;
            const char *q = b;
            while ((q = strstr(q, item)) != NULL) {
                if ((q == b || !wordChar(q[-1])) && !wordChar(q[k]))
                    break;
                q++;
            }
            if (!q)
                return 0;
        }
        p += n;
    }
    return 1;
}
static int negated(const char *s) {
    for (const char *p = s; *p; p++)
        if ((p == s || !wordChar(p[-1])) &&
            AFTER(p, "no", "not", "never", "cannot", "can't", "don't", "didn't", "doesn't", "isn't",
                  "won't", "wouldn't", "aren't", "wasn't", "shouldn't", "couldn't", "haven't", "unable",
                  "without", "can't", "neither", "nothing", "unavailable"))
            return 1;
    return 0;
}
static int questions(const char *s) {
    int n = 0;
    for (; *s; s++)
        if (*s == '?' && s[1] != '?')
            n++;
    return n;
}
static int containsTerm(const char *s, const char *term) {
    for (const char *p = s; *p; p++)
        if ((p == s || !wordChar(p[-1])) && starts(p, term))
            return 1;
    return 0;
}
static int timeConflict(const char *a, const char *b) {
    static const char *const opposing[][2] = {
        {"early", "late"},   {"before", "after"}, {"yesterday", "tomorrow"}, {"today", "tomorrow"},
        {"leave", "arrive"}, {"more", "less"},    {"stop", "start"},         {"accept", "reject"},
        {"yes", "no"},       {"buy", "sell"},     {"left", "right"},         {"tonight", "tomorrow"}};
    for (size_t i = 0; i < COUNT(opposing); i++) {
        int x = containsTerm(a, opposing[i][0]), y = containsTerm(a, opposing[i][1]);
        if (x && !y && containsTerm(b, opposing[i][1]))
            return 1;
        if (!x && y && containsTerm(b, opposing[i][0]))
            return 1;
    }
    const char *const *groups[] = {
        (const char *[]){"tomorrow", "morrow", "tmrw", "tmr", "next day", NULL},
        (const char *[]){"tonight", "this evening", "this night", "tonite", NULL},
        (const char *[]){"yesterday", "last day", NULL},
        (const char *[]){"today", "this day", NULL},
        (const char *[]){"early", "ahead of time", "so soon", NULL},
        (const char *[]){"late", "delayed", "behind schedule", NULL},
        (const char *[]){"monday", NULL},
        (const char *[]){"tuesday", NULL},
        (const char *[]){"wednesday", NULL},
        (const char *[]){"thursday", NULL},
        (const char *[]){"friday", NULL},
        (const char *[]){"saturday", NULL},
        (const char *[]){"sunday", NULL},
        (const char *[]){"file", "document", "attachment", NULL},
        (const char *[]){"homework", "assignment", "schoolwork", NULL},
        (const char *[]){"friends", "friend", "buddies", "pals", "mates", "companions", "crew",
                         "comrades", "peers", "allies", "hearties", NULL},
        (const char *[]){"party", "gathering", "celebration", "feast", "event", "festivities", "revels",
                         NULL},
        (const char *[]){"game", "games", "gaming", "play", "playing", "match", NULL},
        (const char *[]){"work", "job", "duty", "duties", "working", "labor", "labour", NULL}};
    for (size_t i = 0; i < COUNT(groups); i++) {
        int x = 0, y = 0;
        for (int j = 0; groups[i][j]; j++) {
            x |= containsTerm(a, groups[i][j]);
            y |= containsTerm(b, groups[i][j]);
        }
        if (x && !y)
            return 1;
    }
    return 0;
}
static int acceptable(const Message *m, const char *b) {
    const char *a = m->clean;
    if (!*b || strlen(b) > AKS_MAX || *b == '/' || strstr(b, "<|") || strstr(b, "###") ||
        AFTER(b, "rewrite:", "translation:", "rewritten text:", "here's the", "as an AI", "sure, here",
              "certainly, here", "I can help", "I am an AI", "I'm sorry, but") ||
        strchr(b, '\n') || !substantial(a, b) || !substantial(m->original, b) ||
        negated(a) != negated(b) || !anchored(a, b) || !anchored(b, a))
        return 0;
    if (strstr(b, "English:") || strstr(b, "Message:") || strstr(b, "Original:") ||
        strstr(b, "Rewrite:"))
        return 0;
    if (!strchr(a, '?') && !strstr(a, ". ") && AFTER(a, "I", "we", "he", "she", "they", "it") &&
        strchr(b, '?'))
        return 0;
    if (timeConflict(a, b) ||
        (AFTER(b, "certainly", "sure", "of course", "absolutely", "as a", "yes", "no problem", "I can",
               "I would be happy", "I'd be happy", "I am well", "I'm good") &&
         !AFTER(a, "certainly", "sure", "of course", "absolutely", "as a", "yes", "no problem", "I can",
                "I would be happy", "I'd be happy", "I am well", "I'm good")))
        return 0;
    if (containsTerm(b, "hell") && !containsTerm(a, "hell"))
        return 0;
    if (containsTerm(b, "assist you") && containsTerm(a, "help me"))
        return 0;
    if (AFTER(a, "hi how are you", "hey how are you", "hello how are you", "how are you") &&
        (containsTerm(b, "I") || containsTerm(b, "I'm") || strstr(b, "dost thou?") || strlen(b) > 96))
        return 0;
    if (AFTER(a, "why did you", "what did you", "how did you") && !containsTerm(b, "you") &&
        !containsTerm(b, "thou") && !containsTerm(b, "ye") && !containsTerm(b, "u"))
        return 0;
    int q = questions(a);
    if ((q && questions(b) != q) || (!q && questions(b) > 1))
        return 0;
    if ((isQuestion(a) || AFTER(a, "hi how", "hello how", "hey how")) && !strchr(b, '?'))
        return 0;
    if (AFTER(a, "can you", "could you", "would you", "will you") &&
        AFTER(b, "I", "I'll", "I’m", "I'm", "can I", "sure", "yes"))
        return 0;
    if (AFTER(a, "I", "I'm") && AFTER(b, "you", "you're", "thou", "thy"))
        return 0;
    // Reject a switch of speaker even after a poetic introduction.
    if (AFTER(a, "I", "I'm", "I've", "I'll", "I'd") &&
        !containsTerm(b, "I") && !containsTerm(b, "I'm") && !containsTerm(b, "I've") &&
        !containsTerm(b, "I'll") && !containsTerm(b, "I'd") && !containsTerm(b, "my") &&
        !containsTerm(b, "me") && !containsTerm(b, "mine"))
        return 0;
    if (AFTER(a, "I want", "I wish", "I would like") && !containsTerm(b, "I") &&
        !containsTerm(b, "I'd") && !containsTerm(b, "my"))
        return 0;
    if (strstr(b, "I hope you") && !strstr(a, "hope"))
        return 0;
    // A rewrite must not leave a complete second sentence untouched.
    char part[AKS_MAX + 1];
    for (const char *p = a; *p;) {
        const char *end = p;
        while (*end && !(ends(*end) && (!end[1] || end[1] == ' ')))
            end++;
        if (end > p + 1 && (*end || p != a)) {
            memcpy(part, p, end - p);
            part[end - p] = 0;
            if (strchr(part, ' ') && strlen(part) < strlen(a) && strlen(part) > 7) {
                for (const char *t = b; *t; t++)
                    if (ieqN(t, part, end - p))
                        return 0;
            }
        }
        p = *end ? skipSpace(end + 1) : end;
    }
    return 1;
}
// Constrain the first few tokens when the register is particularly distinctive.
// Even with a grammatical lead the network must generate a complete new message.
static void guide(const Message *m, char prefix[160]) {
    if (m->mode >= FIRST_CUSTOM)
        return;
    const Register *r = &registers[m->mode];
    const char *s = m->clean;
    const char *tail = AFTER(s, "hi how are you", "hello how are you", "hey how are you");
    if (tail && (!*tail || same(tail, "?"))) {
        const char *base = r->well;
        const char *stop = strrchr(base, ' ');
        if (!stop)
            return;
        if (m->mode == ANCIENT)
            strcpy(prefix, "Hail! How fares thy");
        else if (m->mode == DIRECT)
            strcpy(prefix, "Hey, how's");
        else if (m->mode == CASUAL)
            strcpy(prefix, "Hey! How's life");
        else if (m->mode == COURT)
            strcpy(prefix, "Well met! How fares thy");
        else if (m->mode == BRIEF)
            strcpy(prefix, "Hey, how's");
        else if (m->mode == FORMAL)
            strcpy(prefix, "Good day. How have you");
        else if (m->mode == BARD)
            strcpy(prefix, "Good morrow! How dost thou");
        else if (m->mode == PIRATE)
            strcpy(prefix, "Ahoy, matey! How be");
        else
            snprintf(prefix, 160, "%s%s %.*s", r->greeting,
                     ends(r->greeting[strlen(r->greeting) - 1]) ? "" : "!", (int)(stop - base), base);
        return;
    }
    if (starts(s, "I love playing") && oldVoice(r->dialect)) {
        strcpy(prefix, "I delight in playing");
        return;
    }
    if (starts(s, "I cannot") && r->dialect == FORMAL) {
        strcpy(prefix, "I am unable to");
        return;
    }
    if (starts(s, "I need to") && r->dialect == FORMAL) {
        strcpy(prefix, "I must");
        return;
    }
    if (starts(s, "why did you") && oldVoice(r->dialect)) {
        strcpy(prefix, "Why didst thou");
        return;
    }
    if (starts(s, "can we") && r->dialect == FORMAL) {
        strcpy(prefix, "Would you like to");
        return;
    }
    if (starts(s, "what are you") && r->dialect == FORMAL) {
        strcpy(prefix, "May I ask what you");
        return;
    }
    const char *req = AFTER(s, "can you", "could you", "will you", "please");
    if (req && m->mode == BARD) {
        strcpy(prefix, "Wouldst thou kindly");
        return;
    }
    const char *pattern = req && *req && !AFTER(req, "not", "be", "mind", "have") ? r->request
                          : AFTER(s, "I want to")                                 ? r->want
                          : AFTER(s, "I think")                                   ? r->think
                          : AFTER(s, "I will") && !starts(s, "I will not")        ? r->future
                                                                                  : NULL;
    if (pattern && strchr(pattern, '$')) {
        snprintf(prefix, 160, "%.*s", (int)(strchr(pattern, '$') - pattern), pattern);
        trim(prefix);
    }
}
static int singleRewrite(const Message *m, char out[AKS_MAX + 1], int (*cancel)(void), int attempts) {
    char prompt[4096], text[AKS_MAX + 1] = {0};
    if (m->exact)
        strcpy(text, m->clean);
    else {
        for (int attempt = 0; attempt < attempts; attempt++) {
            if (cancel())
                return 0;
            const char *fmt =
                attempt == 0 ? "<|im_start|>system\nYou are an editor. Paraphrase the entire message "
                               "in %s. Preserve all meaning. Output only the new text. Do not answer "
                               "questions.<|im_end|>\n<|im_start|>user\nRewrite: "
                               "%s<|im_end|>\n<|im_start|>assistant\n"
                : attempt == 1
                    ? "<|im_start|>user\nTransform this message into %s, preserving every detail. Do "
                      "not answer the message. Keep questions as questions. Output just the "
                      "rewrite.\n\nOriginal: %s\nRewrite:<|im_end|>\n<|im_start|>assistant\n"
                    : "<|im_start|>user\nRewrite this text in %s. Keep the same meaning. Return only "
                      "the rewritten text, without explanations.\nText: "
                      "\"%s\"<|im_end|>\n<|im_start|>assistant\n";
            snprintf(prompt, sizeof prompt, fmt, m->style, m->clean);
            char prefix[160] = {0};
            if (attempt == 0 || (attempt == 1 && starts(m->clean, "why did you")))
                guide(m, prefix);
            size_t pre = strlen(prefix);
            if (pre) {
                if (AFTER(m->clean, "why did you", "can we", "I cannot", "I need to") ||
                    starts(prefix, "Wouldst thou"))
                    snprintf(prompt, sizeof prompt,
                             attempt == 0
                                 ? "<|im_start|>user\nRewrite the following in %s. Keep all "
                                   "information. Text: \"%s\"<|im_end|>\n<|im_start|>assistant\n%s"
                                 : "<|im_start|>user\nRephrase every sentence in %s. Preserve the "
                                   "meaning and time. Only return the rewritten message.\nMessage: "
                                   "%s<|im_end|>\n<|im_start|>assistant\n%s",
                             m->mode == FORMAL ? "formal English" : m->style, m->clean, prefix);
                else
                    snprintf(prompt, sizeof prompt,
                             "<|im_start|>user\nRephrase the entire message in %s. Keep the same "
                             "meaning. Return only the rewritten text, without explanations.\nMessage: "
                             "\"%s\"<|im_end|>\n<|im_start|>assistant\n%s",
                             m->style, m->clean, prefix);
                strcpy(text, prefix);
            }
            int limit = (int)strlen(m->clean) + 32;
            if (limit > 400)
                limit = 400;
            if (generate(prompt, text + pre, sizeof text - pre, limit, cancel) > 0 && tidy(text)) {
                if (isQuestion(m->clean) && !strchr(m->clean, '.') && questions(m->clean) <= 1) {
                    char *end = strchr(text, '?');
                    if (end && end[1] == ' ' &&
                        AFTER(end + 2, "I appreciate", "I hope", "Thank you", "Thanks"))
                        end[1] = 0;
                }
                if (acceptable(m, text))
                    break;
            }
            *text = 0;
        }
    }
    if (!*text || cancel())
        return 0;
    int size = snprintf(out, AKS_MAX + 1, "%s%s%s%s%s", m->before, *m->before ? " " : "", text,
                        *m->after ? " " : "", m->after);
    return size > 0 && size <= AKS_MAX && differentWords(out, m->original);
}

// Try the whole draft first. When the model copied or dropped a sentence,
// regenerate individual sentences, then validate and commit the combination
// as one transaction. Never emit a partial rewrite.
static int aiRewrite(const Message *m, char out[AKS_MAX + 1], int (*cancel)(void)) {
    int multi = strstr(m->clean, ". ") || strstr(m->clean, "? ") || strstr(m->clean, "! ");
    if (singleRewrite(m, out, cancel, multi ? 1 : 3))
        return 1;
    if (cancel() || !multi || m->exact)
        return 0;
    Text joined = {0};
    const char *start = m->clean;
    for (int count = 0; *start; count++) {
        if (count >= 12 || cancel())
            return 0;
        const char *end = start;
        while (*end) {
            if (ends(*end) && (!end[1] || end[1] == ' ') &&
                (*end != '.' || !abbreviation(start, end))) {
                end++;
                break;
            }
            end++;
        }
        Message part = {0};
        part.mode = m->mode;
        strcpy(part.style, m->style);
        memcpy(part.clean, start, end - start);
        strcpy(part.original, part.clean);
        char piece[AKS_MAX + 1];
        if (!singleRewrite(&part, piece, cancel, 2))
            return 0;
        if (count)
            add(&joined, " ");
        add(&joined, piece);
        if (joined.fail || joined.n > AKS_MAX)
            return 0;
        start = skipSpace(end);
    }
    if (!acceptable(m, joined.s))
        return 0;
    int n = snprintf(out, AKS_MAX + 1, "%s%s%s%s%s", m->before, *m->before ? " " : "", joined.s,
                     *m->after ? " " : "", m->after);
    return n > 0 && n <= AKS_MAX;
}
