#pragma once
#include "engine.h"
#include "config.h"

// A mode changes only the current uncommitted draft. No network or history.
#define AKS_MAX 2000
#define AKS_OUT 8192
#define PRESETS 10
#define MODE_RULES 96
enum {
    NORMAL,
    ANCIENT,
    FORMAL,
    POLITE,
    BARD,
    CASUAL,
    BRIEF,
    PIRATE,
    BUSINESS,
    DIPLOMAT,
    ACADEMIC,
    DIRECT,
    PLAIN,
    WARM,
    CHILL,
    EXCITED,
    TEXTING,
    VICTORIAN,
    COURT,
    KNIGHT,
    MAGE,
    POET,
    NOIR,
    ROBOT,
    SPACE,
    NEWS,
    COACH,
    GENTLE,
    DETECTIVE,
    FIRST_CUSTOM
};
static const char *styleNames[] = {"Normal autocorrect",
                                   "Ancient English",
                                   "Formal English",
                                   "Polite English",
                                   "Shakespearean English",
                                   "Casual / Gen Z",
                                   "Concise English",
                                   "Pirate English",
                                   "Business",
                                   "Diplomatic",
                                   "Academic",
                                   "Direct",
                                   "Plain English",
                                   "Warm and Friendly",
                                   "Laid-back",
                                   "Enthusiastic",
                                   "Text Message",
                                   "Victorian English",
                                   "Royal Court",
                                   "Medieval Knight",
                                   "Fantasy Mage",
                                   "Poetic",
                                   "Film Noir",
                                   "Robot",
                                   "Starship Crew",
                                   "Newsroom",
                                   "Coach",
                                   "Gentle",
                                   "Detective"};
_Static_assert(COUNT(styleNames) == FIRST_CUSTOM, "Missing style title");
#include "voices.h"
typedef struct {
    char src[96], dst[256];
} Phrase;
typedef struct {
    char name[48], pre[160], post[160], tone[128];
    int base, n;
    Phrase rules[MODE_RULES];
} Preset;
typedef struct {
    int count;
    Preset p[PRESETS];
} Styles;
static Styles styles;
static const char defaultModes[] =
    "# Add a [Mode name] section for each custom style. Save, then choose Reload.\r\n"
    "# Optional AI direction, for example tone=friendly and concise English\r\n"
    "# Base may be Plain or a built-in mode name. Prefix and suffix get one space.\r\n"
    "# Other lines are whole words or phrases to replace before the base style.\r\n"
    "# Use plain English text. Avoid double quotes around values.\r\n"
    "[Royal English]\r\nbase=Shakespearean English\r\n"
    "hello=Greetings, noble guest!\r\nhi=Greetings, noble guest!\r\n"
    "please=by thy leave\r\nthanks=our deepest gratitude\r\n\r\n"
    "[My Style]\r\nbase=Plain\r\nhi=Hey there!\r\nhow are you=How's it going?\r\n"
    "thanks=much appreciated\r\n# prefix=Hey!\r\n# suffix=Cheers!\r\n";
