#pragma once
// Compare lexical tokens rather than punctuation, spacing or capitalization.
static int differentWords(const char *a, const char *b) {
    for (;;) {
        while (*a && !wordChar(*a))
            ++a;
        while (*b && !wordChar(*b))
            ++b;
        if (!*a || !*b)
            return *a != *b;
        while (wordChar(*a) && wordChar(*b)) {
            if (lower(*a++) != lower(*b++))
                return 1;
        }
        if (wordChar(*a) || wordChar(*b))
            return 1;
    }
}
static const char *afterAny(const char *s, const char *const *prefixes) {
    for (; *prefixes; ++prefixes)
        if (starts(s, *prefixes)) {
            const char *t = skipSpace(s + strlen(*prefixes));
            if (*t == ',')
                t = skipSpace(t + 1);
            return t;
        }
    return NULL;
}
#define AFTER(s, ...) afterAny((s), (const char *const[]){__VA_ARGS__, NULL})
static int oldVoice(int d) {
    return d == ANCIENT || d == BARD;
}
typedef struct {
    const char *key, *old, *formal, *simple, *relaxed;
} Choice;
// Phrases precede individual words. Avoid automatically substituting arbitrary
// WordNet synonyms: many nouns also have unrelated verb senses.
static const Choice choices[] = {
    {"I will not be able to", "I shall be unable to", "I will be unable to", "I won't be able to",
     "I can't"},
    {"I like you", "I am fond of thee", "I am fond of you", "I like you", "I like u"},
    {"I miss you", "I long for thee", "I miss you", "I miss you", "I miss u"},
    {"I am the", "It is I who am the", "I am the", "I'm the", "I'm the"},
    {"I am a", "I am a", "I am a", "I'm a", "I'm a"},
    {"this is a test message", "I send this missive as a trial", "This message is a test",
     "This is a test", "Just testing this out"},
    {"this is a test", "This serves as a trial", "This serves as a test", "This is a test",
     "Just testing this out"},
    {"my name is", "I am called", "I am", "I'm", "I'm"},

    {"I am not coming", "I shall not come", "I will not be attending", "I'm not coming",
     "I'm not gonna make it"},

    {"I love playing", "I delight in playing", "I greatly enjoy playing", "I love playing",
     "I'm really into playing"},
    {"I hate", "I detest", "I strongly dislike", "I hate", "I can't stand"},
    {"I enjoy", "I take pleasure in", "I enjoy", "I like", "I'm into"},
    {"I am looking for", "I seek", "I am searching for", "I'm looking for", "I'm trying to find"},
    {"I went to", "I journeyed to", "I went to", "I went to", "I headed to"},
    {"we went to", "we journeyed to", "we went to", "we went to", "we headed to"},
    {"I saw", "I beheld", "I saw", "I saw", "I spotted"},
    {"I found", "I discovered", "I found", "I found", "I found"},
    {"I feel", "I feel", "I feel", "I feel", "I feel"},
    {"I am not", "I am not", "I am not", "I'm not", "I'm not"},
    {"I am going to", "I am bound for", "I am heading to", "I'm going to", "I'm headed to"},
    {"I cannot", "I cannot", "I am unable to", "I can't", "I can't"},
    {"I do not like", "I like not", "I dislike", "I don't like", "I'm not into"},
    {"I do not understand", "I understand not", "I am unable to understand", "I don't understand",
     "I don't get"},
    {"I am tired", "I am weary", "I feel tired", "I'm tired", "I'm worn out"},
    {"I am excited", "I am full of glad anticipation", "I am excited", "I'm excited", "I'm hyped"},
    {"I am busy", "I am occupied", "I am currently occupied", "I'm busy", "I'm busy"},
    {"I am ready", "I stand ready", "I am prepared", "I'm ready", "I'm good to go"},
    {"I am happy", "I am most glad", "I am delighted", "I'm happy", "I'm glad"},
    {"I am sad", "I am sorrowful", "I feel sad", "I'm sad", "I'm feeling down"},
    {"I am not sure", "I know not", "I am uncertain", "I'm unsure", "I'm not sure"},
    {"I have no idea", "I know not", "I do not know", "I don't know", "idk"},
    {"I do not want to", "I have no wish to", "I would prefer not to", "I don't want to",
     "I don't wanna"},
    {"I have finished", "I have completed", "I have completed", "I've finished", "I've wrapped up"},
    {"I really like", "I am most fond of", "I particularly like", "I really like", "I'm really into"},

    {"I have to", "I must", "I need to", "I must", "I gotta"},
    {"we should", "we ought to", "we should", "we should", "we should"},
    {"did you", "didst thou", "did you", "did you", "did u"},
    {"have you", "hast thou", "have you", "have you", "have u"},
    {"you think", "thou thinkest", "you think", "you think", "you think"},
    {"you see", "thou seest", "you see", "you see", "you see"},
    {"you say", "thou sayest", "you say", "you say", "you say"},
    {"you feel", "thou feelest", "you feel", "you feel", "you feel"},
    {"you mean", "thou meanest", "you mean", "you mean", "you mean"},
    {"you play", "thou playest", "you play", "you play", "you play"},
    {"it was", "'twas", "it was", "it was", "it was"},
    {"a lot of", "a lot of", "a lot of", "lots of", "lots of"},
    {"in the morning", "at morn", "in the morning", "in the morning", "in the morning"},
    {"last night", "yesternight", "last evening", "last night", "last night"},
    {"right away", "forthwith", "immediately", "now", "right now"},
    {"at the moment", "at this hour", "currently", "now", "right now"},
    {"a little bit", "a little", "slightly", "a bit", "a bit"},
    {"in order to", "to", "to", "to", "to"},
    {"figure out", "fathom", "determine", "work out", "work out"},
    {"find out", "discover", "determine", "learn", "figure out"},
    {"look for", "seek", "search for", "find", "look for"},
    {"look at", "behold", "examine", "check", "check out"},
    {"take a look at", "cast thine eyes upon", "review", "check", "check out"},
    {"get back to me", "send me word", "respond to me", "reply", "hit me back"},
    {"talk to", "speak with", "speak with", "talk to", "chat with"},
    {"talk about", "speak of", "discuss", "discuss", "chat about"},
    {"hang out", "spend time together", "spend time together", "meet up", "chill"},
    {"meet up", "meet", "meet", "meet", "get together"},
    {"go back", "return", "return", "return", "head back"},
    {"come back", "return", "return", "return", "head back"},
    {"came back", "returned", "returned", "returned", "got back"},
    {"went back", "returned", "returned", "returned", "headed back"},
    {"got home", "reached home", "arrived home", "got home", "made it home"},
    {"on my way", "on my journey", "on my way", "on my way", "headed there"},
    {"have to", "must", "need to", "must", "gotta"},
    {"has to", "must", "needs to", "must", "has to"},
    {"we are", "we are", "we are", "we're", "we're"},
    {"we will", "we shall", "we will", "we'll", "we'll"},
    {"they are", "they are", "they are", "they're", "they're"},
    {"will not", "shall not", "will not", "won't", "won't"},
    {"did not", "did not", "did not", "didn't", "didn't"},
    {"does not", "does not", "does not", "doesn't", "doesn't"},
    {"is not", "is not", "is not", "isn't", "isn't"},
    {"are not", "are not", "are not", "aren't", "aren't"},
    {"you should", "thou shouldst", "you should", "you should", "you should"},
    {"you would", "thou wouldst", "you would", "you'd", "you'd"},
    {"you could", "thou couldst", "you could", "you could", "you could"},
    {"you need", "thou needest", "you need", "you need", "you need"},
    {"you like", "thou dost like", "you like", "you like", "you like"},
    {"you want", "thou desirest", "you want", "you want", "you want"},
    {"you were", "thou wast", "you were", "you were", "you were"},
    {"yourself", "thyself", "yourself", "yourself", "yourself"},
    {"finished", "completed", "completed", "finished", "wrapped up"},
    {"finishing", "completing", "completing", "finishing", "wrapping up"},
    {"finish", "complete", "complete", "finish", "wrap up"},
    {"started", "began", "began", "started", "started"},
    {"start", "begin", "begin", "start", "start"},
    {"understand", "comprehend", "understand", "get", "get"},
    {"remember", "recall", "recall", "remember", "remember"},
    {"forget", "forget", "forget", "forget", "forget"},
    {"explain", "make plain", "clarify", "explain", "explain"},
    {"check", "examine", "review", "check", "check"},
    {"fix", "mend", "resolve", "fix", "fix"},
    {"wait", "tarry", "wait", "wait", "hold on"},
    {"waited", "tarried", "waited", "waited", "waited"},
    {"leave", "depart", "leave", "leave", "head out"},
    {"walked", "went on foot", "walked", "walked", "walked"},
    {"ran", "ran", "ran", "ran", "ran"},
    {"returned", "came back", "returned", "came back", "got back"},
    {"arrived", "came", "arrived", "got here", "got here"},
    {"purchase", "buy", "purchase", "buy", "buy"},
    {"buy", "buy", "purchase", "buy", "buy"},
    {"bought", "bought", "purchased", "bought", "picked up"},
    {"receive", "receive", "receive", "get", "get"},
    {"received", "received", "received", "got", "got"},
    {"begin", "begin", "begin", "start", "start"},
    {"require", "need", "require", "need", "need"},
    {"assist", "aid", "assist", "help", "help"},
    {"obtain", "gain", "obtain", "get", "get"},
    {"utilize", "use", "use", "use", "use"},
    {"problem", "trouble", "issue", "problem", "problem"},
    {"problems", "troubles", "issues", "problems", "problems"},
    {"mistake", "error", "error", "mistake", "mix-up"},
    {"idea", "notion", "idea", "idea", "idea"},
    {"plan", "plan", "plan", "plan", "plan"},
    {"place", "place", "location", "place", "spot"},
    {"people", "folk", "people", "people", "folks"},
    {"children", "children", "children", "kids", "kids"},
    {"house", "dwelling", "house", "house", "place"},
    {"money", "coin", "money", "money", "cash"},
    {"food", "fare", "food", "food", "food"},
    {"city", "city", "city", "city", "city"},
    {"story", "tale", "story", "story", "story"},
    {"beautiful", "fair", "beautiful", "lovely", "gorgeous"},
    {"awesome", "wondrous", "excellent", "great", "awesome"},
    {"difficult", "arduous", "difficult", "hard", "tough"},
    {"easy", "simple", "straightforward", "easy", "easy"},
    {"important", "important", "important", "important", "important"},
    {"tired", "weary", "tired", "tired", "worn out"},
    {"busy", "occupied", "occupied", "busy", "busy"},
    {"late", "late", "late", "late", "late"},
    {"angry", "wroth", "upset", "angry", "mad"},
    {"sad", "sorrowful", "saddened", "sad", "down"},
    {"glad", "glad", "pleased", "glad", "happy"},
    {"crazy", "wild", "extraordinary", "wild", "wild"},
    {"weird", "strange", "unusual", "odd", "weird"},
    {"strange", "curious", "unusual", "odd", "weird"},
    {"pretty", "pretty", "pretty", "pretty", "pretty"},
    {"quickly", "with haste", "promptly", "quickly", "real quick"},
    {"immediately", "forthwith", "immediately", "now", "right away"},
    {"probably", "in all likelihood", "likely", "probably", "probably"},
    {"maybe", "perchance", "perhaps", "maybe", "maybe"},
    {"always", "ever", "always", "always", "always"},
    {"never", "never", "never", "never", "never"},
    {"nothing", "naught", "nothing", "nothing", "nothing"},
    {"anything", "aught", "anything", "anything", "anything"},
    {"tonight", "this night", "this evening", "tonight", "tonight"},
    {"yesterday", "yesterday", "yesterday", "yesterday", "yesterday"},
    {"however", "yet", "however", "but", "but"},
    {"therefore", "thus", "therefore", "so", "so"},
    {"also", "likewise", "also", "also", "also"},
    {"without", "without", "without", "without", "without"},
    {"until", "till", "until", "until", "till"},
    {"later", "later", "later", "later", "later"},
    {NULL, NULL, NULL, NULL, NULL}};
