#pragma once
// No external controls or hook registration. Only fixed, synthetic drafts.
static int offlineAIcheck(const char *file) {
    engine = build("edc", 5, 1);
    if (!engine || !startAI(file))
        return 10;
    int rc = 0;
    Message customMode;
    Styles *presets = &styles;
    presets->count = 1;
    strcpy(presets->p[0].tone, "clear and friendly English");
    if (!prepareMessage(&customMode, FIRST_CUSTOM, "hi how are u") ||
        strcmp(customMode.style, presets->p[0].tone))
        return 17;
    if (substantial("We need to meet at the station before lunch",
                    "Just so you know, we need to meet at the station before lunch.") ||
        substantial("I need to take my red suitcase to the station",
                    "I need to take my red bag to the station."))
        return 18;
    if (!prepareMessage(&customMode, BARD, "why did you leave the party so early?") ||
        acceptable(&customMode, "Why didst thou arrive at the gathering so late?"))
        return 19;
    if (!prepareMessage(&customMode, POLITE, "can you help me with my homework") ||
        acceptable(&customMode, "Certainly! I can help you with homework. What would you like?"))
        return 20;
    for (int mode = 1; mode < FIRST_CUSTOM; mode++) {
        Message greeting;
        if (!prepareMessage(&greeting, mode, "hi how are u") || !greeting.exact ||
            strcmp(greeting.clean, examplesByMode[mode].hello))
            return 23;
        if (!prepareMessage(&greeting, mode, "Can you send me the file?") ||
            strcmp(greeting.clean, examplesByMode[mode].file))
            return 24;
    }
    saved.entries[0] = (Saved){"Formal English", "Meet me later.", "Let us reconvene later."};
    saved.entries[1] = (Saved){"Formal English", "Hi how are u", "How have you been keeping?"};
    saved.count = 2;
    Message pair;
    if (!prepareMessage(&pair, FORMAL, "hi how are u") ||
        strcmp(pair.clean, "How have you been keeping?"))
        return 25;
    if (!prepareMessage(&pair, FORMAL, "Meet me later. Can you send me the file?") ||
        !pair.slot[0] || !pair.slot[1])
        return 26;
    saved.count = 0;
    if (!prepareMessage(&customMode, FORMAL, "I am tired and I want to go home.") ||
        acceptable(&customMode, "O woeful soul, thy heart yearns for the warmth of home."))
        return 27;
    if (!prepareMessage(&customMode, FORMAL, "Can we meet at 5 pm?") ||
        acceptable(&customMode, "Would you be available at 5 am?"))
        return 28;
    Message guard;
    if (!prepareMessage(&guard, FORMAL, "I will meet you at 5 pm"))
        return 11;
    if (acceptable(&guard, "Just a note. I will meet you at 5 pm.") ||
        acceptable(&guard, "We shall convene at 6 pm."))
        return 12;
    const char *samples[] = {"hi how are u", "I am tired and I want to go home",
                             "I finished the project yesterday. Can you send me the photos?"};
    for (int i = 0; i < 3; i++) {
        writingMode(i < 2 ? BARD : FORMAL);
        for (const char *p = samples[i]; *p; p++)
            draftKey(*p, clockMs());
        uint64_t start = clockMs();
        if (draftKey('\r', start) != SCHEDULE_REWRITE) {
            rc = 22;
            break;
        }
        submitAI(writing, draft.text);
        while (waitingForDraft(clockMs()) && clockMs() - start < 60000)
            sleepMs(10);
        int state = readAI(writing, draft.text, NULL);
        printf("One Enter, local model test %d, %llu ms, state %d\n", i,
               (unsigned long long)(clockMs() - start), state);
        if (state == AI_ERROR || state == AI_WAIT) {
            rc = 13;
            break;
        }
        if (state == AI_REFUSED) {
            if (finishDraft(clockMs(), 1, &(Rewrite){0}) || draft.pending || !draft.len)
                rc = 14;
            else
                rc = 29;
            break;
        }
        Rewrite r = {0};
        if (!finishDraft(clockMs(), 1, &r) || draft.pending || finishDraft(clockMs(), 1, &r) ||
            r.erase != strlen(samples[i]) || !differentWords(samples[i], r.text)) {
            rc = 15;
            break;
        }
        printf("%s\n", r.text);
    }
    writingMode(FORMAL);
    draftKey('a', 1);
    draftKey('\r', 2);
    Rewrite r = {0};
    if (draftKey(27, 950) != HOLD_KEY || finishDraft(1000, 1, &r) || draft.pending || !draft.len)
        rc = 16;
    discardDraft();
    writingMode(BARD);
    for (const char *p = "hi how are u"; *p; p++)
        draftKey(*p, 10);
    submitAI(writing, draft.text);
    draftKey('\r', 30);
    draftKey('x', 40);
    if (draft.pending || readAI(BARD, "hi how are u", NULL) != AI_NONE || finishDraft(400, 1, &r))
        rc = 21;
    discardDraft();
    stopAI();
    free(engine);
    engine = NULL;
    return rc;
}
