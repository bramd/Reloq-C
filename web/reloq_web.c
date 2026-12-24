#include "reloq_eci.h"
#include <emscripten.h>
#include <stdlib.h>
#include <string.h>
static short buf[1100];static ECIHand e;static int cur=-1;
static char phones[8192],part[1024];static size_t used;static int full;
EM_JS(int, emit_pcm, (const short *p,int n), { return Module.onPcm(HEAP16.slice(p>>1,(p>>1)+n)); });
EM_JS(void, emit_mark, (int n), { Module.onMark?.(n); });
static int ECICALL cb(ECIHand h,int m,int n,void *d){(void)h;(void)d;
  if(m==0)return emit_pcm(buf,n);
  if(m==1){if(used+(size_t)n<sizeof phones){memcpy(phones+used,part,(size_t)n);used+=(size_t)n;}else full=1;}
  if(m==2)emit_mark(n);
  return 1;}
static int ready(int lang){
  if(lang==cur)return 1;
  if(e)eciDelete(e);
  e=eciNewEx(lang);cur=lang;if(!e){cur=-1;return 0;}
  eciRegisterCallback(e,cb,0);eciSetOutputBuffer(e,1100,buf);return 1;}
/* Tuning settings that test builds read with getenv. A null value removes one. */
EMSCRIPTEN_KEEPALIVE void knob(const char *name,const char *value){if(value)setenv(name,value,1);else unsetenv(name);}
/* The engine speaks `[...] even with tags off, so without tags the marker itself has to go. */
static int add(const char *text,int tags,int marks){
  int word=0;eciClearInput(e);
  if(eciSetParam(e,RELOQ_ECI_PROCESS_TAGS,tags)<0)return 0;
  if(!tags&&strchr(text,'`'))return 0;
  while(marks&&*text){size_t n=strspn(text," \t\r\n"),w=strcspn(text+n," \t\r\n");
    if(n&&!eciAddTextUtf8(e,text,n,0))return 0;
    if(w&&(!eciInsertIndex(e,++word)||!eciAddTextUtf8(e,text+n,w,0)))return 0;
    text+=n+w;}
  return !*text||eciAddTextUtf8(e,text,strlen(text),0);}
/* voice 1..8; speed 0..250; pitch 0..100; -1 keeps the preset. Returns 1 on success. */
EMSCRIPTEN_KEEPALIVE int speak(int lang,int rate,int voice,int speed,int pitch,int tags,int marks,const char *text){
  if(!ready(lang)||eciSetParam(e,RELOQ_ECI_SAMPLE_RATE,rate)<0)return 0;
  if(voice>0)eciCopyVoice(e,voice,0);
  if(speed>=0)eciSetVoiceParam(e,0,eciSpeed,speed);
  if(pitch>=0)eciSetVoiceParam(e,0,eciPitchBaseline,pitch);
  const char *melody=getenv("NL_MELODY");
  if(melody&&voice>0)eciSetVoiceParam(e,0,eciPitchFluctuation,eciGetVoiceParam(e,voice,eciPitchFluctuation)*atoi(melody)/100);
  return add(text,tags,marks)&&eciSynthesize(e)&&eciSynchronize(e);
}
/* What the engine makes of the text, or null. */
EMSCRIPTEN_KEEPALIVE const char *phonemes(int lang,int tags,const char *text){
  used=0;full=0;if(!ready(lang)||!add(text,tags,0))return 0;
  int mode=eciSetParam(e,eciSynthMode,1),ok=eciGeneratePhonemes(e,sizeof part,part);
  eciSetParam(e,eciSynthMode,mode);phones[used]=0;return ok&&!full?phones:0;}
/* A preset's own value, so a page can start its speed and pitch controls there. */
EMSCRIPTEN_KEEPALIVE int preset(int lang,int voice,int parameter){return ready(lang)?eciGetVoiceParam(e,voice,parameter):-1;}
