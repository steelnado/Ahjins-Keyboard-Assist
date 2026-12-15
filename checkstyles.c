#include "engine.h"
typedef char PathChar;
static const char *settings="",*fixes="";
static Engine *engine;
static Token token;
static int seed(const char*p,const char*t){return 0;}
#include "styles.h"
int main(void){
 engine=build("edc",5,1);
 FILE *f=tmpfile();fputs(defaultModes,f);rewind(f);if(!readStyles(f))return 5;
 char line[2001],out[AKS_OUT];while(fgets(line,sizeof(line),stdin)){
 char *sentence=trim(line);
 for(int i=1;i<FIRST_CUSTOM+styles.count;i++)
 printf("%s  | %s\n",styleName(i),rewrite(i,sentence,out)?out:"FAILED");
 }
 free(engine);
}