static int ieqN(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (!a[i] || lower(a[i]) != lower(b[i]))
            return 0;
    return 1;
}
static int same(const char *a, const char *b) {
    return strlen(a) == strlen(b) && ieqN(a, b, strlen(b));
}
static int readStyles(FILE *file) {
    if (!file)
        return 0;
    Styles *next = calloc(1, sizeof(Styles));
    if (!next) {
        fclose(file);
        return 0;
    }
    Preset *p = NULL;
    char line[512];
    int ok = 1;
    while (ok && fgets(line, sizeof(line), file)) {
        if (!strchr(line, '\n') && !feof(file)) {
            ok = 0;
            break;
        }
        char *s = trim(line);
        if (!strncmp(s, "\xef\xbb\xbf", 3))
            s = trim(s + 3);
        if (!*s || *s == '#' || *s == ';')
            continue;
        for (char *q = s; *q; q++)
            if ((unsigned char)*q < 32 || (unsigned char)*q > 126)
                ok = 0;
        if (!ok)
            break;
        size_t n = strlen(s);
        if (*s == '[' && s[n - 1] == ']') {
            s[n - 1] = 0;
            s = trim(s + 1);
            if (!*s || strlen(s) >= sizeof(p->name) || next->count == PRESETS) {
                ok = 0;
                break;
            }
            for (int i = 0; i < next->count; i++)
                if (same(next->p[i].name, s))
                    ok = 0;
            for (int i = 0; i < FIRST_CUSTOM; i++)
                if (same(styleNames[i], s))
                    ok = 0;
            p = &next->p[next->count++];
            strcpy(p->name, s);
            continue;
        }
        char *v = strchr(s, '=');
        if (!v || !p) {
            ok = 0;
            break;
        }
        *v++ = 0;
        v = trim(v);
        s = trim(s);
        if (!*s) {
            ok = 0;
            break;
        }
        if (same(s, "base")) {
            int base = 0;
            if (!same(v, "Plain")) {
                for (base = 1; base < FIRST_CUSTOM && !same(v, styleNames[base]); base++)
                    ;
            }
            if (base == FIRST_CUSTOM)
                ok = 0;
            p->base = base;
        } else if (same(s, "tone")) {
            if (strlen(v) >= sizeof(p->tone) || strstr(v, "<|"))
                ok = 0;
            else
                strcpy(p->tone, v);
        } else if (same(s, "prefix") || same(s, "suffix")) {
            if (strlen(v) >= sizeof(p->pre))
                ok = 0;
            else
                strcpy(same(s, "prefix") ? p->pre : p->post, v);
        } else if (p->n == MODE_RULES || strlen(s) >= sizeof(p->rules[0].src) ||
                   strlen(v) >= sizeof(p->rules[0].dst))
            ok = 0;
        else {
            strcpy(p->rules[p->n].src, s);
            strcpy(p->rules[p->n++].dst, v);
        }
    }
    if (ferror(file))
        ok = 0;
    fclose(file);
    if (ok)
        styles = *next;
    free(next);
    return ok;
}
static const char *styleName(int i) {
    if (i < 0 || i >= FIRST_CUSTOM + styles.count)
        return styleNames[0];
    return i < FIRST_CUSTOM ? styleNames[i] : styles.p[i - FIRST_CUSTOM].name;
}
typedef struct {
    char s[AKS_OUT];
    size_t n;
    int fail;
} Text;
static int wordChar(char c) {
    return letter(c) || (c >= '0' && c <= '9') || c == '\'' || c == '_' || (unsigned char)c >= 128;
}
static void addN(Text *t, const char *s, size_t n) {
    if (t->fail || n >= sizeof(t->s) - t->n) {
        t->fail = 1;
        return;
    }
    memcpy(t->s + t->n, s, n);
    t->n += n;
    t->s[t->n] = 0;
}
static void add(Text *t, const char *s) {
    addN(t, s, strlen(s));
}
static int ends(char c) {
    return c && strchr(".!?", c) != NULL;
}
static int starts(const char *s, const char *term) {
    size_t n = strlen(term);
    return n && ieqN(s, term, n) && !wordChar(s[n]);
}
// Common shorthand, then sentence-level and register-specific phrase choices.
typedef struct {
    const char *from, *to;
} Pair;
static const Pair normalize[] = {{"hello guys", "hello everyone"},
                                 {"hey guys", "hello everyone"},
                                 {"hi guys", "hello everyone"},
                                 {"guys", "everyone"},
                                 {"how are you all doing", "how are you all"},
                                 {"how are u all doing", "how are you all"},
                                 {"how are yall", "how are you all"},
                                 {"how are y'all", "how are you all"},
                                 {"hows it going", "how are you"},
                                 {"hows your day", "how is your day going"},
                                 {"how's your day", "how is your day going"},
                                 {"whats going on", "what is going on"},
                                 {"what's going on", "what is going on"},
                                 {"what's up bro", "what is up"},
                                 {"whats up bro", "what is up"},
                                 {"can u pls", "can you please"},
                                 {"could u pls", "could you please"},
                                 {"do u wanna", "do you want to"},
                                 {"i wanna", "I want to"},
                                 {"youre", "you are"},
                                 {"howd", "how did"},
                                 {"wont", "will not"},
                                 {"cya", "see you later"},
                                 {"whats", "what is"},
                                 {"what's", "what is"},
                                 {"whens", "when is"},
                                 {"where's", "where is"},
                                 {"whos", "who is"},
                                 {"who's", "who is"},
                                 {"hows", "how is"},
                                 {"mb", "my apologies"},
                                 {"imma", "I am going to"},
                                 {"omg", "oh my goodness"},
                                 {"i gotta", "I have to"},
                                 {"you guys", "you all"},
                                 {"thx so much", "thank you so much"},
                                 {"tysm", "thank you so much"},
                                 {"np", "no problem"},
                                 {"u r", "you are"},
                                 {"hi there", "hello"},
                                 {"hello there", "hello"},
                                 {"hey there", "hello"},
                                 {"yo bro", "hey"},
                                 {"hey bro", "hey"},
                                 {"yo", "hey"},
                                 {"hru", "how are you"},
                                 {"how are u doing", "how are you"},
                                 {"how r u doing", "how are you"},
                                 {"how are you doing", "how are you"},
                                 {"how r u", "how are you"},
                                 {"how ru", "how are you"},
                                 {"how's it going", "how are you"},
                                 {"how are u", "how are you"},
                                 {"how ar u", "how are you"},
                                 {"how ar you", "how are you"},
                                 {"ar u", "are you"},
                                 {"ar you", "are you"},
                                 {"an u", "can you"},
                                 {"an you", "can you"},
                                 {"i ant", "I cannot"},
                                 {"i an", "I can"},
                                 {"what ar", "what are"},
                                 {"when ar", "when are"},
                                 {"where ar", "where are"},
                                 {"wanna play", "want to play"},
                                 {"im gonna", "I am going to"},
                                 {"i dunno", "I do not know"},
                                 {"dunno", "I do not know"},
                                 {"whatcha doing", "what are you doing"},
                                 {"wyd rn", "what are you doing right now"},
                                 {"wym", "what do you mean"},
                                 {"wdym", "what do you mean"},
                                 {"wya rn", "where are you right now"},
                                 {"ofc", "of course"},
                                 {"tyvm", "thank you very much"},
                                 {"dw", "do not worry"},
                                 {"yall", "you all"},
                                 {"gonna be", "going to be"},
                                 {"cmon", "come on"},
                                 {"tryna", "trying to"},
                                 {"its been", "it has been"},
                                 {"its a", "it is a"},
                                 {"its not", "it is not"},
                                 {"ill help", "I will help"},
                                 {"ill send", "I will send"},
                                 {"ill come", "I will come"},
                                 {"havent", "have not"},
                                 {"haven't", "have not"},
                                 {"wasnt", "was not"},
                                 {"wasn't", "was not"},
                                 {"wouldnt", "would not"},
                                 {"wouldn't", "would not"},
                                 {"shouldnt", "should not"},
                                 {"shouldn't", "should not"},
                                 {"couldnt", "could not"},
                                 {"couldn't", "could not"},
                                 {"how you doing", "how are you"},
                                 {"how do u do", "how are you"},
                                 {"how do you do", "how are you"},
                                 {"what's up", "what is up"},
                                 {"whats up", "what is up"},
                                 {"what's good", "what is up"},
                                 {"wsg", "what is up"},
                                 {"sup", "what is up"},
                                 {"wyd", "what are you doing"},
                                 {"wya", "where are you"},
                                 {"wbu", "what about you"},
                                 {"hbu", "how about you"},
                                 {"idk", "I do not know"},
                                 {"idc", "I do not care"},
                                 {"ikr", "I know, right"},
                                 {"tbh", "to be honest"},
                                 {"ngl", "to be honest"},
                                 {"fr", "for real"},
                                 {"rn", "right now"},
                                 {"imo", "in my opinion"},
                                 {"brb", "I will be right back"},
                                 {"btw", "by the way"},
                                 {"lmk", "let me know"},
                                 {"nvm", "never mind"},
                                 {"np", "no problem"},
                                 {"omw", "I am on my way"},
                                 {"tysm", "thank you so much"},
                                 {"thx", "thanks"},
                                 {"ty", "thank you"},
                                 {"plz", "please"},
                                 {"pls", "please"},
                                 {"tmr", "tomorrow"},
                                 {"tmrw", "tomorrow"},
                                 {"msg", "message"},
                                 {"ppl", "people"},
                                 {"abt", "about"},
                                 {"bc", "because"},
                                 {"cuz", "because"},
                                 {"bcz", "because"},
                                 {"rly", "really"},
                                 {"sry", "sorry"},
                                 {"u", "you"},
                                 {"ur", "your"},
                                 {"r", "are"},
                                 {"y", "why"},
                                 {"im", "I am"},
                                 {"i'm", "I am"},
                                 {"i'll", "I will"},
                                 {"i've", "I have"},
                                 {"i'd", "I would"},
                                 {"ill be", "I will be"},
                                 {"dont", "do not"},
                                 {"don't", "do not"},
                                 {"cant", "cannot"},
                                 {"can't", "cannot"},
                                 {"wont", "will not"},
                                 {"won't", "will not"},
                                 {"didnt", "did not"},
                                 {"didn't", "did not"},
                                 {"isnt", "is not"},
                                 {"isn't", "is not"},
                                 {"doesn't", "does not"},
                                 {"doesnt", "does not"},
                                 {"you're", "you are"},
                                 {"youre", "you are"},
                                 {"we're", "we are"},
                                 {"it's", "it is"},
                                 {"that's", "that is"},
                                 {"lets", "let us"},
                                 {"let's", "let us"},
                                 {"gonna", "going to"},
                                 {"wanna", "want to"},
                                 {"gotta", "have to"},
                                 {"gimme", "give me"},
                                 {"lemme", "let me"},
                                 {"got it", "understood"},
                                 {"ok", "okay"},
                                 {"k", "okay"},
                                 {"yeah", "yes"},
                                 {"yep", "yes"},
                                 {"nah", "no"},
                                 {"asap", "as soon as possible"},
                                 {"gm", "good morning"},
                                 {"gn", "good night"},
                                 {"ily", "I love you"},
                                 {"imy", "I miss you"},
                                 {"i", "I"},
                                 {NULL, NULL}};
