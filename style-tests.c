#define AKS_FIXTURE 1
#undef NDEBUG
#include <assert.h>
#include "engine.h"
typedef char PathChar;
static const char *settings = "", *fixes = "";
static Engine *engine;
static Token token;
static int seed(const char *p, const char *t) {
    (void)p;
    (void)t;
    return 0;
}
#include "draft.h"
static int parse(const char *s) {
    FILE *f = tmpfile();
    assert(f);
    fputs(s, f);
    rewind(f);
    return readStyles(f);
}
static void check(int mode, const char *s, const char *expected) {
    char out[AKS_OUT];
    assert(rewrite(mode, s, out));
    if (strcmp(out, expected)) {
        fprintf(stderr, "Unexpected %s for %s (wanted %s)\n", out, s, expected);
        abort();
    }
}
static void start(void) {
    writingMode(FORMAL);
    for (const char *s = "hi how are u"; *s; s++)
        assert(draftKey(*s, 10) == PASS_KEY);
    assert(draftKey('\r', 100) == SCHEDULE_REWRITE);
}
int main(void) {
    (void)initConfig;
    (void)step;
    engine = build("edc", 5, 1);
    assert(engine);
    assert(parse(defaultModes));
    assert(styles.count == 2);
    assert(!strcmp(styleName(FIRST_CUSTOM + 1), "My Style"));
    const char *phrases[] = {"",
                             "Hail! How farest thou?",
                             "Good day. How are you today?",
                             "Hello! How have you been?",
                             "Good morrow! How dost thou fare?",
                             "Hey! How's it going?",
                             "Hi. How are you?",
                             "Ahoy! How be ye?",
                             "Greetings, noble guest! How dost thou fare?",
                             "Hey there! How's it going?"};
    for (int i = 1; i < 10; i++)
        check(i < 8 ? i : FIRST_CUSTOM + i - 8, "hi how are u", phrases[i]);
    check(FORMAL, "hi how ar u", phrases[FORMAL]);
    check(BARD, "hi how are u ", phrases[BARD]);
    check(FORMAL, "thank you for your help!", "Thank you for your assistance!");
    check(POLITE, "send me the file", "Could you please send me the file?");
    check(BARD, "I miss you", "My heart longs for thee.");
    check(FORMAL, "hi @Alice https://hi.org/u", "Hello @Alice https://hi.org/u");
    check(FORMAL, "hi how are u? can u help me",
          "Good day. How are you today? Would you be able to assist me?");
    assert(parse("[Custom]\nbase=Plain\nhi how are u=Howdy!\nprefix=Morning.\nsuffix=Take care!\n"));
    check(FIRST_CUSTOM, "hi how are u", "Morning. Howdy! Take care!");
    assert(!parse("[Bad]\nbase=missing\n"));
    assert(!parse("[Bad]\nbase\n"));
    assert(!parse("[Bad]\n[Bad]\n"));
    assert(!parse("[Formal English]\n"));
    check(FIRST_CUSTOM, "hi how are u", "Morning. Howdy! Take care!");
    assert(parse(defaultModes));
    Rewrite r = {0};
    start();
    assert(!finishDraft(439, 1, &r));
    assert(finishDraft(440, 1, &r));
    assert(r.erase == 12);
    assert(!strcmp(r.text, phrases[FORMAL]));
    assert(!finishDraft(1101, 1, &r));
    assert(!draft.len);
    start();
    assert(draftKey('\r', 150) == HOLD_KEY);
    assert(draftKey(27, 200) == HOLD_KEY);
    assert(!finishDraft(440, 1, &r));
    start();
    draftKey('!', 150);
    assert(!finishDraft(440, 1, &r));
    assert(draft.len == 13);
    start();
    assert(!finishDraft(440, 0, &r));
    assert(!draft.len);
    start();
    fixtureWaiting = 1;
    assert(waitingForDraft(9000) && !finishDraft(9000, 1, &r) && draft.pending);
    assert(draftKey('\r', 200000) == HOLD_KEY && draft.pending);
    fixtureWaiting = 0;
    assert(!waitingForDraft(200100) && finishDraft(200100, 1, &r) && !draft.pending);
    assert(!finishDraft(200200, 1, &r));
    fixtureWaiting = 1;
    start();
    assert(!finishDraft(1800, 0, &r) && !draft.pending);
    start();
    assert(draftKey(27, 2400) == HOLD_KEY && !draft.pending);
    fixtureWaiting = 0;
    assert(!finishDraft(2500, 1, &r));
    start();
    fixtureWaiting = 1;
    draftKey('x', 2300);
    fixtureWaiting = 0;
    assert(!finishDraft(2400, 1, &r) && !draft.pending);
    start();
    writingMode(0);
    assert(!finishDraft(440, 1, &r));
    writingMode(FORMAL);
    for (int j = 0; j <= AKS_MAX; j++)
        draftKey('a', 10);
    assert(!draft.len && draft.blocked);
    assert(draftKey('\r', 100) != SCHEDULE_REWRITE);
    char data[AKS_MAX + 1], out[AKS_OUT];
    srand(10);
    for (int j = 0; j < 500; j++) {
        int n = rand() % AKS_MAX;
        for (int i = 0; i < n; i++)
            data[i] = (char)(32 + rand() % 95);
        data[n] = 0;
        if (rewrite(1 + rand() % (FIRST_CUSTOM + styles.count - 1), data, out))
            assert(strlen(out) <= AKS_MAX);
    }

    check(FORMAL, "I am going to the store", "I am heading to the store.");
    check(FORMAL, "I am going to play games tonight", "I intend to play games this evening.");
    check(BARD, "I went to the park and saw a dog", "Upon reaching the park, I beheld a dog.");
    check(FORMAL, "why are you playing games", "May I ask why you are playing games?");
    check(FORMAL, "I can't join because I have to work",
          "Given that I need to work, I am unable to join.");
    check(FORMAL,
          "can u send the file to @Alice at 5 pm? I will check https://example.org/notes tonight.",
          "Would you be able to send the file to @Alice at 5 pm? I intend to review "
          "https://example.org/notes this evening.");
    check(FORMAL, "the quick brown fox jumps over the lazy dog",
          "Over the lazy dog leaps the quick brown fox.");
    check(FORMAL,
          "hi how are u? I finished the project yesterday. I think we should review the notes. Can u "
          "help me today?",
          "Good day. How are you today? Yesterday, I completed the project. My view is that we should "
          "review the notes. Would you be able to assist me today?");
    assert(lexFlags("wherefore") && lexFlags("doomscrolling") && lexFlags("thou") &&
           lexFlags("chatbot"));
    assert(lexFlags("wherefore") & HISTORIC_WORD);
    assert(lexFlags("rewrite") & VERB_WORD);
    assert(AKS_WORDS > 420000 && AKS_RARE > 190000);
    unsigned long recovered = 0;
    for (const char *k = restoredData; *k;) {
        const char *value = k + strlen(k) + 1;
        char restored[RESULT_CAP] = {0};
        assert(correct(engine, k, restored) && !strcmp(restored, value));
        k = value + strlen(value) + 1;
        recovered++;
    }
    assert(recovered == AKS_RARE);
    puts("Historical and modern spellings and all extended restorations passed.");
    for (int i = 1; i < FIRST_CUSTOM; i++) {
        const char *input = "Hi how are u? I will check @Alice at 5 pm. Can u review "
                            "https://example.com/a? I think we should wait.";
        assert(rewrite(i, input, out));
        assert(differentWords(input, out) && strstr(out, "@Alice") && strstr(out, "5 pm") &&
               strstr(out, "https://example.com/a") && !strstr(out, "$"));
        assert(!strstr(out, "??") && !strstr(out, "  "));
    }
    writingMode(FORMAL);
    for (const char *p = "hi how are x"; *p; p++)
        draftKey(*p, 1);
    draftKey(MOVE_LEFT, 1);
    draftKey(DELETE_FORWARD, 1);
    draftKey('u', 1);
    draftKey(MOVE_LEFT, 1);
    draftKey(MOVE_LEFT, 1);
    draftKey(MOVE_RIGHT, 1);
    assert(!strcmp(draft.text, "hi how are u"));
    assert(draftKey('\r', 2) == SCHEDULE_REWRITE);
    assert(finishDraft(342, 1, &r) && r.advance == 1 && r.erase == 12 &&
           !strcmp(r.text, phrases[FORMAL]));
    assert(!differentWords("HELLO, How are you?!", "hello how are you"));
    assert(differentWords("I like it", "I dislike it"));
    writingMode(FIRST_CUSTOM + 1);
    for (const char *p = "a quiet afternoon"; *p; p++)
        draftKey(*p, 1);
    assert(draftKey('\r', 2) == SCHEDULE_REWRITE);
    assert(!finishDraft(342, 1, &r) && draft.len && !draft.pending);
    blockDraft();
    draftKey('x', 1);
    assert(draftKey('\r', 2) == UNSAFE_DRAFT && !draft.pending);
    assert(draftKey(27, 3) == HOLD_KEY && !draft.blocked);
    assert(parse("[Personal]\nbase=Robot\n"));
    check(FIRST_CUSTOM, "hi how are u", "Greetings, human! What is your current status?");
    check(POLITE, "can u help me pls", "Could you please help me?");
    check(BARD, "I like to play games", "I take delight in playing games.");
    check(FORMAL, "The sun is shining and the birds are singing.",
          "While the sun is shining, the birds are singing.");
    free(engine);
    puts("Style rules, phrase overrides, custom modes, timer boundary, cancellation, duplicate Enter, "
         "random drafts passed.");
}
