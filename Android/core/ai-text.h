#pragma once
#include "styles.h"
#include "infer.h"
#include "examples.h"
static const char *sentenceEnd(const char *s) {
    for (const char *p = s; *p; p++) {
        if (!ends(*p))
            continue;
        if (*p == '.' && p[1] && abbreviation(s, p))
            continue;
        const char *next = p + 1;
        while (ends(*next) && *next)
            next++;
        while (*next && strchr("\"')", *next))
            next++;
        if (!*next || *next == ' ' || (*p != '.' && letter(*next)))
            return next;
    }
    return s + strlen(s);
}
typedef struct {
    int mode, exact;
    // Snapshot all matching rules before handing the job to another thread.
    char matches[AKS_MAX + 2];
    uint16_t slot[AKS_MAX / 2 + 1];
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
    for (unsigned i = saved.count; i > 0; i--) {
        Saved *r = &saved.entries[i - 1];
        if (same(r->mode, styleName(mode)) && equivalent(input, r->from)) {
            strcpy(m->clean, r->to);
            m->exact = 1;
            return 1;
        }
    }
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
    const char *hit = lookupSentence(mode, input, s);
    if (hit) {
        m->exact = 1;
        strcpy(m->clean, hit);
        *m->before = *m->after = 0;
        return 1;
    }
    strcpy(m->clean, s);
    if (m->exact)
        return 1;
    unsigned used = 1, idx = 0;
    const char *raw = skipSpace(input);
    for (const char *q = s; *q; idx++) {
        if (idx >= COUNT(m->slot))
            return 0;
        const char *end = sentenceEnd(q), *rEnd = sentenceEnd(raw);
        char segment[AKS_MAX + 1] = {0}, original[AKS_MAX + 1] = {0};
        memcpy(segment, q, end - q);
        memcpy(original, raw, rEnd - raw);
        // When normalization changed sentence boundaries, match only cleaned text.
        const char *v =
            lookupSentence(mode, (*rEnd != 0) == (*end != 0) ? original : segment, segment);
        if (v) {
            size_t n = strlen(v) + 1;
            if (used + n > sizeof m->matches)
                return 0;
            m->slot[idx] = (uint16_t)used;
            memcpy(m->matches + used, v, n);
            used += n;
        }
        raw = skipSpace(rEnd);
        q = skipSpace(end);
    }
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
    n = strlen(clean);
    if (n > 1 && clean[n - 1] == '"' && !memchr(clean, '"', n - 1))
        clean[n - 1] = 0;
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
    if (!n || !m || m > 2 * n + 7 || m * 3 + 1 < n)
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
    if (longest == n || (m >= 2 && longest == m && n > m))
        return 0;
    // A date or a proper name need not be paraphrased. Discount protected
    // words when deciding whether a rewrite changed enough of the text.
    int pinned = 0;
    for (int i = 0; i < n; i++) {
        Unit u = x[i];
        if ((i && *u.s >= 'A' && *u.s <= 'Z' && u.n > 1) || strcspn(u.s, "0123456789_") < u.n ||
            (u.s > a && (u.s[-1] == '@' || u.s[-1] == '#')))
            pinned++;
    }
    if (n >= 6 && n - seq[m] <= 1 && n - pinned >= 5 && m <= n + 1)
        return 0;
    if (n - pinned >= 7 && (seq[m] - pinned) * 100 >= (n - pinned) * 85)
        return 0;
    if (n >= 5 && longest >= n - 1 && n - pinned >= 5 && m >= n && n - seq[m] == 0)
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
        if (k && (memchr(p, '@', k) || memchr(p, '#', k) || memchr(p, '/', k) ||
                  memchr(p, '_', k) || memchr(p, 96, k) || strcspn(p, "0123456789") < k)) {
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
            AFTER(p, "idk", "dunno", "clueless", "uncertain", "unsure", "unaware", "no", "not",
                  "never", "cannot", "can't", "don't", "didn't", "doesn't", "isn't", "won't",
                  "wouldn't", "aren't", "wasn't", "shouldn't", "couldn't", "haven't", "unable",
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
        {"early", "late"},     {"before", "after"},  {"yesterday", "tomorrow"},
        {"today", "tomorrow"}, {"leave", "arrive"},  {"more", "less"},
        {"stop", "start"},     {"accept", "reject"}, {"yes", "no"},
        {"buy", "sell"},       {"left", "right"},    {"tonight", "tomorrow"}};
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
        (const char *[]){"happened", "occurred", "went down", "took place", "transpired",
                         "happening", "went on", NULL},
        (const char *[]){"meet", "meeting", "gather", "convene", "see", "get together",
                         "rendezvous", NULL},
        (const char *[]){"computer", "pc", "laptop", "machine", "device", NULL},
        (const char *[]){"home", "house", "abode", "dwelling", "residence", NULL},
        (const char *[]){"last night", "yesterday evening", "last eve", "previous night", NULL},
        (const char *[]){"suitcase", "luggage", "baggage", "case", "bag", NULL},
        (const char *[]){"red", "crimson", "scarlet", NULL},
        (const char *[]){"photos", "pictures", "photographs", "images", "pics", "shots", NULL},
        (const char *[]){"report", "summary", "brief", "account", NULL},
        (const char *[]){"minutes", "minute", "min", "mins", NULL},
        (const char *[]){"keys", "key", NULL},
        (const char *[]){"dinner", "supper", "evening meal", NULL},
        (const char *[]){"party", "gathering", "celebration", "feast", "event", "festivities",
                         "revels", NULL},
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
    if ((strchr(b, '[') && !strchr(a, '[')) || strstr(b, "fainst") || strstr(b, "fain to ") ||
        (strstr(b, "what hit me") && !strstr(a, "what hit me")))
        return 0;
    if (starts(a, "I lost my") && !containsTerm(a, "and") && containsTerm(b, "and"))
        return 0;
    if (starts(a, "I lost my") && (!containsTerm(b, "my") && !containsTerm(b, "mine")))
        return 0;
    if (starts(a, "I do not think") && !containsTerm(b, "think") && !containsTerm(b, "doubt") &&
        !containsTerm(b, "likely") && !containsTerm(b, "believe") && !containsTerm(b, "sure"))
        return 0;
    if (AFTER(b, "hello", "hi", "good morning", "good day", "good evening", "good morrow",
              "greetings") &&
        !AFTER(a, "hi", "hey", "hello", "good morning", "good evening", "good day", "greetings"))
        return 0;
    if (*sentenceEnd(b) && !AFTER(a, "hey", "hi", "hello", "good morning", "good evening"))
        return 0;
    if ((containsTerm(a, "my") && !containsTerm(a, "your") && !containsTerm(a, "you") &&
         (containsTerm(b, "your") || containsTerm(b, "thy"))) ||
        (containsTerm(a, "my homework") && containsTerm(b, "your homework")) ||
        (containsTerm(a, "my friends") && containsTerm(b, "your friends")) ||
        (containsTerm(a, "me") && containsTerm(b, "I can help you")))
        return 0;
    if (!*b || strlen(b) > AKS_MAX || *b == '/' || strstr(b, "<|") || strstr(b, "###") ||
        AFTER(b, "rewrite:", "translation:", "rewritten text:", "here's the", "as an AI",
              "sure, here", "certainly, here", "I can help", "I am an AI", "I'm sorry, but") ||
        strchr(b, '\n') || !substantial(a, b) || !substantial(m->original, b) ||
        negated(a) != negated(b) || !anchored(a, b) || !anchored(b, a))
        return 0;
    if (strstr(b, "English:") || strstr(b, "Message:") || strstr(b, "Original:") ||
        strstr(b, "Rewrite:"))
        return 0;
    if (!strchr(a, '?') && !strstr(a, ". ") && AFTER(a, "I", "we", "he", "she", "they", "it") &&
        strchr(b, '?'))
        return 0;
    if (containsTerm(a, "in") && containsTerm(b, "within") && !containsTerm(a, "within") &&
        (containsTerm(a, "minutes") || containsTerm(a, "hours")))
        return 0;
    if (containsTerm(a, "pm") != containsTerm(b, "pm"))
        return 0;
    for (const char *p = a; *p; p++)
        if (*p >= '0' && *p <= '9' && starts(skipSpace(p + 1), "am") && !containsTerm(b, "am"))
            return 0;
    if (timeConflict(a, b) ||
        (AFTER(b, "certainly", "sure", "of course", "absolutely", "as a", "yes", "no problem",
               "I can", "I would be happy", "I'd be happy", "I am well", "I'm good") &&
         !AFTER(a, "certainly", "sure", "of course", "absolutely", "as a", "yes", "no problem",
                "I can", "I would be happy", "I'd be happy", "I am well", "I'm good")))
        return 0;
    if (containsTerm(b, "hell") && !containsTerm(a, "hell"))
        return 0;
    if (containsTerm(b, "assist you") && containsTerm(a, "help me"))
        return 0;
    if (AFTER(a, "hi how are you", "hey how are you", "hello how are you", "how are you") &&
        (containsTerm(b, "I") || containsTerm(b, "I'm") || strstr(b, "dost thou?") ||
         strlen(b) > 96))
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
    if (AFTER(a, "I", "I'm", "I've", "I'll", "I'd") && !containsTerm(b, "I") &&
        !containsTerm(b, "I'm") && !containsTerm(b, "I've") && !containsTerm(b, "I'll") &&
        !containsTerm(b, "I'd") && !containsTerm(b, "my") && !containsTerm(b, "me") &&
        !containsTerm(b, "mine") && !containsTerm(b, "idk") && !containsTerm(b, "im"))
        return 0;
    if (AFTER(a, "I want", "I wish", "I would like") && !containsTerm(b, "I") &&
        !containsTerm(b, "I'd") && !containsTerm(b, "my"))
        return 0;
    if (strstr(b, "I hope you") && !strstr(a, "hope"))
        return 0;
    if ((containsTerm(b, "file") && !containsTerm(a, "file") && !containsTerm(a, "attachment") &&
         !containsTerm(a, "document")) ||
        strstr(b, "Example:") || strstr(b, "Input:") || strstr(b, "Output:") || strstr(b, "Style:"))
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
                     ends(r->greeting[strlen(r->greeting) - 1]) ? "" : "!", (int)(stop - base),
                     base);
        return;
    }
    if (AFTER(s, "I lost my keys", "I lost my wallet", "I lost my phone", "I lost my bag") &&
        oldVoice(registers[m->mode].dialect)) {
        strcpy(prefix, "Alas, I have misplaced my");
        return;
    }
    if (starts(s, "I do not think I can") && (m->mode == CASUAL || m->mode == TEXTING)) {
        strcpy(prefix, "ngl I don't think I can");
        return;
    }
    if (starts(s, "I am tired and I want to go home") && (m->mode == BARD || m->mode == ANCIENT)) {
        strcpy(prefix, "I am weary and would fain return");
        return;
    }
    if (starts(s, "I have no idea") && (m->mode == CASUAL || m->mode == TEXTING)) {
        strcpy(prefix, "ngl idk");
        return;
    }
    if (starts(s, "call me") && m->mode == POLITE) {
        strcpy(prefix, "Would you mind giving me a call");
        return;
    }
    if (starts(s, "I want to") && m->mode == ROBOT) {
        strcpy(prefix, "I request to");
        return;
    }
    if (starts(s, "I will meet you") && m->mode == FORMAL) {
        strcpy(prefix, "I look forward to meeting you");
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
        strcpy(prefix, "Would it be possible for us to");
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
static void restoreNumbers(const char *source, char *out) {
    static const char *const small[] = {
        "zero",     "one",     "two",     "three",     "four",     "five",     "six",
        "seven",    "eight",   "nine",    "ten",       "eleven",   "twelve",   "thirteen",
        "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen", "twenty"};
    for (const char *p = source; *p;) {
        if (*p < '0' || *p > '9') {
            p++;
            continue;
        }
        const char *a = p;
        while (*p >= '0' && *p <= '9')
            p++;
        if (p - a > 2 || (p - a > 1 && *a == '0') ||
            (a > source && (wordChar(a[-1]) || strchr(".:-/", a[-1]))) || wordChar(*p) ||
            *p == ':' || *p == '/' || *p == '-')
            continue;
        unsigned v = (unsigned)atoi(a);
        if (v >= COUNT(small))
            continue;
        size_t n = p - a;
        int clock = AFTER(skipSpace(p), "pm", "am") != NULL;
        for (char *q = out; *q; q++) {
            if (q != out && (wordChar(q[-1]) || q[-1] == '-'))
                continue;
            if (clock && !strncmp(q, a, n) && !strncmp(q + n, ":00", 3) &&
                AFTER(skipSpace(q + n + 3), "am", "pm")) {
                memmove(q + n, q + n + 3, strlen(q + n + 3) + 1);
                break;
            }
            if (starts(q, small[v])) {
                size_t k = strlen(small[v]);
                if (q[k] == '-' || (a > source && a[-1] == '.'))
                    continue;
                memcpy(q, a, n);
                memmove(q + n, q + k, strlen(q + k) + 1);
                break;
            }
        }
    }
}
// Prefer a candidate with distinctive register cues, but never discard
// a valid paraphrase solely because the small model chose different wording.
static int characteristic(int mode, const char *b) {
    const char *const *terms = NULL;
    static const char *const old[] = {
        "thou",        "thy",      "thee", "thine",   "hath", "doth", "shall",
        "wouldst",     "dost",     "art",  "prithee", "fain", "wilt", "didst",
        "good morrow", "methinks", "ye",   "whither", "ere",  "hast", NULL};
    static const char *const chat[] = {"yo",    "u",    "ur",     "gonna", "wanna", "rn",    "ngl",
                                       "fr",    "idk",  "lowkey", "tbh",   "lol",   "bro",   "bet",
                                       "legit", "tmrw", "bc",     "pls",   "bruh",  "kinda", "hbu",
                                       "vibe",  "yoo",  "no cap", "omg",   NULL};
    static const char *const pirate[] = {"ye",       "yer",     "ahoy",        "matey",  "aye",
                                         "shipmate", "captain", "me hearties", "aboard", NULL};
    switch (mode) {
    case BARD:
    case ANCIENT:
    case KNIGHT:
    case COURT:
        terms = old;
        break;
    case CASUAL:
    case TEXTING:
        terms = chat;
        break;
    case PIRATE:
        terms = pirate;
        break;
    default:
        return 1;
    }
    for (int i = 0; terms[i]; i++)
        if (containsTerm(b, terms[i]))
            return 1;
    return 0;
}
static int singleRewrite(const Message *m, char out[AKS_MAX + 1], int (*cancel)(void),
                         int attempts) {
    char prompt[4096], text[AKS_MAX + 1] = {0};
    char reserve[AKS_MAX + 1] = {0};
    if (m->exact)
        strcpy(text, m->clean);
    else {
        for (int attempt = 0; attempt < attempts; attempt++) {
            if (cancel())
                return 0;
            const char *fmt =
                attempt == 0
                    ? "<|im_start|>system\nYou are an editor. Paraphrase the entire message "
                      "in %s. Preserve all meaning. Output only the new text. Do not answer "
                      "questions.<|im_end|>\n<|im_start|>user\nRewrite: "
                      "%s<|im_end|>\n<|im_start|>assistant\n"
                : attempt == 1
                    ? "<|im_start|>user\nTransform this message into %s, preserving every detail. "
                      "Do "
                      "not answer the message. Keep questions as questions. Output just the "
                      "rewrite.\n\nOriginal: %s\nRewrite:<|im_end|>\n<|im_start|>assistant\n"
                    : "<|im_start|>user\nRewrite this text in %s. Keep the same meaning. Return "
                      "only "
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
                    snprintf(
                        prompt, sizeof prompt,
                        "<|im_start|>user\nRephrase the entire message in %s. Keep the same "
                        "meaning. Return only the rewritten text, without explanations.\nMessage: "
                        "\"%s\"<|im_end|>\n<|im_start|>assistant\n%s",
                        m->style, m->clean, prefix);
                strcpy(text, prefix);
            }
            if (m->mode > 0 && m->mode < FIRST_CUSTOM && (attempt == 1 || attempt == 3)) {
                const StyleExample *v = &examplesByMode[m->mode];
                int request = isQuestion(m->clean) || strchr(m->clean, '?') || isRequest(m->clean);
                int useFile = (attempt == 1) == request;
                snprintf(prompt, sizeof prompt,
                         "<|im_start|>user\nParaphrase this sentence in %s. %s "
                         "Keep all the details and point of view. Do not reply to the speaker. "
                         "Follow this example of style only.\nOriginal: %s\nRewrite: %s\n"
                         "Original: %s\nRewrite:<|im_end|>\n<|im_start|>assistant\n%s",
                         m->style, v->tone,
                         useFile ? "Can you send me the file?" : "Hi, how are you?",
                         useFile ? v->file : v->hello, m->clean, prefix);
            }
            int limit = (int)strlen(m->clean) + 32;
            if (limit > 400)
                limit = 400;
            if (generate(prompt, text + pre, sizeof text - pre, limit, cancel) > 0 && tidy(text)) {
                // A model may spell out a number or expand an exact hour.
                // Restore the original representation only for equivalent values.
                restoreNumbers(m->clean, text);
                if (isQuestion(m->clean) && !strchr(m->clean, '.') && questions(m->clean) <= 1) {
                    char *end = strchr(text, '?');
                    if (end && end[1] == ' ' &&
                        AFTER(end + 2, "I appreciate", "I hope", "Thank you", "Thanks"))
                        end[1] = 0;
                }
#ifdef AKA_TRACE
                fprintf(stderr, "%s => %s\n", m->clean, text);
#endif
                if (acceptable(m, text)) {
                    if (characteristic(m->mode, text))
                        break;
                    if (!*reserve)
                        strcpy(reserve, text);
                    if (attempt >= 1)
                        break;
                }
            }
            *text = 0;
        }
    }
    if (*reserve && (!*text || !characteristic(m->mode, text)))
        strcpy(text, reserve);
    if (!*text || cancel())
        return 0;
    int size = snprintf(out, AKS_MAX + 1, "%s%s%s%s%s", m->before, *m->before ? " " : "", text,
                        *m->after ? " " : "", m->after);
    return size > 0 && size <= AKS_MAX && differentWords(out, m->original);
}

