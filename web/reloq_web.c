#include "reloq_eci.h"
#include <emscripten.h>
#include <string.h>
static short buf[1100];static ECIHand e;static int cur=-1;
EM_JS(int, emit_pcm, (const short *p,int n), { return Module.onPcm(HEAP16.slice(p>>1,(p>>1)+n)); });
static int ECICALL cb(ECIHand h,int m,int n,void *d){(void)h;(void)d;return m==0?emit_pcm(buf,n):1;}
/* voice 1..8; speed 0..250; returns 1 on success */
EMSCRIPTEN_KEEPALIVE int speak(int lang,int rate,int voice,int speed,const char *text){
  if(lang!=cur){if(e)eciDelete(e);e=eciNewEx(lang);cur=lang;if(!e){cur=-1;return 0;}
    eciRegisterCallback(e,cb,0);eciSetOutputBuffer(e,1100,buf);}
  if(eciSetParam(e,RELOQ_ECI_SAMPLE_RATE,rate)<0)return 0;
  if(voice>0)eciCopyVoice(e,voice,0);
  if(speed>=0)eciSetVoiceParam(e,0,eciSpeed,speed);
  return eciAddTextUtf8(e,text,strlen(text),0)&&eciSynthesize(e)&&eciSynchronize(e);
}
