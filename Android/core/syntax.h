#pragma once
// Restructure clauses only where argument order and tense are known.
static int scene(Text *t, const char *s, int mode) {
    int d = registers[mode].dialect;
    const char *place = AFTER(s, "I went to", "we went to", "I walked to", "we walked to");
    if (place && *place && !strpbrk(place, ",;:")) {
        const char *who = starts(s, "I") ? "I" : "we";
        for (const char *p = place; *p;) {
            size_t k = protectedSpan(p);
            if (k) {
                p += k;
                continue;
            }
            const char *obj = NULL;
            if (p > place + 1 && p[-1] == ' ' &&
                (obj = AFTER(p, "and saw", "and found", "and met", "and bought")) && *obj) {
                add(t, oldVoice(d) ? "Upon reaching " : d == CASUAL ? "When " : "On reaching ");
                if (d == CASUAL) {
                    add(t, who);
                    add(t, " got to ");
                }
                addN(t, place, p - place - 1);
                add(t, ", ");
                add(t, who);
                if (starts(p, "and saw"))
                    add(t, oldVoice(d) ? " beheld " : d == CASUAL ? " spotted " : " saw ");
                else if (starts(p, "and bought"))
                    add(t, d == FORMAL ? " purchased " : " bought ");
                else
                    add(t, starts(p, "and met") ? " met " : " found ");
                wording(t, obj, mode);
                return 1;
            }
            p++;
        }
    }
    // Location-first inversion for a motion verb with an explicit subject.
    if (AFTER(s, "the", "a", "an", "my", "our", "your") && !strpbrk(s, ",;:@/#")) {
        for (const char *p = s + 1; *p; p++) {
            if (p[-1] != ' ')
                continue;
            const char *obj = AFTER(p, "jumps over", "jumped over", "flew over", "runs through",
                                    "ran through", "walked across", "walked into", "stood beside",
                                    "sat beside", "sat under", "lay beneath");
            if (!obj || !*obj || !AFTER(obj, "the", "a", "an", "my", "our", "your"))
                continue;
            if (strstr(obj, " and ") || strstr(obj, " but ") || strstr(obj, " with "))
                return 0;
            const char *pre = strchr(p, ' ') + 1;
            addN(t, pre, strcspn(pre, " "));
            add(t, " ");
            wording(t, obj, mode);
            add(t, " ");
            if (starts(p, "jumps"))
                add(t, oldVoice(d) ? "leapeth" : "leaps");
            else if (starts(p, "jumped"))
                add(t, "leapt");
            else
                addN(t, p, pre - p - 1);
            add(t, " ");
            if (starts(s, "a") || starts(s, "an") || starts(s, "the") || starts(s, "our") ||
                starts(s, "my") || starts(s, "your")) {
                char c = lower(*s);
                addN(t, &c, 1);
                addN(t, s + 1, p - s - 2);
            }
            return 1;
        }
    }
    return 0;
}
static int indirect(Text *t, const char *s, int mode) {
    int d = registers[mode].dialect;
    const char *wh = AFTER(s, "where", "when", "why", "what", "how", "who", "which");
    if (!wh)
        return 0;
    const char *tail = AFTER(wh, "are you", "were you", "will you", "can you", "could you", "should we",
                             "can we", "are we", "will we", "is it", "was it", "are they", "will they",
                             "is he", "is she", "do you");
    if (!tail)
        return 0;
    const char *verb = wh;
    const char *sub = strchr(verb, ' ') + 1;
    size_t length = strcspn(sub, " ");
    const char *lead = d == FORMAL   ? "May I ask "
                       : d == POLITE ? "Could you tell me "
                       : oldVoice(d) ? "Pray tell me "
                       : d == PIRATE ? "Tell me, matey, "
                       : d == CASUAL ? "Any idea "
                                     : "Tell me ";
    if (mode > PIRATE)
        lead = mode == ROBOT       ? "Query. Please specify "
               : mode == NOIR      ? "One thing I need to know is "
               : mode == DETECTIVE ? "I need to establish "
               : mode == TEXTING   ? "lmk "
               : mode == GENTLE    ? "Would you mind telling me "
               : mode == ACADEMIC  ? "The question is "
               : mode == SPACE     ? "Please transmit "
                                   : lead;
    add(t, lead);
    addN(t, s, wh - s);
    int you = starts(sub, "you");
    if (you && oldVoice(d))
        add(t, "thou");
    else if (you && d == PIRATE)
        add(t, "ye");
    else if (you && d == CASUAL)
        add(t, "u");
    else
        addN(t, sub, length);
    if (oldVoice(d) && you) {
        add(t, starts(verb, "are")     ? " art"
               : starts(verb, "were")  ? " wast"
               : starts(verb, "will")  ? " wilt"
               : starts(verb, "can")   ? " canst"
               : starts(verb, "could") ? " couldst"
                                       : " dost");
    } else if (!starts(verb, "do")) {
        add(t, " ");
        addN(t, verb, sub - verb - 1);
    }
    if (*tail) {
        add(t, " ");
        wording(t, tail, mode);
    }
    add(t,
        (starts(lead, "May") || starts(lead, "Could") || starts(lead, "Any") || starts(lead, "Would"))
            ? "?"
            : ".");
    return 1;
}

