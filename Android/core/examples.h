#pragma once
// Common reference pairs for each register. A full match is deterministic.
// Other sentences use an example as guidance, never as a prefix.
typedef struct {
    const char *tone, *hello, *file;
} StyleExample;
static const StyleExample examplesByMode[FIRST_CUSTOM] = {
    [ANCIENT] = {"Use readable archaic diction and thou, thee, thy with period verb forms.",
                 "Hail, friend! How farest thou?", "Wilt thou dispatch the file unto me?"},
    [FORMAL] = {"Use precise, professional English, full forms and composed phrasing.",
                "Greetings. How have you been?", "Could you provide me with the file?"},
    [POLITE] = {"Use considerate requests and gentle everyday phrasing.",
                "Hello! May I ask how you are doing?",
                "Would you mind sending me the file, please?"},
    [BARD] = {"Use lyrical Elizabethan phrasing, period syntax and natural thou forms.",
              "Good morrow, dear companion! How fares thy spirit?",
              "Prithee, wilt thou convey the file to me?"},
    [CASUAL] = {"Use natural lowercase Gen Z texting, contractions and short slang.",
                "yoo wsp how u been?", "yo can u drop me that file?"},
    [BRIEF] = {"Compress to the shortest natural wording that keeps all the facts.",
               "Hey, all good?", "File, please?"},
    [PIRATE] = {"Speak like a friendly sailor using ye and nautical vocabulary.",
                "Ahoy, matey! How be ye?", "Could ye steer that file my way, matey?"},
    [BUSINESS] = {"Use clear workplace language, focused on actions.",
                  "Hello, how is everything going?", "Could you share the file with me?"},
    [DIPLOMAT] = {"Use tactful, measured language with soft requests.",
                  "Greetings, I trust you are well?",
                  "Might it be possible to forward the file to me?"},
    [ACADEMIC] = {"Use precise, structured academic English.",
                  "Greetings. How would you describe your current well-being?",
                  "Could you make the file available to me?"},
    [DIRECT] = {"Use straightforward, confident, unambiguous language.", "Hey, how's it going?",
                "Will you send the file over to me?"},
    [PLAIN] = {"Use simple, familiar words and clear syntax.", "Hello, how are things?",
               "Can I get the file from you?"},
    [WARM] = {"Sound genuinely warm, conversational and friendly.",
              "Hey there, how have things been with you?",
              "Could you send that file my way, please?"},
    [CHILL] = {"Use relaxed casual language and easy contractions.",
               "hey, how's life treating you?", "hey, mind passing me that file?"},
    [EXCITED] = {"Write in an upbeat, expressive voice with energetic verbs.",
                 "Hey there! How's life going?!", "Hey! Could you send that file my way?"},
    [TEXTING] = {"Use compact lowercase text-message shorthand.", "hey hru?",
                 "can u send me the file pls?"},
    [VICTORIAN] = {"Use courteous nineteenth-century diction and complete sentences.",
                   "Good day to you. How have you been keeping?",
                   "Would you be so kind as to forward the file to me?"},
    [COURT] = {"Use regal, ceremonious phrasing and courtly address.",
               "Greetings, esteemed companion. How fare thee this day?",
               "Wouldst thou honour me by sending the file?"},
    [KNIGHT] = {"Speak in chivalrous medieval English.",
                "Well met, noble friend! How dost thou fare?",
                "Wilt thou entrust the file to me, good friend?"},
    [MAGE] = {"Use a wise, mystical voice with restrained fantasy imagery.",
              "Well met, traveler. How fares your spirit?",
              "Canst thou summon the file to my side?"},
    [POET] = {"Use lyrical rhythm and vivid images without adding events.",
              "Hello, how beats your heart today?", "Might the file find its way from you to me?"},
    [NOIR] = {"Use terse, atmospheric film-noir dialogue.", "Hey, how's the world treating you?",
              "Can you slide that file my way?"},
    [ROBOT] = {"Use concise machine-like syntax and precise terms.",
               "Greetings. What is your current status?", "Can you initiate file transfer to me?"},
    [SPACE] = {"Speak like starship crew on a radio channel.",
               "Greetings, crew member. What's your status?",
               "Can you transmit the file to my station?"},
    [NEWS] = {"Use crisp journalistic wording with the key information first.",
              "Hello. How are you faring today?", "Can you forward the file to me?"},
    [COACH] = {"Use active, encouraging sports-coach language.", "Hey, champ! How are you feeling?",
               "Can you pass that file my way, champ?"},
    [GENTLE] = {"Use soft, reassuring language without adding promises.",
                "Hi there, how have you been feeling?",
                "Could you please share that file with me?"},
    [DETECTIVE] = {"Use precise investigative dialogue and perceptive questions.",
                   "Hello there. How have things been on your end?",
                   "Could you hand the file over to me?"}};

