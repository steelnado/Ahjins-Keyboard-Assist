#pragma once
static char *trim(char *s) {
    while (*s == ' ' || *s == '\t')
        s++;
    size_t n = strlen(s);
    while (n && strchr(" \t\r\n", s[n - 1]))
        s[--n] = 0;
    return s;
}
static int readConfig(const PathChar *path, Engine *e, char missing[27], unsigned *ratio, int *slang) {
#ifdef _WIN32
    FILE *f = _wfopen(path, L"rb");
#else
    FILE *f = fopen(path, "rb");
#endif
    if (!f)
        return 0;
    char line[512];
    int ok = 1;
    while (fgets(line, sizeof(line), f)) {
        if (!strchr(line, '\n') && !feof(f)) {
            ok = 0;
            break;
        }
        char *key = trim(line);
        if (!strncmp(key, "\xef\xbb\xbf", 3))
            key = trim(key + 3);
        if (*key == '#' || *key == ';' || !*key)
            continue;
        char *value = strchr(key, '=');
        if (!value) {
            ok = 0;
            break;
        }
        *value++ = 0;
        key = trim(key);
        value = trim(value);
        for (char *s = key; *s; s++)
            *s = lower(*s);
        if (e) {
            if (strspn(key, "abcdefghijklmnopqrstuvwxyz'0123456789") != strlen(key))
                ok = 0;
            for (char *s = value; *s; s++)
                if ((unsigned char)*s < 32 || (unsigned char)*s > 126)
                    ok = 0;
            if (ok && !custom(e, key, value))
                ok = 0;
        } else if (!strcmp(key, "missing")) {
            if (strlen(value) > 26)
                ok = 0;
            for (char *s = value; *s; s++)
                if (!letter(*s))
                    ok = 0;
            if (ok)
                strcpy(missing, value);
        } else if (!strcmp(key, "ratio")) {
            char *end;
            long r = strtol(value, &end, 10);
            if (*end || r < 1 || r > 1000000)
                ok = 0;
            else
                *ratio = (unsigned)r;
        } else if (!strcmp(key, "slang")) {
            if (strcmp(value, "0") && strcmp(value, "1"))
                ok = 0;
            else
                *slang = *value - '0';
        }
        if (!ok)
            break;
    }
    if (ferror(f))
        ok = 0;
    fclose(f);
    return ok;
}
static int loadConfig(void) {
    char missing[27] = "edc";
    unsigned ratio = 5;
    int slang = 1;
    if (!readConfig(settings, NULL, missing, &ratio, &slang))
        return 0;
    Engine *next = build(missing, ratio, slang);
    if (!next || !readConfig(fixes, next, NULL, NULL, NULL)) {
        free(next);
        return 0;
    }
    reset(&token);
    free(engine);
    engine = next;
    return 1;
}
static int initConfig(void) {
    if (!seed(settings,
              "# Letters your keyboard cannot type. Leave empty to use only chat and custom rules.\r\n"
              "missing=edc\r\n# Higher ratios keep more dictionary words unchanged.\r\nratio=5\r\n"
              "# Slang recognition and chat shortcuts (1 on, 0 off).\r\nslang=1\r\n"
              "# Type ik for idk or ix for idc. Use the app menu to reload.\r\n") ||
        !seed(fixes, "# One typed=replacement per line. The last matching rule wins.\r\n"
                     "# Remove the leading # to enable a rule. Use matching words to protect them.\r\n"
                     "# ik=ik\r\n# ix=idc\r\n# wir=weird\r\n# an=an\r\n"))
        return 0;
    return loadConfig();
}
