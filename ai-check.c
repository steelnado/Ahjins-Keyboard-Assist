#include "engine.h"
#ifdef _WIN32
typedef wchar_t PathChar;
static const PathChar *settings = L"", *fixes = L"";
#else
typedef char PathChar;
static const char *settings = "", *fixes = "";
#endif
static Engine *engine;
static Token token;
static int seed(const PathChar *p, const char *t) {
    return 0;
}
#include "styles.h"
#include "ai-text.h"
#include <time.h>
static int keep(void) {
    return 0;
}
static double now(void) {
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return t.tv_sec * 1000. + t.tv_nsec / 1e6;
}
int main(int argc, char **argv) {
    if (argc < 2)
        return 1;
    engine = build("edc", 5, 1);
    FILE *f = tmpfile();
    if (!f)
        return 2;
    fputs(defaultModes, f);
    rewind(f);
    if (!readStyles(f))
        return 3;
    double start = now();
    if (!modelOpen(argv[1], 1))
        return 4;
    printf("load %.0fms\n", now() - start);
    char line[2008];
    int done = 0, count = 0;
    while (fgets(line, sizeof line, stdin)) {
        char *sep = strchr(line, ' ');
        if (!sep)
            continue;
        *sep++ = 0;
        char *input = trim(sep);
        int style = atoi(line);
        for (int i = style ? style : 1; i <= (style ? style : FIRST_CUSTOM + styles.count - 1); i++) {
            Message m;
            char result[AKS_MAX + 1] = {0};
            start = now();
            int ok = prepareMessage(&m, i, input) && aiRewrite(&m, result, keep);
            done += ok;
            count++;
            printf("%2d %4.0fms %s | %s\n", i, now() - start, m.clean, ok ? result : "HELD");
            fflush(stdout);
        }
    }
    printf("accepted %d of %d\n", done, count);
    modelClose();
    free(engine);
    return !done;
}