#define SAVED_LIMIT 128
typedef struct {
    char mode[64], from[256], to[512];
} Saved;
typedef struct {
    unsigned count;
    Saved entries[SAVED_LIMIT];
} Book;
static Book saved;
static const char defaultSentences[] =
    "# Write a mode name in brackets, then one original = replacement per line.\r\n"
    "# Match a complete message or a sentence. Save and reload settings.\r\n"
    "# Use plain ASCII. Do not include private information.\r\n"
    "[Shakespearean English]\r\n"
    "# see you later = Till next we meet, good friend!\r\n"
    "[Formal English]\r\n"
    "# im busy = I am currently unavailable.\r\n";
static inline int readSentences(FILE *f) {
    if (!f)
        return 0;
    Book *next = calloc(1, sizeof *next);
    if (!next) {
        fclose(f);
        return 0;
    }
    char line[810], mode[64] = {0};
    int ok = 1;
    while (ok && fgets(line, sizeof line, f)) {
        if (!strchr(line, '\n') && !feof(f)) {
            ok = 0;
            break;
        }
        char *s = trim(line);
        if (!strncmp(s, "\xef\xbb\xbf", 3))
            s = trim(s + 3);
        if (!*s || *s == '#' || *s == ';')
            continue;
        for (char *p = s; *p; p++)
            if ((unsigned char)*p < 32 || (unsigned char)*p > 126)
                ok = 0;
        if (!ok)
            break;
        size_t n = strlen(s);
        if (*s == '[' && s[n - 1] == ']' && !strchr(s, '=')) {
            s[n - 1] = 0;
            s = trim(s + 1);
            if (!*s || strlen(s) >= sizeof mode) {
                ok = 0;
                break;
            }
            strcpy(mode, s);
            continue;
        }
        char *sep = strchr(s, '=');
        if (!sep || !*mode || next->count >= SAVED_LIMIT) {
            ok = 0;
            break;
        }
        *sep++ = 0;
        s = trim(s);
        sep = trim(sep);
        Saved *entry = &next->entries[next->count++];
        if (!*s || !*sep || *sep == '/' || strlen(s) >= sizeof entry->from ||
            strlen(sep) >= sizeof entry->to || strstr(sep, "<|") || !differentWords(s, sep)) {
            ok = 0;
            break;
        }
        strcpy(entry->mode, mode);
        strcpy(entry->from, s);
        strcpy(entry->to, sep);
    }
    if (ferror(f))
        ok = 0;
    fclose(f);
    if (ok)
        saved = *next;
    free(next);
    return ok;
}
// Ignore case, repeated spaces and a final period. Preserve question intent.
static int equivalent(const char *a, const char *b) {
    a = skipSpace(a);
    b = skipSpace(b);
    while (*a && *b) {
        if (lower(*a) != lower(*b))
            return 0;
        if (*a == ' ') {
            a = skipSpace(a);
            b = skipSpace(b);
        } else {
            a++;
            b++;
        }
    }
    if (*a == '.')
        a++;
    if (*b == '.')
        b++;
    return !*skipSpace(a) && !*skipSpace(b);
}
static const char *lookupSentence(int mode, const char *raw, const char *clean) {
    for (unsigned i = saved.count; i > 0; i--) {
        Saved *e = &saved.entries[i - 1];
        if (same(e->mode, styleName(mode)) &&
            (equivalent(raw, e->from) || equivalent(clean, e->from)))
            return e->to;
    }
    if (mode <= 0 || mode >= FIRST_CUSTOM)
        return NULL;
    char key[AKS_MAX + 1];
    size_t n = 0;
    for (const char *p = clean; *p; p++) {
        if (strchr(".,!?", *p))
            continue;
        if (*p == ' ' && (!n || key[n - 1] == ' '))
            continue;
        key[n++] = lower(*p);
    }
    key[n] = 0;
    trim(key);
    const Register *r = &registers[mode];
    if ((same(key, "thanks") || same(key, "thank you") || same(key, "thank you very much")) &&
        differentWords(key, r->thanks))
        return r->thanks;
    if ((same(key, "sorry") || same(key, "i am sorry")) && differentWords(key, r->sorry))
        return r->sorry;
    if ((same(key, "hello") || same(key, "hi") || same(key, "hey")) &&
        differentWords(key, r->greeting))
        return r->greeting;
    if (same(key, "good morning") && oldVoice(r->dialect))
        return "Good morrow!";
    if (same(key, "how are you") && differentWords(key, r->well))
        return r->well;
    if (same(key, "hi how are you") || same(key, "hey how are you") ||
        same(key, "hello how are you") || same(key, "hi how are u") || same(key, "hey how are u") ||
        same(key, "hello how are u"))
        return examplesByMode[mode].hello;
    if (same(key, "can you send me the file"))
        return examplesByMode[mode].file;
    return NULL;
}