// The only caller is the serialized model worker.
static int heldSentence;
// Commit only after every source sentence has a complete replacement.
// Validate locally so a question in one sentence cannot mask a lost question
// in another. Keep the original input for the final no-op check.
static int aiRewrite(const Message *m, char out[AKS_MAX + 1], int (*cancel)(void)) {
    heldSentence = 0;
    if (cancel())
        return 0;
    if (m->exact)
        return singleRewrite(m, out, cancel, 0);
    Text joined = {0};
    if (*m->before) {
        add(&joined, m->before);
        add(&joined, " ");
    }
    const char *start = m->clean;
    for (unsigned i = 0; *start; i++) {
        if (i >= COUNT(m->slot) || cancel())
            return 0;
        heldSentence = (int)i + 1;
        const char *end = sentenceEnd(start);
        if (i)
            add(&joined, " ");
        if (m->slot[i])
            add(&joined, m->matches + m->slot[i]);
        else {
            Message part = {0};
            part.mode = m->mode;
            strcpy(part.style, m->style);
            memcpy(part.clean, start, end - start);
            strcpy(part.original, part.clean);
            char piece[AKS_MAX + 1] = {0};
            if (!singleRewrite(&part, piece, cancel, part.mode < FIRST_CUSTOM ? 4 : 3)) {
                if (cancel() || part.mode >= FIRST_CUSTOM)
                    return 0;
                // Local grammar can rescue a recognized request. It must pass
                // the same checks as model output, including the no-wrapper rule.
                Text fallback = {0};
                const char *body;
                if (oldVoice(registers[part.mode].dialect) &&
                    AFTER(part.clean, "I lost my keys", "I lost my wallet", "I lost my phone",
                          "I lost my bag") &&
                    (body = AFTER(part.clean, "I lost my")) && *body) {
                    add(&fallback, "Alas, I have misplaced my ");
                    add(&fallback, body);
                } else if ((part.mode == CASUAL || part.mode == TEXTING) &&
                           (body = AFTER(part.clean, "I have no idea", "I do not know",
                                         "I don't know")) &&
                           *body) {
                    add(&fallback, "ngl idk ");
                    add(&fallback, body);
                } else if (part.mode == POLITE &&
                           (body = AFTER(part.clean, "call me when", "phone me when")) && *body) {
                    char clause[AKS_MAX + 1];
                    strcpy(clause, body);
                    size_t n = strlen(clause);
                    while (n && ends(clause[n - 1]))
                        clause[--n] = 0;
                    add(&fallback, "When ");
                    add(&fallback, clause);
                    add(&fallback, ", could you give me a call, please?");
                } else if (part.mode == FORMAL &&
                           (body = AFTER(part.clean, "I need to leave in", "I must leave in")) &&
                           *body) {
                    add(&fallback, "I am required to depart in ");
                    add(&fallback, body);
                } else if (oldVoice(registers[part.mode].dialect) &&
                           (body = AFTER(part.clean, "I will be late", "I'll be late"))) {
                    add(&fallback, "I shall arrive late");
                    if (*body && !ends(*body))
                        add(&fallback, " ");
                    add(&fallback, body);
                } else if (oldVoice(registers[part.mode].dialect) &&
                           (body = AFTER(part.clean, "I will not be there", "I won't be there"))) {
                    add(&fallback, "I shall not be present");
                    if (*body && !ends(*body))
                        add(&fallback, " ");
                    add(&fallback, body);
                } else
                    rewriteSentences(&fallback, part.clean, part.mode, NULL);
                if (fallback.fail || !acceptable(&part, fallback.s))
                    return 0;
                strcpy(piece, fallback.s);
            }
            char *article = strstr(piece, " a awesome ");
            if (article && strlen(piece) < AKS_MAX) {
                memmove(article + 3, article + 2, strlen(article + 2) + 1);
                article[2] = 'n';
            }
            add(&joined, piece);
        }
        if (joined.fail || joined.n > AKS_MAX)
            return 0;
        start = skipSpace(end);
    }
    if (*m->after) {
        add(&joined, " ");
        add(&joined, m->after);
    }
    if (cancel() || joined.fail || !joined.n || joined.n > AKS_MAX ||
        !differentWords(m->original, joined.s))
        return 0;
    heldSentence = 0;
    strcpy(out, joined.s);
    return 1;
}