// Gerunds for common hobbies and dictionary verbs, with spelling checks.
// Decline ambiguous coordination rather than converting just one verb.
static int preference(Text *out, const char *s, int mode) {
    const char *tail = AFTER(s, "I like to", "I love to", "I enjoy");
    if (!tail || !*tail || strstr(tail, " and ") || strstr(tail, " or ") || protectedSpan(tail))
        return 0;
    int d = registers[mode].dialect;
    size_t n = strcspn(tail, " ");
    if (n < 2 || n > TOKEN_CAP - 6)
        return 0;
    char verb[TOKEN_CAP] = {0};
    memcpy(verb, tail, n);
    if (starts(s, "I enjoy")) {
        if (n < 4 || strcmp(verb + n - 3, "ing"))
            return 0;
    } else {
        if (!(lexFlags(verb) & VERB_WORD))
            return 0;
        if (same(verb, "lie") || same(verb, "tie") || same(verb, "die")) {
            verb[n - 2] = 'y';
            verb[--n] = 0;
        } else if (n > 2 && verb[n - 1] == 'e' && !strchr("eyo", verb[n - 2]))
            verb[--n] = 0;
        else if (AFTER(verb, "run", "sit", "swim", "chat", "shop", "stop", "get", "cut", "put", "begin",
                       "win", "plan", "travel", "write", "jog", "hit", "skip", "fit", "drawl", "clap",
                       "hop", "knit", "dig", "drop", "ski", "bet", "set", "scrub")) {
            if (!AFTER(verb, "ski", "drawl", "travel")) {
                verb[n] = verb[n - 1];
                verb[++n] = 0;
            }
        }
        strcat(verb, "ing");
        if (!lexFlags(verb))
            return 0;
    }
    add(out, oldVoice(d)           ? "I take delight in "
             : d == PIRATE         ? "I be fond of "
             : d == CASUAL         ? "I'm into "
             : d == BRIEF          ? "I like "
             : d == POLITE         ? "I really enjoy "
             : starts(s, "I love") ? "I greatly enjoy "
                                   : "I enjoy ");
    add(out, verb);
    tail += strcspn(tail, " ");
    if (*tail) {
        add(out, " ");
        wording(out, skipSpace(tail), mode);
    }
    return 1;
}
// Present concurrent ongoing actions as a single sentence with a subordinate clause.
static int concurrent(Text *out, const char *s, int mode) {
    if (strpbrk(s, ",;:/@#") || protectedSpan(s))
        return 0;
    const char *mid = strstr(s, " and ");
    if (!mid || strstr(mid + 5, " and "))
        return 0;
    const char *left = strstr(s, "ing "), *right = strstr(mid + 5, "ing");
    while (right && wordChar(right[3]))
        right = strstr(right + 1, "ing");
    if (!left || left >= mid + 1 || !right)
        return 0;
    const char *a = strstr(s, " is "), *b = strstr(s, " are "), *c = strstr(s, " am ");
    if (!((a && a < left) || (b && b < left) || (c && c < left)))
        return 0;
    if (!strstr(mid + 5, " is ") && !strstr(mid + 5, " are ") && !strstr(mid + 5, " am "))
        return 0;
    char part[AKS_OUT];
    size_t n = mid - s;
    memcpy(part, s, n);
    part[n] = 0;
    if (AFTER(part, "The", "My", "We", "She", "He", "It", "They", "You", "Our", "This", "A", "An"))
        part[0] = lower(part[0]);
    add(out, oldVoice(registers[mode].dialect) ? "Whilst " : "While ");
    wording(out, part, mode);
    add(out, ", ");
    wording(out, mid + 5, mode);
    return 1;
}