static void wording(Text *t, const char *s, int mode) {
    int d = registers[mode].dialect;
    while (*s && !t->fail) {
        size_t n = protectedSpan(s);
        if (n) {
            addN(t, s, n);
            s += n;
            continue;
        }
        if (!wordChar(*s)) {
            if (*s != ' ' || !t->n || t->s[t->n - 1] != ' ')
                addN(t, s, 1);
            s++;
            continue;
        }
        while (wordChar(s[n]))
            n++;
        const char *v = NULL;
        if (n > 1 && upper(*s) == *s && upper(s[1]) == s[1] && letter(*s)) {
            addN(t, s, n);
            s += n;
            continue;
        }
        for (const Choice *r = choices; r->key; r++)
            if (starts(s, r->key)) {
                v = oldVoice(d)   ? r->old
                    : d == FORMAL ? r->formal
                    : d == BRIEF  ? r->simple
                    : d == CASUAL ? r->relaxed
                                  : NULL;
                if (v)
                    n = strlen(r->key);
                break;
            }
        if (!v && d == POLITE && !t->n) {
            static const Pair courtesy[] = {
                {"I need to", "I will need to"},
                {"I have to", "I will need to"},
                {"I cannot", "I am afraid I cannot"},
                {"I will not be able to", "I am afraid I will be unable to"},
                {"I do not like", "I am not fond of"},
                {"I like you", "I am fond of you"},
                {"I hate", "I really do not like"},
                {"this is a test message", "I am sending this message as a test"},
                {"I am busy", "I am occupied at the moment"},
                {"I am tired", "I am feeling tired"},
                {"I am happy", "I am very glad"},
                {"I am not coming", "I am afraid I will not be coming"},
                {"I am going to", "I am heading to"},
                {"my name is", "Allow me to introduce myself. I am"},
                {NULL, NULL}};
            for (const Pair *r = courtesy; r->from; r++)
                if (starts(s, r->from)) {
                    v = r->to;
                    n = strlen(r->from);
                    break;
                }
        }
        if (!v && starts(s, "help") && oldVoice(d))
            v = "aid";
        if (!v && starts(s, "help") && d == FORMAL && t->n &&
            AFTER(t->s, "I need", "I require", "I would like", "I want"))
            v = "assistance";
        if (!v)
            for (const Voice *r = voices; r->phrase; r++)
                if (starts(s, r->phrase)) {
                    v = r->alt[d - 1];
                    n = strlen(r->phrase);
                    break;
                }
        if (v && *v)
            add(t, v);
        else
            addN(t, s, n);
        s += n;
    }
}
static void fillPattern(Text *out, const char *pattern, const char *body) {
    const char *slot = strchr(pattern, '$');
    if (!slot) {
        add(out, pattern);
        return;
    }
    addN(out, pattern, slot - pattern);
    size_t start = out->n;
    add(out, body);
    if (!out->fail && *body && (!start || (start >= 2 && ends(out->s[start - 2]))) &&
        !protectedSpan(body))
        out->s[start] = upper(out->s[start]);
    if (!out->fail && out->n && ends(out->s[out->n - 1]) && ends(slot[1]))
        slot++;
    add(out, slot + 1);
}
static int command(const char *s) {
    if (AFTER(s, "thank", "thanks", "hello", "hi", "hey", "love", "miss", "I", "you", "we", "they",
              "it", "she", "he", "sorry", "good", "goodbye", "please", "see you", "everyone", "how",
              "that", "the", "this", "my", "your", "today", "tomorrow", "tonight", "yesterday"))
        return 0;
    if (isRequest(s) ||
        AFTER(s, "let me know", "take", "look", "turn", "leave", "go", "run", "pick", "listen", "watch",
              "buy", "remember", "be", "use", "bring", "write", "put", "stay", "drop", "try", "start",
              "continue", "grab", "stop", "come back", "remind", "drive", "clean", "save", "print",
              "build", "download", "upload", "walk", "search", "follow", "move", "schedule", "cancel",
              "arrange", "prepare", "pass", "switch", "text", "tell", "return", "send", "make", "turn",
              "push", "pull", "hold", "break", "keep"))
        return 1;
    char k[TOKEN_CAP] = {0};
    size_t n = 0;
    while (letter(s[n]) && n + 1 < sizeof k) {
        k[n] = lower(s[n]);
        n++;
    }
    return n > 2 && s[n] == ' ' && lower(*s) == *s &&
           (lexFlags(k) & (VERB_WORD | NOUN_WORD | ADJ_WORD | ADV_WORD)) == VERB_WORD;
}
// Only move simple, unambiguous clauses. Keep negation, quotations and
// protected tokens attached to the words on which they depend.
static int actionVerb(const char *s) {
    if (!*s || upper(*s) == *s ||
        AFTER(s, "the", "a", "an", "my", "our", "your", "school", "work", "bed", "college", "town",
              "church", "class", "their", "his", "her", "its"))
        return 0;
    char k[TOKEN_CAP] = {0};
    size_t n = 0;
    while (letter(s[n]) && n + 1 < sizeof k) {
        k[n] = lower(s[n]);
        n++;
    }
    return (lexFlags(k) & VERB_WORD) || command(s) ||
           AFTER(s, "be", "do", "have", "see", "go", "get", "eat", "sleep");
}
static int reorder(Text *out, char *s, int mode) {
    int d = registers[mode].dialect;
    if (strpbrk(s, ",;:()\"") ||
        AFTER(s, "if", "because", "since", "as", "unless", "when", "while", "although"))
        return 0;
    for (char *p = s; *p;) {
        size_t n = protectedSpan(p);
        if (n) {
            p += n;
            continue;
        }
        if (p > s + 2 && p[-1] == ' ') {
            const char *tail = AFTER(p, "because", "if", "when", "unless", "although", "while");
            int time = 0;
            static const char *const times[] = {"tomorrow morning",
                                                "this morning",
                                                "tomorrow",
                                                "tonight",
                                                "yesterday",
                                                "next week",
                                                "last week",
                                                "last night",
                                                "this evening",
                                                "today",
                                                "after school",
                                                "after work",
                                                "this weekend",
                                                "next month",
                                                "tomorrow night",
                                                "right now",
                                                NULL};
            for (int i = 0; times[i]; ++i)
                if (same(p, times[i])) {
                    time = 1;
                    break;
                }
            if ((tail && *tail) || time) {
                if (starts(p, "because") && AFTER(s, "I do not", "it is not", "I am not") && !time)
                    return 0;
                if (AFTER(p, "because") && AFTER(tail, "of"))
                    return 0;
                p[-1] = 0;
                size_t pos = out->n;
                if (time)
                    wording(out, p, mode);
                else {
                    if (starts(p, "because"))
                        add(out, oldVoice(d) ? "Seeing that " : d == FORMAL ? "Given that " : "Since ");
                    else {
                        addN(out, p, strcspn(p, " "));
                        add(out, " ");
                    }
                    wording(out, tail, mode);
                }
                if (!out->fail && pos < out->n)
                    out->s[pos] = upper(out->s[pos]);
                add(out, ", ");
                if (AFTER(s, "The", "My", "We", "It", "That", "They", "This", "You", "He", "She", "Our",
                          "His", "Her", "A", "An"))
                    s[0] = lower(s[0]);
                wording(out, s, mode);
                return 1;
            }
        }
        p++;
    }
    return 0;
}
#include "syntax.h"
static void sentence(Text *out, char *s, int mode, const Preset *preset) {
    const Register *v = &registers[mode];
    size_t n = strlen(s);
    int question = isQuestion(s);
    char mark = 0;
    while (n && ends(s[n - 1])) {
        if (s[n - 1] == '?')
            question = 1;
        mark = s[--n];
        s[n] = 0;
    }
    if (!n) {
        if (mark)
            addN(out, &mark, 1);
        return;
    }
    const char *rest = AFTER(s, "hello everyone", "hey everyone", "hi everyone", "hello", "hey", "hi");
    int group = AFTER(s, "hello everyone", "hey everyone", "hi everyone") != NULL;
    if (rest && (!*rest || same(rest, "how are you") || isQuestion(rest) || command(rest) ||
                 AFTER(rest, "I", "we", "please", "let us", "want to", "my", "it", "this", "the", "are",
                       "you", "what", "why"))) {
        if (group && mode == ROBOT)
            add(out, "Greetings");
        else if (group && mode == EXCITED)
            add(out, "Hey");
        else
            add(out, v->greeting);
        if (group)
            add(out, oldVoice(v->dialect)   ? ", one and all"
                     : v->dialect == PIRATE ? ", me hearties"
                                            : ", everyone");
        if (group || !ends(v->greeting[strlen(v->greeting) - 1]))
            add(out, mode == FORMAL || mode == BRIEF ? "." : "!");
        if (!*rest)
            return;
        add(out, " ");
        s += (rest - s);
        n = strlen(s);
        question = isQuestion(s) || mark == '?';
    }
    if (same(s, "how are you") || same(s, "how are you today")) {
        add(out, v->well);
        return;
    }
    if (same(s, "how was your day")) {
        add(out, oldVoice(v->dialect)   ? "How hath this day treated thee?"
                 : v->dialect == PIRATE ? "How did the day treat ye, matey?"
                 : v->dialect == CASUAL ? "How'd today go for u?"
                 : v->dialect == FORMAL ? "How did your day go?"
                                        : "How has your day been?");
        return;
    }
    if (same(s, "what are you doing right now") && mode == FORMAL) {
        add(out, "What are you currently doing?");
        return;
    }
    if (mode > PIRATE) {
        const char *shortForm =
            (same(s, "thanks") || same(s, "thank you") || same(s, "thank you so much")) ? v->thanks
            : (same(s, "sorry") || same(s, "I am sorry"))                               ? v->sorry
            : (same(s, "yes") || same(s, "okay"))                                       ? v->affirm
            : same(s, "no")                                                             ? v->negative
                                                                                        : NULL;
        if (shortForm) {
            add(out, shortForm);
            return;
        }
    }
    const char *pattern = NULL, *body = NULL;
    const char *inv = AFTER(s, "want to", "let us", "can we", "could we", "shall we", "should we",
                            "why don't we", "why do we not");
    const char *req = AFTER(s, "can you please", "could you please", "would you please",
                            "will you please", "please can you", "please could you", "can you",
                            "could you", "would you", "will you", "please", "I need you to");
    const char *want = AFTER(s, "I want to", "I would like to", "I wish to");
    const char *future = AFTER(s, "I am going to", "I will", "I plan to");
    const char *think =
        AFTER(s, "I think that", "I believe that", "I think", "I believe", "in my opinion");
    int imperative = !isQuestion(s) && command(s);
    if (starts(s, "I am going to") && future && !actionVerb(future))
        future = NULL;
    if (inv && *inv) {
        pattern = v->invite;
        body = inv;
    } else if (req && *req &&
               !AFTER(req, "like", "mind", "rather", "prefer", "be", "not", "do not", "have")) {
        pattern = v->request;
        body = req;
    } else if (imperative && !req && !starts(s, "let me know")) {
        pattern = v->request;
        body = s;
    } else if (!question && want && *want) {
        pattern = v->want;
        body = want;
    } else if (!question && future && *future && !starts(future, "not")) {
        pattern = v->future;
        body = future;
    } else if (!question && think && *think && !AFTER(think, "in", "about", "of", "so", "not")) {
        pattern = v->think;
        body = think;
    }
    if (pattern) {
        size_t len = strlen(body);
        if (pattern == v->request && len > 7 && same(body + len - 7, " please")) {
            char *tail = s + (body - s) + len - 7;
            if (tail > s && tail[-1] == ',')
                --tail;
            *tail = 0;
            n = strlen(s);
        }
        Text clause = {0};
        wording(&clause, body, mode);
        if (clause.fail) {
            out->fail = 1;
            return;
        }
        if (starts(clause.s, "please") && strstr(pattern, "please"))
            body = skipSpace(clause.s + 6);
        else
            body = clause.s;
        Text proposal = {0};
        fillPattern(&proposal, pattern, body);
        if (proposal.fail) {
            out->fail = 1;
            return;
        }
        if (differentWords(s, proposal.s)) {
            add(out, proposal.s);
            return;
        }
    }
    // Preserve phrase overrides and the established greeting/idiom vocabulary.
    if (mode <= PIRATE &&
        (preset ||
         AFTER(s, "hi", "hello", "hey", "good morning", "good night", "thank you", "thanks",
               "I miss you", "I love you", "I am sorry", "I am fine", "I do not know", "I do not care",
               "see you", "I need help", "what is up", "how are you", "how is your day",
               "what are you doing", "where are you", "how can I help", "no problem", "bye", "goodbye",
               "I have to go", "sorry", "my apologies", "okay", "yes", "no"))) {
        Text phrase = {0};
        if (mark) {
            s[n] = mark;
            s[n + 1] = 0;
        }
        go(&phrase, s, 2, mode, preset);
        s[n] = 0;
        if (phrase.fail) {
            out->fail = 1;
            return;
        }
        if (preset || differentWords(s, phrase.s)) {
            add(out, phrase.s);
            return;
        }
    }
    Text clause = {0};
    if (question && indirect(out, s, mode))
        return;
    int moved = !question && (preference(&clause, s, mode) || concurrent(&clause, s, mode) ||
                              reorder(&clause, s, mode) || scene(&clause, s, mode));
    if (!moved)
        wording(&clause, s, mode);
    if (clause.fail) {
        out->fail = 1;
        return;
    }
    if (!clause.n || !differentWords(s, "")) {
        add(out, s);
        if (mark)
            addN(out, &mark, 1);
        return;
    }
    if (mode <= PIRATE && (moved || differentWords(s, clause.s)) && !question) {
        if (!protectedSpan(clause.s))
            clause.s[0] = upper(clause.s[0]);
        add(out, clause.s);
        if (!ends(clause.s[clause.n - 1]) && !strpbrk(clause.s, "/@#"))
            add(out, mark == '!' ? "!" : ".");
    } else {
        const char *frame = question ? v->question : v->statement;
        if (mode == BRIEF && question && !differentWords(s, clause.s))
            frame = "In short, $?";
        const char *slot = strchr(frame, '$');
        if (slot && slot > frame + 1 && !ends(slot[-2]) &&
            AFTER(clause.s, "While", "Whilst", "Since", "Given", "Seeing", "Upon", "On", "When", "This",
                  "That", "Today", "Tonight", "Tomorrow", "Yesterday", "The", "A", "An", "My", "We",
                  "You", "He", "She", "Our", "It", "They", "After", "At", "Last", "Next"))
            clause.s[0] = lower(clause.s[0]);
        // When several unrelated statements need a fallback, vary the transition.
        if (slot && out->n && slot > frame + 2 && !question) {
            size_t prefix = slot - frame;
            for (const char *q = out->s; *q; q++) {
                if ((q == out->s || q[-1] == ' ') && ieqN(q, frame, prefix)) {
                    frame = oldVoice(v->dialect)   ? "Furthermore, $."
                            : v->dialect == CASUAL ? "Also, $."
                            : mode == ROBOT        ? "Additional data. $."
                                                   : "In addition, $.";
                    break;
                }
            }
        }
        fillPattern(out, frame, clause.s);
    }
}
static int abbreviation(const char *start, const char *dot) {
    const char *s = dot;
    while (s > start && letter(s[-1]))
        --s;
    return (dot - s == 1 && letter(*s) && *s == upper(*s)) ||
           AFTER(s, "Dr.", "Mr.", "Mrs.", "Ms.", "Prof.", "Sr.", "Jr.", "St.", "e.g.", "i.e.");
}
static void rewriteSentences(Text *out, const char *text, int mode, const Preset *p) {
    char part[AKS_OUT];
    while (*text && !out->fail) {
        const char *end = text;
        while (*end) {
            if (end > text && end[-1] == ' ' && isQuestion(end) &&
                ((end - text >= 2 && end[-2] == ',') ||
                 ((const char *)AFTER(text, "hi how are you", "hey how are you", "hello how are you",
                                      "how are you", "good morning", "good night", "thank you",
                                      "thanks", "hey", "hi", "hello") == end &&
                  !AFTER(text, "hi", "hey", "hello")) ||
                 AFTER(text, "hi how are you", "hey how are you", "hello how are you", "how are you") ==
                     end)) {
                break;
            }
            size_t locked = protectedSpan(end);
            if (locked) {
                end += locked;
                if (ends(end[-1]) && (*end == ' ' || !*end))
                    break;
                continue;
            }
            if (ends(*end) && (!end[1] || end[1] == ' ') &&
                (*end != '.' || !end[1] || !abbreviation(text, end))) {
                end++;
                break;
            }
            end++;
        }
        size_t n = (size_t)(end - text);
        if (!n || n >= sizeof part) {
            out->fail = 1;
            return;
        }
        memcpy(part, text, n);
        part[n] = 0;
        while (n && (part[n - 1] == ' ' || part[n - 1] == ','))
            part[--n] = 0;
        if (out->n && out->s[out->n - 1] != ' ')
            add(out, " ");
        sentence(out, part, mode, p);
        text = skipSpace(end);
    }
}