typedef struct {
    const char *phrase, *alt[7];
} Voice;
static const Voice voices[] = {
    // Ancient, formal, polite, Shakespearean, casual, concise, pirate
    {"how are you all",
     {"how fare ye all", "how is everyone today", "how have you all been", "how fare ye, one and all",
      "how are y'all", "how are you all", "how be ye all"}},
    {"I am going to",
     {"I shall", "I intend to", "I am going to", "I shall", "I'm gonna", "I'll", "I be going to"}},
    {"I am happy to",
     {"I am glad to", "I am pleased to", "I would be delighted to", "gladly shall I", "I'm happy to",
      "I'll gladly", "I'll gladly"}},
    {"I need help",
     {"I have need of aid", "I require assistance", "I would appreciate some help",
      "I have need of assistance", "I need help", "I need help", "I need a hand"}},
    {"your help",
     {"thy aid", "your assistance", "your help", "thy kind assistance", "your help", "your help",
      "yer help"}},
    {"help with",
     {"aid with", "assistance with", "help with", "aid with", "help with", "help with", "help with"}},
    {"do you want to",
     {"wouldst thou", "would you like to", "would you like to", "wouldst thou care to", "wanna",
      "want to", "would ye like to"}},
    {"can we", {"may we", "could we", "could we please", "might we", "can we", "can we", "can we"}},
    {"can I get",
     {"may I have", "may I receive", "could I please have", "might I have", "can I get", "may I have",
      "can I have"}},
    {"see you tomorrow",
     {"until the morrow", "I will see you tomorrow", "I look forward to seeing you tomorrow",
      "till we meet upon the morrow", "see u tmrw", "see you tomorrow", "till tomorrow, matey"}},
    {"I have to go",
     {"I must depart", "I must leave", "I am afraid I must go", "I must take my leave", "gotta go",
      "I must go", "I must set sail"}},
    {"I miss you",
     {"I long for thee", "I miss your company", "I miss you", "my heart longs for thee", "imy",
      "I miss you", "I miss ye"}},
    {"I love you",
     {"I hold thee dear", "I love you", "I love you dearly", "I love thee with all my heart", "ily",
      "I love you", "I love ye"}},
    {"I would like to",
     {"I wish to", "I would like to", "I would be happy to", "I would fain", "I wanna", "I'd like to",
      "I wish to"}},
    {"come here",
     {"come hither", "come here", "come over here", "come hither", "come here", "come here",
      "come aboard"}},
    {"where are you right now",
     {"where art thou now", "where are you at present", "may I ask where you are now",
      "where art thou at this hour", "wya rn", "where are you", "where be ye now"}},
    {"what is going on",
     {"what has befallen us", "what is happening", "may I ask what is happening", "what stirs here",
      "what's going on", "what happened", "what be happening"}},
    {"are you free",
     {"hast thou time", "are you available", "would you happen to be free", "art thou at leisure",
      "are u free", "are you free", "be ye free"}},
    {"how are you today",
     {"how farest thou this day", "how are you today", "how are you feeling today",
      "how dost thou fare this day", "how are u today", "how are you today", "how be ye today"}},
    {"how is your day going",
     {"how fares thy day", "how has your day been", "how has your day been so far", "how fares thy day",
      "how's your day going", "how is your day", "how be yer day"}},
    {"I just got back",
     {"I have just returned", "I have just returned", "I have just returned", "I am but newly returned",
      "I just got back", "I am back", "I be back"}},
    {"doing good",
     {"faring well", "doing well", "doing well", "faring well", "doing good", "well", "doing well"}},
    {"I hope", {"I trust", "I hope", "I sincerely hope", "I do hope", "I hope", "I hope", "I hope"}},
    {"play a game",
     {"play a game", "play a game", "play a game", "partake in a game", "play a game", "play a game",
      "play a game"}},
    {"what time",
     {"at what hour", "at what time", "at what time", "at what hour", "what time", "what time",
      "what time"}},
    {"get back to me",
     {"send me word", "respond to me", "get back to me", "send word to me", "get back to me", "reply",
      "send me word"}},
    {"help me",
     {"aid me", "assist me", "help me", "lend me thy aid", "help me", "help me", "lend me a hand"}},
    {"how are you",
     {"how farest thou", "how are you today", "how have you been", "how dost thou fare",
      "how's it going", "how are you", "how be ye"}},
    {"what is up",
     {"what tidings hast thou", "how have you been", "how has your day been",
      "what news dost thou bring", "what's up", "any news", "what news be there"}},
    {"what are you doing",
     {"what dost thou now", "what are you currently working on", "may I ask what you are doing",
      "what dost thou undertake", "wyd", "what are you doing", "what be ye up to"}},
    {"where are you",
     {"where art thou", "where are you currently", "may I ask where you are", "where art thou", "wya",
      "where are you", "where be ye"}},
    {"how can I help",
     {"how may I aid thee", "how may I assist you", "how may I be of help", "how might I serve thee",
      "how can I help", "how can I help", "how can I lend a hand"}},
    {"can you please",
     {"canst thou", "would you kindly", "could you please", "prithee, wouldst thou", "can you",
      "please", "could ye"}},
    {"could you please",
     {"couldst thou", "would you kindly", "could you please", "prithee, couldst thou", "can you",
      "please", "could ye"}},
    {"can you",
     {"canst thou", "would you be able to", "could you please", "prithee, canst thou", "can u",
      "can you", "can ye"}},
    {"could you",
     {"couldst thou", "would you be able to", "could you please", "prithee, couldst thou", "could u",
      "can you", "could ye"}},
    {"would you",
     {"wouldst thou", "would you", "would you kindly", "wouldst thou", "would u", "would you",
      "would ye"}},
    {"will you",
     {"wilt thou", "will you", "would you be willing to", "wilt thou", "will u", "will you",
      "will ye"}},
    {"do you have",
     {"hast thou", "do you have", "might you have", "hast thou", "you got", "do you have", "have ye"}},
    {"do you",
     {"dost thou", "do you", "may I ask whether you", "dost thou", "do u", "do you", "do ye"}},
    {"are you", {"art thou", "are you", "are you", "art thou", "are u", "are you", "be ye"}},
    {"can I", {"may I", "may I", "would it be all right if I", "may I", "can I", "can I", "may I"}},
    {"I do not know",
     {"I know not", "I am uncertain", "I am not quite sure", "I know not", "idk", "I don't know",
      "I know not"}},
    {"I do not care",
     {"I care not", "I am indifferent", "it does not matter to me", "it matters not to me", "idc",
      "I don't care", "I care not a bit"}},
    {"I want to",
     {"I wish to", "I would like to", "I would love to", "I would fain", "I wanna", "I want to",
      "I aim to"}},
    {"I need you to",
     {"I bid thee", "I would like you to", "could you please", "I pray thee,", "I need u to", "please",
      "I ask ye to"}},
    {"I need to", {"I must", "I need to", "I need to", "I must", "I gotta", "I must", "I must"}},
    {"I need",
     {"I have need of", "I require", "I would appreciate", "I have need of", "I need", "I need",
      "I be needing"}},
    {"I want",
     {"I wish for", "I would like", "I would like", "I long for", "I want", "I want", "I be wanting"}},
    {"I think", {"I deem", "I believe", "I think", "methinks", "I think", "I think", "I reckon"}},
    {"I am sorry",
     {"I beg thy pardon", "I sincerely apologize", "I am so sorry", "I crave thy pardon", "my bad",
      "sorry", "my apologies, matey"}},
    {"I am fine",
     {"I fare well", "I am well", "I am doing well, thank you", "I fare most well", "I'm good",
      "I'm well", "I be well"}},
    {"I am", {"I am", "I am", "I am", "I am", "I'm", "I'm", "I be"}},
    {"I will", {"I shall", "I will", "I will", "I shall", "I'll", "I'll", "I'll"}},
    {"you are", {"thou art", "you are", "you are", "thou art", "you're", "you're", "ye be"}},
    {"you have", {"thou hast", "you have", "you have", "thou hast", "you've", "you've", "ye have"}},
    {"you will", {"thou shalt", "you will", "you will", "thou wilt", "you'll", "you'll", "ye'll"}},
    {"you can", {"thou canst", "you can", "you can", "thou canst", "you can", "you can", "ye can"}},
    {"you know",
     {"thou knowest", "you know", "you know", "thou knowest", "you know", "you know", "ye know"}},
    {"you do", {"thou dost", "you do", "you do", "thou dost", "you do", "you do", "ye do"}},
    {"thank you so much",
     {"many thanks to thee", "thank you very much", "thank you so much", "a thousand thanks to thee",
      "tysm", "many thanks", "much obliged, matey"}},
    {"thank you",
     {"I thank thee", "thank you", "thank you very much", "I thank thee kindly", "thanks", "thanks",
      "much obliged"}},
    {"thanks",
     {"my thanks", "thank you", "thank you so much", "my thanks to thee", "thanks", "thanks",
      "much obliged"}},
    {"sorry",
     {"pardon me", "my apologies", "I am sorry", "forgive me", "my bad", "sorry", "my apologies"}},
    {"please", {"I pray thee,", "please", "please", "prithee,", "pls", "please", "if ye will,"}},
    {"no problem",
     {"think naught of it", "certainly", "you are very welcome", "think nothing of it", "no worries",
      "no problem", "no trouble, matey"}},
    {"let me know",
     {"send me word", "please inform me", "please let me know", "pray, tell me", "lmk", "tell me",
      "give me word"}},
    {"as soon as possible",
     {"with all haste", "at the earliest opportunity", "as soon as you can", "with all due haste",
      "asap", "soon", "on the double"}},
    {"right now",
     {"this instant", "at present", "right now", "this very hour", "rn", "now", "right this instant"}},
    {"good morning",
     {"hail this morn", "good morning", "good morning", "good morrow", "morning", "morning",
      "ahoy this morn"}},
    {"good night",
     {"rest well", "good night", "sleep well", "sweet dreams be thine", "gn", "good night",
      "fair winds"}},
    {"see you later",
     {"fare thee well", "until later", "see you later", "fare thee well", "catch you later", "see you",
      "fair winds"}},
    {"goodbye", {"farewell", "goodbye", "take care", "fare thee well", "bye", "bye", "fair winds"}},
    {"bye", {"farewell", "goodbye", "take care", "fare thee well", "bye", "bye", "fair winds"}},
    {"okay", {"so be it", "understood", "of course", "very well", "ok", "OK", "aye"}},
    {"yes", {"aye", "yes", "yes, of course", "aye", "yeah", "yes", "aye"}},
    {"no", {"nay", NULL, NULL, "nay", "nah", NULL, "nay"}},
    {"help", {"aid", "assist", "help", "lend a hand to", "help", "help", "help"}},
    {"send", {"send", "send", "send", "send", "send", "send", "send"}},
    {"give me", {"grant me", "provide me with", "give me", "grant me", "gimme", "give me", "hand me"}},
    {"tell me", {"tell me", "inform me", "tell me", "tell me", "tell me", "tell me", "tell me"}},
    {"talk", {"speak", "speak", "talk", "speak", "chat", "talk", "talk"}},
    {"about", {"about", "about", "about", "about", "about", "about", "about"}},
    {"because", {"for", "because", "because", "for", "cuz", "because", "because"}},
    {"before", {"ere", NULL, NULL, "ere", NULL, NULL, "before"}},
    {"tomorrow",
     {"on the morrow", "tomorrow", "tomorrow", "upon the morrow", "tmrw", "tomorrow", "tomorrow"}},
    {"today", {"this day", NULL, NULL, "this day", NULL, NULL, "today"}},
    {"now", {"now", "now", "now", "forthwith", "now", "now", "now"}},
    {"soon", {"anon", "shortly", "soon", "anon", "soon", "soon", "soon"}},
    {"here", {"here", "here", "here", "here", "here", "here", "here"}},
    {"my friend",
     {"my friend", "my friend", "my friend", "my good friend", "bestie", "friend", "me heartie"}},
    {"friend", {"kinsman", "friend", "friend", "good friend", "friend", "friend", "matey"}},
    {"friends", {"kinsfolk", "friends", "friends", "good friends", "friends", "friends", "hearties"}},
    {"bro", {"brother", "friend", "friend", "good sir", "bro", "friend", "matey"}},
    {"everyone", {"all ye", "everyone", "everyone", "one and all", "everyone", "all", "me hearties"}},
    {"your", {"thy", "your", "your", "thy", "ur", "your", "yer"}},
    {"yours", {"thine", "yours", "yours", "thine", "yours", "yours", "yers"}},
    {"you", {"thee", "you", "you", "thee", "u", "you", "ye"}},
    {"my", {"my", "my", "my", "my", "my", "my", "me"}},
    {"love", {"love", "love", "love", "adore", "love", "love", "love"}},
    {"really", {"truly", "truly", "really", "verily", "really", "", "truly"}},
    {"very", {"most", "very", "very", "exceedingly", "very", "", "mighty"}},
    {"just", {NULL, NULL, NULL, NULL, NULL, "", NULL}},
    {"in order to", {NULL, NULL, NULL, NULL, NULL, "to", NULL}},
    {"at this point in time", {NULL, NULL, NULL, NULL, NULL, "now", NULL}},
    {"message", {"word", "message", "message", "missive", "msg", "message", "message"}},
    {"amazing", {"wondrous", "remarkable", "wonderful", "wondrous", "awesome", "great", "mighty fine"}},
    {"nice", {"fair", "pleasant", "lovely", "fair", "nice", "nice", "fine"}},
    {"great", {"grand", "excellent", "great", "most excellent", "awesome", "great", "grand"}},
    {"happy", {"glad", "pleased", "happy", "merry", "happy", "glad", "merry"}},
    {"bad", {"ill", "poor", "unfortunate", "woeful", "bad", "bad", "rotten"}},
    {"work", {"labour", "work", "work", "labour", "work", "work", "work"}},
    {"want to", {"wish to", "wish to", "want to", "wish to", "wanna", "want to", "want to"}},
    {"want", {"wish for", "want", "want", "desire", "want", "want", "want"}},
    {"do not", {"do not", "do not", "do not", "do not", "don't", "don't", "do not"}},
    {"cannot", {"cannot", "cannot", "cannot", "cannot", "can't", "can't", "cannot"}},
    {"it is", {"it is", "it is", "it is", "'tis", "it's", "it's", "it be"}},
    {"that is", {"that is", "that is", "that is", "'tis", "that's", "that's", "that be"}},
    {"let us", {"let us", "let us", "let us", "let us", "let's", "let's", "let's"}},
    {"hi", {"hail", "hello", "hello", "good morrow", "hey", "hi", "ahoy"}},
    {"hey", {"hail", "hello", "hello", "good morrow", "hey", "hi", "ahoy"}},
    {"hello", {"hail", "hello", "hello", "good morrow", "hey", "hi", "ahoy"}},
    {NULL, {NULL}}};

