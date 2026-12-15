// Deterministic boundary checks. Stand in for inference to force bad samples.
#include <assert.h>
#include "engine.h"
typedef char PathChar;
static Engine *engine;
static Token token;
static const char *settings="", *fixes="";
static int seed(const char *p,const char *s){return 0;}
#include "ai-text.h"
static int attempts;
static int never(void){return 0;}
static int always(void){return 1;}
int generate(const char *prompt,char *out,size_t cap,int limit,int (*cancel)(void)){
    attempts++;
    return 0;
}
static FILE *rules(const char *text){
    FILE *f=tmpfile();
    assert(f); fputs(text,f);rewind(f);return f;
}
int main(void){
    engine=build("edc",5,1);
    assert(engine);
    assert(readSentences(rules(defaultSentences)));
    Message job;char out[AKS_MAX+1];
    for(int mode=1;mode<FIRST_CUSTOM;mode++){
        assert(prepareMessage(&job,mode,"HI HOW ARE U?"));
        assert(aiRewrite(&job,out,never));
        assert(!strcmp(out,examplesByMode[mode].hello));
        assert(!aiRewrite(&job,out,always));
    }
    assert(readSentences(rules("[Formal English]\nalpha = One complete thought.\nbeta = A different thought.\n")));
    assert(prepareMessage(&job,FORMAL,"alpha. beta."));
    assert(!readSentences(rules("[Formal English]\nbroken line")));
    assert(saved.count==2);
    assert(readSentences(rules(defaultSentences)));
    assert(aiRewrite(&job,out,never));
    assert(!strcmp(out,"One complete thought. A different thought."));
    assert(!attempts);
    styles.count=1;
    strcpy(styles.p[0].name,"Test");
    assert(readSentences(rules("[Test]\nalpha=This part is complete.\n")));
    assert(prepareMessage(&job,FIRST_CUSTOM,"alpha. We are testing a second sentence."));
    out[0]=0;
    assert(!aiRewrite(&job,out,never) && !*out && heldSentence==2 && attempts==3);
    assert(!prepareMessage(&job,FORMAL,"/command"));
    assert(prepareMessage(&job,FORMAL,"I will meet you at 5 pm"));
    assert(!acceptable(&job,"I will meet you at 5 pm, as requested."));
    assert(!acceptable(&job,"I shall meet you at 8 pm."));
    assert(!acceptable(&job,"I shall meet you at 5 am."));
    assert(!acceptable(&job,"Dear [Name], I shall meet you at 5 pm."));
    char hour[128]="I shall meet you at 5:00 PM.";
    restoreNumbers(job.clean,hour);
    assert(!strcmp(hour,"I shall meet you at 5 PM."));
    assert(!substantial("The train departed yesterday","Just a note, the train departed yesterday."));
    assert(prepareMessage(&job,FORMAL,"I have finished the report."));
    assert(!acceptable(&job,"I have not yet completed the report."));
    for(int i=0;i<1000;i++){
        char input[AKS_MAX+1];
        int n=rand()%AKS_MAX+1;
        for(int j=0;j<n;j++)input[j]="a. !?9x'/"[rand()%9];
        input[n]=0;
        if(prepareMessage(&job,FORMAL,input))assert(strlen(job.clean)<=AKS_MAX);
    }
    free(engine);puts("28 reference pairs, immutable saved rules, retries, no partial delivery, cancellation and meaning checks passed.");
}
