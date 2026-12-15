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
    assert(!strcmp(styleName(9), "My Style"));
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
        check(i, "hi how are u", phrases[i]);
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
    assert(!finishDraft(1099, 1, &r));
    assert(finishDraft(1100, 1, &r));
    assert(r.erase == 12);
    assert(!strcmp(r.text, phrases[FORMAL]));
    assert(!finishDraft(1101, 1, &r));
    assert(!draft.len);
    start();
    assert(draftKey('\r', 150) == HOLD_KEY);
    assert(draftKey(27, 200) == HOLD_KEY);
    assert(!finishDraft(1100, 1, &r));
    start();
    draftKey('!', 150);
    assert(!finishDraft(1100, 1, &r));
    assert(draft.len == 13);
    start();
    assert(!finishDraft(1100, 0, &r));
    assert(!draft.len);
    start();
    assert(!finishDraft(9000, 1, &r));
    start();
    writingMode(0);
    assert(!finishDraft(1100, 1, &r));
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
        if (rewrite(1 + rand() % 9, data, out))
            assert(strlen(out) <= AKS_MAX);
    }
    free(engine);
    puts("Style rules, phrase overrides, custom modes, timer boundary, cancellation, duplicate Enter, "
         "random drafts passed.");
}