static int anyPrefix(const char *s, const char *const *choices) {
    for (; *choices; choices++)
        if (starts(s, *choices))
            return 1;
    return 0;
}
static int isQuestion(const char *s) {
    static const char *const q[] = {
        "how",       "what",    "where",    "when",      "who",      "why",      "which",
        "would you", "can you", "will you", "could you", "did you",  "do you",   "are you",
        "can i",     "could i", "may i",    "is it",     "is there", "are we",   "should i",
        "can we",    "does it", "have you", "shall we",  "could we", "are they", NULL};
    return anyPrefix(s, q);
}
static int isRequest(const char *s) {
    static const char *const q[] = {
        "send",  "tell",    "give",   "help",  "show",   "join",    "wait",   "come",   "check",
        "call",  "look",    "bring",  "get",   "take",   "read",    "find",   "open",   "stop",
        "share", "pass",    "review", "reply", "fix",    "explain", "play",   "meet",   "ask",
        "make",  "add",     "remove", "write", "keep",   "close",   "invite", "finish", "try",
        "say",   "message", "answer", "pay",   "update", "change",  NULL};
    return anyPrefix(s, q);
}
static const char *skipSpace(const char *s) {
    while (*s == ' ')
        s++;
    return s;
}
static size_t protectedSpan(const char *s) {
    const char *end = s;
    if (*s == '\x60') {
        end = strchr(s + 1, '\x60');
        return end ? (size_t)(end + 1 - s) : strlen(s);
    }
    while (*end && *end != ' ' && *end != '\n' && *end != '\r')
        end++;
    size_t n = (size_t)(end - s);
    return *s == '#' || *s == '/' || *s == '@' || memchr(s, '@', n) || memchr(s, '_', n) ||
                   memchr(s, '/', n) || !strncmp(s, "www.", 4) || memchr(s, ':', n) ||
                   (*s >= '0' && *s <= '9')
               ? n
               : 0;
}
static void go(Text *out, const char *s, int phase, int mode, const Preset *p) {
    int initial = 1, question = 0, hasWords = 0;

    while (*s && !out->fail) {
        size_t locked = protectedSpan(s);
        if (locked) {
            addN(out, s, locked);
            s += locked;
            initial = ends(s[-1]);
            hasWords = 0;
            question = 0;
            continue;
        }
        if (!wordChar(*s)) {
            char c = *s++;
            if (phase == 1 && ends(c) && out->n && ends(out->s[out->n - 1]))
                continue;
            if (ends(c)) {
                initial = 1;
                question = 0;
                hasWords = 0;
            }
            if (c == ' ' && out->n && out->s[out->n - 1] == ' ')
                continue;
            addN(out, &c, 1);
            continue;
        }
        size_t n = 0;
        while (wordChar(s[n]))
            n++;
        const char *value = NULL;
        size_t consumed = n;
        char buf[RESULT_CAP] = {0}, key[TOKEN_CAP] = {0};
        if (n < sizeof(key)) {
            memcpy(key, s, n);
            for (size_t j = 0; j < n; j++)
                key[j] = lower(key[j]);
        }
        if (phase == 0) {
            // Respect custom word rules and recover missing letters on submit.
            Entry *x = *key ? lookup(engine, key, 0) : NULL;
            int customWord = x && x->custom;
            if (customWord)
                value = x->custom;
            if (!value)
                for (const Pair *r = normalize; r->from; r++)
                    if (starts(s, r->from)) {
                        value = r->to;
                        consumed = strlen(r->from);
                        break;
                    }
            if (!value && n < TOKEN_CAP &&
                ((!x && n >= 6) || (x && (x->shortForm || (!x->asTyped && (n < 3 || !lexFlags(key)) &&
                                                           lower(*s) == *s))))) {
                char raw[TOKEN_CAP];
                memcpy(raw, s, n);
                raw[n] = 0;
                if (correct(engine, raw, buf)) {
                    value = buf;
                    for (const Pair *r = normalize; r->from; r++)
                        if (same(buf, r->from)) {
                            value = r->to;
                            break;
                        }
                }
            }
        } else if (phase == 1 && p) {
            size_t best = 0;
            for (int i = 0; i < p->n; i++) {
                size_t len = strlen(p->rules[i].src);
                if (len >= best && starts(s, p->rules[i].src)) {
                    best = consumed = len;
                    value = p->rules[i].dst;
                }
            }
        } else if (phase == 2) {
            if (!initial && out->n > 2 && out->s[out->n - 1] == ' ' &&
                strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", out->s[out->n - 2]) &&
                (starts(s, "can you") || starts(s, "could you") || starts(s, "would you") ||
                 starts(s, "are you") || starts(s, "will you"))) {
                if (!question) {
                    out->s[out->n - 1] = '.';
                    add(out, " ");
                    initial = 1;
                }
            }
            if (initial) {
                question = isQuestion(s);
                if (mode && isRequest(s)) {
                    if (mode == POLITE) {
                        add(out, "Could you please ");
                        question = 1;
                        initial = 0;
                    }
                    if (mode == FORMAL) {
                        add(out, "Please ");
                        initial = 0;
                    }
                    if (mode == BARD) {
                        add(out, "Prithee, ");
                        initial = 0;
                    }
                    if (mode == ANCIENT) {
                        add(out, "I pray thee, ");
                        initial = 0;
                    }
                }
            }
            if (mode) {
                for (const Voice *v = voices; v->phrase; v++)
                    if (starts(s, v->phrase)) {
                        value = v->alt[mode - 1];
                        consumed = strlen(v->phrase);
                        break;
                    }
                if ((same(key, "hi") || same(key, "hey") || same(key, "hello")) && initial) {
                    const char *next = skipSpace(s + n);
                    if (*next == ',')
                        next = skipSpace(next + 1);
                    if (isQuestion(next) || isRequest(next) || starts(next, "i") ||
                        starts(next, "please")) {
                        static const char *greet[] = {"",        "Hail! ",        "Good day. ",
                                                      "Hello! ", "Good morrow! ", "Hey! ",
                                                      "Hi. ",    "Ahoy! "};
                        add(out, greet[mode]);
                        s = next;
                        continue;
                    }
                }
                const char *after = skipSpace(s + consumed);
                if ((starts(s, "good morning") || starts(s, "good night") || same(key, "everyone") ||
                     starts(s, "what is up") || starts(s, "how are you")) &&
                    isQuestion(after)) {
                    if (value)
                        add(out, value);
                    else
                        addN(out, s, consumed);
                    if (out->fail)
                        return;
                    if (initial && out->n >= strlen(value ? value : "")) {
                        size_t idx = out->n - (value ? strlen(value) : consumed);
                        if (idx < out->n)
                            out->s[idx] = upper(out->s[idx]);
                    }
                    add(out, starts(s, "what is up") || starts(s, "how are you") ? "? " : "! ");
                    initial = 1;
                    hasWords = 0;
                    s = after;
                    continue;
                }
                if ((mode == BARD || mode == ANCIENT) && same(key, "you") && initial)
                    value = "thou";
                if (mode == BARD && same(key, "help") && !starts(s, "help me") && !starts(s, "help us"))
                    value = "aid";
                if (mode == ANCIENT && same(key, "help") && initial)
                    value = "aid";
                if ((mode == POLITE || mode == FORMAL) && starts(s, "please") &&
                    isRequest(skipSpace(s + n)))
                    value = "please";
            }
        }
        size_t start = out->n;
        if (value)
            add(out, value);
        else
            addN(out, s, consumed);
        if (out->fail)
            return;
        if (phase == 2 && out->n > start) {
            if (initial && (mode != NORMAL || !p))
                out->s[start] = upper(out->s[start]);
            hasWords = 1;
            initial = ends(out->s[out->n - 1]);
            if (initial)
                question = 0;
        }
        s += consumed;
    }

    if (phase == 2 && hasWords && out->n && !out->fail) {
        char c = out->s[out->n - 1];
        if (!ends(c) && !strchr(",;:'\")]} ", c) && (unsigned char)c < 128) {
            if (question)
                add(out, "?");
            else if (mode != CASUAL && mode != NORMAL)
                add(out, ".");
        }
    }
}
#include "sentence.h"
static inline int rewrite(int style, const char *input, char result[AKS_OUT]) {
    if (style < 1 || style >= FIRST_CUSTOM + styles.count || !input || !*input ||
        strlen(input) > AKS_MAX)
        return 0;
    const Preset *p = style >= FIRST_CUSTOM ? &styles.p[style - FIRST_CUSTOM] : NULL;
    int mode = p ? p->base : style;
    char clean[AKS_MAX + 1];
    strcpy(clean, input);
    input = trim(clean);
    if (!*input)
        return 0;
    Text a = {0}, b = {0};
    go(&a, input, 0, mode, p);
    if (a.fail)
        return 0;
    if (p) {
        // A whole-message custom match also accepts the literal shorthand.
        int literal = 0;
        for (int i = p->n - 1; i >= 0; i--)
            if (same(input, p->rules[i].src)) {
                add(&b, p->rules[i].dst);
                literal = 1;
                break;
            }
        if (!literal)
            go(&b, a.s, 1, mode, p);
        if (b.fail)
            return 0;
        memset(&a, 0, sizeof(a));
    }
    const char *text = skipSpace(p ? b.s : a.s);
    Text final = {0};
    if (p && *p->pre) {
        add(&final, p->pre);
        add(&final, " ");
    }
    if (mode)
        rewriteSentences(&final, text, mode, p);
    else
        go(&final, text, 2, NORMAL, p);
    if (p && *p->post) {
        add(&final, " ");
        add(&final, p->post);
    }
    if (final.fail || !final.n || final.n > AKS_MAX)
        return 0;
    strcpy(result, final.s);
    return 1;
}
