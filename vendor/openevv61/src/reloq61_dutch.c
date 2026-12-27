/* Dutch, sharing the Castilian voice and prosody tables. */
#include <stdlib.h>
#include <string.h>
extern int reloq61_german_is_question(void *,int32_t);
#include "delta.h"
#include "delta_lang.h"
#include "delta_lang.h"
#include "reloq_inline_tags.h"

extern delta_language delta_lang_dede61;
delta_language delta_lang_nlnl61;
static char settings[4096];

void delta_lang_bind_nlnl61(void)
{
    delta_lang_nlnl61=delta_lang_dede61;
    delta_lang_nlnl61.tag="nlnl61";
    delta_lang_nlnl61.name="Dutch";
    delta_lang_nlnl61.id=0xc0000;
    delta_lang_nlnl61.library_name="Static Engine Dutch";
    const char *source=delta_lang_dede61.ini;
    size_t used=0;
    for(int i=0;i<delta_lang_dede61.ini_size;) {
        if(i+5<=delta_lang_dede61.ini_size&&!memcmp(source+i,"[4.0]",5)) {
            if(used>sizeof settings-6)abort();
            memcpy(settings+used,"[12.0]",6);used+=6;i+=5;
        } else {
            if(used==sizeof settings)abort();
            settings[used++]=source[i++];
        }
    }
    delta_lang_nlnl61.ini=settings;
    delta_lang_nlnl61.ini_size=(int32_t)used;
}


#include <stdio.h>
#include "reloq61_dutch.h"
#include "reloq61_spr_output.h"
#include "reloq61_acoustic_output.h"
int reloq61_nl(void){return delta_lang_now()->id==0xc0000&&!getenv("NL_OFF");}
int reloq61_nl_knob(const char *name,int value){const char *s=getenv(name);return s?atoi(s):value;}
int reloq_dede61_begins_word(void *,const struct reloq61_spr_phone *);
int reloq_dede61_syllable_stress(delta_state *,const struct reloq61_spr_phone *);
/* Settings below are relative and limited here, so that the default leaves
 * every context as it was and no combination can leave the safe range. */
static int limited(const char *name,int least,int most,int value)
{
    value=reloq61_nl_knob(name,value);
    return value<least?least:value>most?most:value;
}
/* Percentages chosen by ear on 24 December (samples 20 C, 21 B, 22 B, 26 D, 29 B, 31 C, 34 D and 35 C) and 26 December (blind sets 44 C, 69 A, 70 C and 72 C); all others keep the engine's value. */
static int chosen(const char *name)
{
    static const struct {const char *name;int percent;} by_ear[]={{"NL_UI2",112},{"NL_UI2END",87},{"NL_EE1",108},{"NL_EE1END",85},
        {"NL_ENMLEN",65},{"NL_JREL",25},{"NL_JLEN",75},{"NL_IELEN",120},{"NL_IEILEN",135},{"NL_W2FRONT",170},{"NL_WGLIDE",60},{"NL_WINTO",60},
        {"NL_GLEN",75},{"NL_EU1",112},{"NL_EU1END",85},{"NL_EU2",110},{"NL_EU2END",120},{"NL_L2",62},{"NL_MO2",112},{"NL_STOPINTO",40}};
    for(size_t i=0;i<sizeof by_ear/sizeof *by_ear;++i)if(!strcmp(name,by_ear[i].name))return by_ear[i].percent;
    return 100;
}
static int32_t scaled(int32_t value,const char *name,int least,int most)
{return (int32_t)((int64_t)value*limited(name,least,most,chosen(name))/100);}
/* Trial settings for any sound, by its number: NL_LEN9 85 (percent), NL_HISS9 -3 and NL_GAIN24 4 (dB). Only with NL_FIT. */
static int trial(const char *what,unsigned name,int least,int most,int value)
{
    char knob[16];
    if(!getenv("NL_FIT"))return value;
    snprintf(knob,sizeof knob,"NL_%s%u",what,name);
    return limited(knob,least,most,value);
}
static int prior(delta_state *d,const struct reloq61_spr_phone *p,struct reloq61_spr_phone *out)
{
    int32_t node=vgetsc(d,1,0,*EVV_AT(const int32_t *,p->node)&~3,2);
    while(node&&(*EVV_AT(const int32_t *,node)&2))node=vgetsc(d,1,0,node,2);
    if(!node)return 0;
    *out=(struct reloq61_spr_phone){node,EVV_AT(const int32_t *,node)[1]&~3};
    return out->after!=0;
}
static int stop(unsigned name){return name==1||name==3||name==5;}
static int is_vowel(delta_state *d,const struct reloq61_spr_phone *p)
{unsigned name=reloq61_spr_feature(d,p,0);return name>=28&&name<=50;}
/* The j (26) or schwa (43) of the diminutive -je: consonant, j, schwa. */
static int in_je(void *state,const struct reloq61_spr_phone *p,unsigned name,unsigned after)
{
    struct reloq61_spr_phone j,left;
    if(name==26)return after==43&&prior(state,p,&left)&&!is_vowel(state,&left)&&reloq61_spr_feature(state,&left,0)<=27;
    return name==43&&after!=25&&prior(state,p,&j)&&in_je(state,&j,reloq61_spr_feature(state,&j,0),43);
}
/* After k (koekje, boekje) the ending needs less than elsewhere, by ear. Without a setting of its own it follows the others. */
static int je_after_k(void *state,const struct reloq61_spr_phone *p,unsigned name)
{
    struct reloq61_spr_phone j=*p,left;
    return (name==26||prior(state,p,&j))&&prior(state,&j,&left)&&reloq61_spr_feature(state,&left,0)==5;
}
static int je_softer(void *state,const struct reloq61_spr_phone *p,unsigned name)
{
    int own=je_after_k(state,p,name)?limited("NL_JEKSOFT",-1,12,3):-1;
    return own>=0?own:limited("NL_JESOFT",0,12,5);
}
/* The n of -en at the end of a word, not that of the article "een". */
static int final_en(void *state,const struct reloq61_spr_phone *p,unsigned name)
{
    struct reloq61_spr_phone e,next;
    return name==22&&prior(state,p,&e)&&reloq61_spr_feature(state,&e,0)==43&&!reloq_dede61_begins_word(state,&e)&&
        (!reloq61_spr_phone_at(state,p->after,&next)||reloq61_spr_feature(state,&next,0)==51||reloq_dede61_begins_word(state,&next));
}
/* The n of a linking -en, as in ziekenhuis: a new syllable follows, but not with d or t, as in zevende. */
static int linking_en(void *state,const struct reloq61_spr_phone *p,unsigned name)
{
    struct reloq61_spr_phone e,next;
    if(name!=22||!prior(state,p,&e)||reloq61_spr_feature(state,&e,0)!=43||!reloq61_spr_phone_at(state,p->after,&next))return 0;
    unsigned after=reloq61_spr_feature(state,&next,0);
    /* An h has no phone of its own here: ziekenhuis shows the vowel, after a syllable boundary. */
    if(after==3||after==4||after==51||reloq_dede61_begins_word(state,&next)||reloq_dede61_begins_word(state,&e))return 0;
    int32_t edge=*EVV_AT(const int32_t *,next.node)&~3;
    delta_vars *v=EVV_AT(delta_vars *,((delta_state *)state)->vars);
    return (*EVV_AT(const int32_t *,edge+(v->fence_base+7)*4)&1)!=0;
}
void reloq61_nl_consonant(void *state,int32_t at,int32_t *length,int16_t *burst)
{
    struct reloq61_spr_phone p;
    if(!reloq61_spr_phone_at(state,at,&p))return;
    unsigned name=reloq61_spr_feature(state,&p,0);
    int32_t was=*length;int release=*burst;
    if(reloq61_nl()) {
        if(name==15) {
            struct reloq61_spr_phone before;
            int initial=reloq_dede61_begins_word(state,&p),vowel=prior(state,&p,&before)&&is_vowel(state,&before);
            *length=10000*(initial?reloq61_nl_knob("NL_RINIT",70):vowel?reloq61_nl_knob("NL_RMID",48):reloq61_nl_knob("NL_RCLUS",55));
        }
        struct reloq61_spr_phone next,left;
        unsigned after=reloq61_spr_phone_at(state,p.after,&next)?reloq61_spr_feature(state,&next,0):0;
        if(name==27&&after>=28&&after<=50&&!(prior(state,&p,&left)&&reloq61_spr_feature(state,&left,0)==34))*length=scaled(*length,"NL_WLEN",50,130);
        /* After p, t and k the engine leaves a w 10 ms of voice: "ik weet" loses it. */
        if(name==27&&after>=28&&after<=50&&prior(state,&p,&left)&&stop(reloq61_spr_feature(state,&left,0))) {
            int32_t least=limited("NL_WAFTER",0,60,0)*10000;
            if(*length<least)*length=least;
        }
        if(name==26&&after>=28&&after<=50&&!reloq_dede61_begins_word(state,&p)&&prior(state,&p,&left)&&!is_vowel(state,&left)&&reloq61_spr_feature(state,&left,0)<=27)
            *length=scaled(*length,"NL_JLEN",40,130); /* -je, -tje */
        /* A short noise after t sounds like d: liedjes must be lietjes. */
        if(name==3&&after==26&&!reloq_dede61_begins_word(state,&next))*burst=(int16_t)limited("NL_TJBURST",5,60,30);
        if(linking_en(state,&p,name))*length=scaled(*length,"NL_ENMLEN",30,100);
        if(final_en(state,&p,name))*length=(int32_t)((int64_t)*length*limited("NL_ENLEN",30,100,75)/100);
        if(name==10)*length=(int32_t)((int64_t)*length*reloq61_nl_knob("NL_ZLEN",105)/100);
        if(name==14)*length=scaled(*length,"NL_GLEN",50,120);
        *length=(int32_t)((int64_t)*length*trial("LEN",name,40,180,100)/100);
    }
    if(getenv("NL_TRACE"))fprintf(stderr,"C %u %d>%d burst %d>%d\n",name,was/10000,*length/10000,release,*burst);
}
/* The ie of -ie-je, as in Belgie (with dots). */
static int ie_je(void *state,const struct reloq61_spr_phone *p,unsigned name)
{
    struct reloq61_spr_phone j,e;
    return name==28&&reloq61_spr_phone_at(state,p->after,&j)&&reloq61_spr_feature(state,&j,0)==26&&!reloq_dede61_begins_word(state,&j)&&
        reloq61_spr_phone_at(state,j.after,&e)&&reloq61_spr_feature(state,&e,0)==43&&!reloq_dede61_begins_word(state,&e);
}
/* The long vowel before -ie+e, as in Italie (with dots): that ending is nearly one syllable, but the engine
 * shortens the vowel as if two followed. */
static int before_ie(void *state,struct reloq61_spr_phone p,unsigned name)
{
    if(name!=28&&name!=30&&name!=33&&name!=35&&name!=37&&name!=39&&name!=41)return 0;
    struct reloq61_spr_phone e;
    for(int i=0;i<4;++i) {
        if(!reloq61_spr_phone_at(state,p.after,&p)||reloq_dede61_begins_word(state,&p))return 0;
        if(!is_vowel(state,&p))continue;
        return i>0&&reloq61_spr_feature(state,&p,0)==28&&reloq61_spr_phone_at(state,p.after,&e)&&!reloq_dede61_begins_word(state,&e)&&
            (reloq61_spr_feature(state,&e,0)==43||ie_je(state,&p,28));
    }
    return 0;
}
void reloq61_nl_vowel(void *state,int32_t at,int32_t *length)
{
    struct reloq61_spr_phone p,next;
    if(!reloq61_spr_phone_at(state,at,&p))return;
    unsigned name=reloq61_spr_feature(state,&p,0),after=0;
    int32_t was=*length;
    if(reloq61_spr_phone_at(state,p.after,&next))after=reloq61_spr_feature(state,&next,0);
    /* Dutch ie, uu and oe are short unless r follows. */
    if(reloq61_nl()&&(name==28||name==35||name==39)&&after!=15&&after!=25&&after!=26&&after!=27)
        /* In Brazilie (with dots) they were chosen by ear at 65. */
        *length=(int32_t)((int64_t)*length*((name==28&&after==43)||before_ie(state,p,name)?65:reloq61_nl_knob("NL_SHORT",56))/100);
    if(reloq61_nl()&&(name==28||name==30||name==39)&&after==25)*length=scaled(*length,"NL_VRLEN",70,130);
    if(reloq61_nl()&&ie_je(state,&p,name))*length=scaled(*length,"NL_IEILEN",80,170);
    if(reloq61_nl()&&before_ie(state,p,name))*length=scaled(*length,"NL_IELEN",100,160);
    if(reloq61_nl()&&in_je(state,&p,name,after))*length=je_after_k(state,&p,name)&&limited("NL_JEKLEN",0,120,80)>=40?(int32_t)((int64_t)*length*limited("NL_JEKLEN",0,120,80)/100):(int32_t)((int64_t)*length*limited("NL_JELEN",40,120,65)/100);
    if(reloq61_nl()&&name==42&&after==26)*length=scaled(*length,"NL_UILEN",70,140);
    if(reloq61_nl()&&name==34&&after==27)*length=scaled(*length,"NL_OULEN",70,140);
    if(reloq61_nl()&&name==41)*length=scaled(*length,"NL_EULEN",70,140);
    if(reloq61_nl()&&name==31&&after==26)*length=scaled(*length,"NL_IJLEN",70,140);
    if(reloq61_nl()&&name==34&&after!=26&&after!=27)*length=scaled(*length,"NL_ALEN",70,140);
    if(reloq61_nl()&&name==43&&after==25) /* -er: room for the r itself */
        *length=(int32_t)((int64_t)*length*reloq61_nl_knob("NL_ERLEN",135)/100);
    if(reloq61_nl())*length=(int32_t)((int64_t)*length*trial("LEN",name,40,180,100)/100);
    if(getenv("NL_TRACE"))fprintf(stderr,"V %u next %u %d>%d\n",name,after,was/10000,*length/10000);
}
/* Dutch p, t and k are unaspirated: the vowel starts almost at once.
 * Lengths are the voice onset times of Lisker and Abramson (1964). */
void reloq61_nl_release(void *state,int32_t at,int16_t *length)
{
    struct reloq61_spr_phone p,next;
    if(!reloq61_spr_phone_at(state,at,&p)||!reloq61_spr_phone_at(state,p.after,&next))return;
    unsigned name=reloq61_spr_feature(state,&p,0),after=reloq61_spr_feature(state,&next,0);
    int was=*length;
    if(reloq61_nl()&&after>=28&&after<=50) {
        int limit=name==1?reloq61_nl_knob("NL_P",10):name==3?reloq61_nl_knob("NL_T",15):
                  name==5?reloq61_nl_knob("NL_K",25):0;
        if(limit&&*length>limit)*length=(int16_t)limit;
    }
    if(reloq61_nl()&&(name==1||name==3||name==5)&&(after==15||after==21||after==22||after==24||after==27))
        *length=(int16_t)scaled(*length,after==27?"NL_WREL":"NL_CLUS",30,130);
    if(reloq61_nl()&&after==15&&(name==2||name==4||name==6)) /* German breath after b, d and g makes "drie" sound like "trie" */
        *length=(int16_t)((int64_t)*length*limited("NL_DREL",20,100,reloq61_nl_mouth()?24:100)/100);
    if(reloq61_nl()&&after==26&&!reloq_dede61_begins_word(state,&next)&&(name==1||name==3||name==5)) /* voiced here, so a long one adds a vowel: koek-e-je */
        *length=(int16_t)scaled(*length,"NL_JREL",15,100);
    if(reloq61_nl()&&after==51&&(name==1||name==3||name==5)) {
        int limit=reloq61_nl_knob("NL_FINAL",25);
        if(*length>limit)*length=(int16_t)limit;
    }
    if(getenv("NL_TRACE"))fprintf(stderr,"R %u next %u %d>%d\n",name,after,was,*length);
}

/* The slide between two phones, in ms: into and out of a w before a vowel, where the w of ou is no consonant, and into p, t and k. */
void reloq61_nl_slide(void *state,int32_t at,int16_t *length)
{
    struct reloq61_spr_phone p,next,left;
    if(!reloq61_nl()||!reloq61_spr_phone_at(state,at,&p)||!reloq61_spr_phone_at(state,p.after,&next))return;
    unsigned name=reloq61_spr_feature(state,&p,0),after=reloq61_spr_feature(state,&next,0);
    if(name==27&&after>=28&&after<=50&&!(prior(state,&p,&left)&&reloq61_spr_feature(state,&left,0)==34))
        *length=(int16_t)scaled(*length,"NL_WGLIDE",40,200);
    else if(after==27&&name>=28&&name<=50&&name!=34)*length=(int16_t)scaled(*length,"NL_WINTO",40,150);
    else if((after==1||after==3||after==5)&&name>=28&&name<=50&&name!=35)*length=(int16_t)scaled(*length,"NL_STOPINTO",30,150);
}

/* f holds start and end targets of F1, F2 and F3, four bytes apart. A
 * negative end target means "none of its own" and is left alone. */
static void target(int16_t *f,int formant,int begin,int end)
{
    f[formant*4]=(int16_t)begin;
    if(f[formant*4+2]>0)f[formant*4+2]=(int16_t)end;
}
static void scale_start(int16_t *f,int formant,const char *name,int least,int most)
{f[formant*4]=(int16_t)scaled(f[formant*4],name,least,most);}
/* For targets that the German formant routine sets itself, after the hook above it. */
int16_t reloq61_nl_scaled(int16_t value,const char *name,int least,int most)
{return reloq61_nl()?(int16_t)scaled(value,name,least,most):value;}
/* A vowel without an end target stays level: its end starts from the start value. */
static void scale_end(int16_t *f,int formant,const char *name,int least,int most)
{
    int percent=limited(name,least,most,chosen(name));
    if(percent==100)return;
    int from=f[formant*4+2]>0?f[formant*4+2]:f[formant*4];
    f[formant*4+2]=(int16_t)(from*percent/100);
}
static void scale_all(int16_t *f,int formant,const char *name,int least,int most)
{
    scale_start(f,formant,name,least,most);
    if(f[formant*4+2]>0)f[formant*4+2]=(int16_t)scaled(f[formant*4+2],name,least,most);
}
/* Strength of the hiss of g/ch and v, added where German corrects f and v. */
int reloq61_nl_hiss(unsigned name)
{return !reloq61_nl()?0:trial("HISS",name,-20,12,0)+(name==14?limited("NL_GHISS",-12,8,-7):name==8?limited("NL_VHISS",-12,8,0):0);}
/* The hiss of s and z through the third to fifth resonance. German s only uses the fifth, which sounds sharp in Dutch. */
int16_t reloq61_nl_noise(unsigned name,int16_t stream,int16_t value)
{
    if(name==9&&stream==24)return (int16_t)limited("NL_S3",0,60,value);
    if(name==9&&stream==25)return (int16_t)limited("NL_S4",0,60,value);
    if(name==9&&stream==26)return (int16_t)limited("NL_S5",0,60,value);
    if(name==10&&stream==24)return (int16_t)limited("NL_Z3",0,60,value);
    return value;
}
static void show(const char *when,unsigned name,const int16_t *f)
{fprintf(stderr,"%s %u F1 %d %d F2 %d %d F3 %d %d\n",when,name,f[0],f[2],f[4],f[6],f[8],f[10]);}
/* NL_RLINK 2: the r keeps its own syllable and rolls before a word that starts with a vowel. Feature 15 is 1 after an h. */
static int rolls_on(void *state,const struct reloq61_spr_phone *r)
{
    struct reloq61_spr_phone p;
    return reloq61_nl_knob("NL_RLINK",2)==2&&reloq61_spr_phone_at(state,r->after,&p)&&is_vowel(state,&p)&&
        reloq_dede61_begins_word(state,&p)&&reloq61_spr_feature(state,&p,15)!=1;
}
/* Trial corrections in percent of the rules above: NL_T31C2P0 is sound 31, context 2, part 0: start of F1; then end of F1, start of F2 and so on.
 * Context: 1 before r, 2 first part of a diphthong, 3 second part of it, 0 elsewhere. */
static void trial_tones(unsigned name,unsigned before,unsigned after,int16_t *f)
{
    static const int eu[]={112,103,97,95,115,109};   /* chosen by ear, blind set 43 A */
    if(!getenv("NL_FIT")&&name!=41)return;
    unsigned context=after==25||(after==15&&name==37)?1:(name==31||name==42)&&after==26?2:name==34&&after==27?2:
        (name==26&&(before==31||before==42))||(name==27&&before==34)?3:0;
    /* The second part of ij and of ui is the same phone, so the first part tells them apart. */
    unsigned key=context==3?before:name;
    for(int k=0;k<6;++k) {
        char knob[24];
        snprintf(knob,sizeof knob,"NL_T%uC%uP%d",key,context,k);
        int own=key==41&&!context&&!reloq61_nl_mouth()?eu[k]:100,percent=getenv("NL_FIT")?limited(knob,50,180,own):own,at=k/2*4+k%2*2;
        if(percent==100||f[at-k%2*2]<=0)continue;
        /* Without an end of its own a tone stays level. */
        int from=k%2&&f[at]<=0?f[at-2]:f[at];
        f[at]=(int16_t)(from*percent/100);
    }
}
/* NL_MOUTH 1, a trial: where the mouth starts and ends in each vowel, by its neighbours and stress, as measured in Dutch speech
 * instead of in German. The second parts of ij, ui and ou have keys of their own. */
int reloq61_nl_mouth(void){return reloq61_nl()&&limited("NL_MOUTH",0,1,0);}
static int beside(unsigned name)
{
    switch(name) {
    case 0: case 51: return 0;
    case 1: case 2: case 7: case 8: case 21: return 1;                       /* lips */
    case 3: case 4: case 9: case 10: case 11: case 12: case 22: return 2;    /* teeth */
    case 5: case 6: case 13: case 14: case 23: return 3;                     /* back of the mouth */
    case 26: case 28: case 29: return 4;
    case 27: case 35: case 37: case 38: return 5;
    }
    return name>=28&&name<=43?6:7;
}
static int mouth(unsigned name,unsigned before,unsigned after,int stressed,int16_t *f)
{
    static const struct {int name;int16_t hz[6],shift[17][6];} sounds[]={
#include "reloq61_dutch_mouth.inc"
    };
    if(name==38) { /* the measured o was the worst of four, a brighter one of our own the best: blind sets 117 C and 119 D */
        scale_all(f,1,"NL_MO2",80,130);
        return 1;
    }
    int second=name==26?(before==31?102:before==42?103:0):name==27&&before==34?104:0;
    int key=second?second:name==31&&after==26?100:name==34&&after==27?101:(int)name;
    for(size_t i=0;i<sizeof sounds/sizeof *sounds;++i) {
        if(sounds[i].name!=key)continue;
        const int16_t *left=sounds[i].shift[second?0:beside(before)],*right=sounds[i].shift[8+beside(after)];
        for(int k=0;k<6;++k) /* the table has the three starts first, f has start and end side by side */
            f[k%3*4+k/3*2]=(int16_t)((int64_t)sounds[i].hz[k]*(1000+left[k])*(1000+right[k])/1000000*(1000+(stressed?sounds[i].shift[16][k]:0))/1000);
        return 1;
    }
    return 0;
}
void reloq61_nl_formants(void *state,int32_t at,int16_t *f,int16_t *hiss)
{
    struct reloq61_spr_phone p,next,before;
    if(!reloq61_spr_phone_at(state,at,&p))return;
    unsigned name=reloq61_spr_feature(state,&p,0),after=0,previous=0;
    if(reloq61_spr_phone_at(state,p.after,&next))after=reloq61_spr_feature(state,&next,0);
    if(prior(state,&p,&before))previous=reloq61_spr_feature(state,&before,0);
    if(getenv("NL_TRACE"))show("F<",name,f);
    if(!reloq61_nl())return;
    if(name==30&&after==25) {
        scale_end(f,1,"NL_EER2END",75,115);scale_start(f,0,"NL_EER1",80,130);scale_start(f,1,"NL_EER2",80,112);
    } else if(name==39&&after==25) {
        scale_end(f,1,"NL_UUR2END",75,115);scale_start(f,0,"NL_UUR1",80,130);scale_start(f,1,"NL_UUR2",80,115);
    } else if(name==28&&after==25) {
        scale_end(f,1,"NL_IER2END",75,112);scale_all(f,0,"NL_IER1",80,140);scale_start(f,1,"NL_IER2",80,112);
    } else if(name==31&&after==26) {
        scale_start(f,0,"NL_IJ1",80,130);scale_start(f,1,"NL_IJ2",80,115);
    } else if(name==42&&after==26) {
        scale_start(f,0,"NL_UI1",80,130);scale_start(f,1,"NL_UI2",80,135);
    } else if(name==26&&previous==42) {
        scale_start(f,0,"NL_UI1END",65,130);scale_start(f,1,"NL_UI2END",80,115);
    } else if(name==34&&after==27) {
        scale_start(f,0,"NL_OU1",70,115);scale_start(f,1,"NL_OU2",80,120);
    } else if(name==27&&previous==34) {
        scale_start(f,0,"NL_OU1END",75,140);scale_start(f,1,"NL_OU2END",80,130);
    } else if(name==27&&after>=28&&after<=50) {
        scale_start(f,1,"NL_W2",90,150);
        /* One low value for every vowel makes wie sound like French oui. */
        if((after>=28&&after<=31)||(after>=39&&after<=41))scale_start(f,1,"NL_W2FRONT",90,200);
        if(after==43)scale_start(f,1,"NL_W2WEAK",90,200);
        scale_start(f,0,"NL_W1",50,120);
    } else if(name==41) {
        scale_end(f,0,"NL_EU1END",65,120);scale_end(f,1,"NL_EU2END",80,130);
        scale_start(f,0,"NL_EU1",80,135);scale_start(f,1,"NL_EU2",80,125);
    } else if(name==30) {
        scale_end(f,0,"NL_EE1END",65,120);scale_end(f,1,"NL_EE2END",85,112);
        scale_start(f,0,"NL_EE1",85,140);scale_start(f,1,"NL_EE2",80,110);
    } else if(name==31) {
        scale_all(f,0,"NL_SE1",80,125);scale_all(f,1,"NL_SE2",80,120);
    } else if(name==29) {
        scale_all(f,0,"NL_SI1",80,130);scale_all(f,1,"NL_SI2",80,115);
    } else if(name==38) {
        scale_all(f,0,"NL_SO1",75,125);scale_all(f,1,"NL_SO2",80,130);
    } else if(name==40) {
        scale_all(f,0,"NL_SU1",80,135);scale_all(f,1,"NL_SU2",80,120);
    } else if(name==14) {
        scale_all(f,1,"NL_G2",75,140);
    } else if(name==24&&(after<28||after>50)) {
        scale_all(f,1,"NL_L2",60,130);
    } else if(name==34&&after!=26&&after!=27) { /* Pols et al. 1973: 679, 1051, 2619 */
        int f2=reloq61_nl_knob("NL_A2",1190); /* lighter than measured, chosen by ear: blind sets 48 B and 49 A */
        target(f,0,reloq61_nl_knob("NL_A1",750),reloq61_nl_knob("NL_A1",750));
        target(f,1,f2,f2+60);
    } else if(name==5&&previous==34) { /* k follows the tongue of a back vowel */
        int most=reloq61_nl_knob("NL_AK",1300);
        if(f[4]>most)f[4]=(int16_t)most;
    } else if(name==5&&after==34) {
        int most=reloq61_nl_knob("NL_KA",1250);
        if(f[4]>most)f[4]=(int16_t)most;
        if(f[6]>most)f[6]=(int16_t)most;
    } else if(name==33) { /* Pols et al. 1973: 795, 1301, 2565 */
        int f2=reloq61_nl_knob("NL_AA2",1320);
        target(f,0,800,800);target(f,1,f2,f2);
    } else if(name==35&&after!=26&&after!=27) { /* Pols et al. 1973: 339, 810, 2323 */
        int f1=reloq61_nl_knob("NL_U1",340),f2=reloq61_nl_knob("NL_U2",810);
        target(f,0,f1,f1);target(f,1,f2,f2);
    } else if(name==37&&after!=26&&after!=27) { /* oo starts at Pols's 487, 911 and closes, except before r */
        int r=after==25||after==15;
        int f1=r?reloq61_nl_knob("NL_OR1",430):reloq61_nl_knob("NL_O1",480);
        int f2=r?reloq61_nl_knob("NL_OR2",810):reloq61_nl_knob("NL_O2",900);
        f[0]=(int16_t)f1;f[4]=(int16_t)f2;
        f[2]=(int16_t)(r?f1:reloq61_nl_knob("NL_O1END",390));f[6]=(int16_t)(r?f2:reloq61_nl_knob("NL_O2END",760));
    } else if(name==15) { /* tongue-tip r before a vowel */
        int f2=after>=35&&after<=38?1200:after>=28&&after<=32?1500:1350;
        target(f,0,420,420);target(f,1,f2,f2);target(f,2,2350,2350);
        *hiss=0;
    } else if(name==25) { /* soft r: the third formant drops towards the second */
        int f3=previous==43?reloq61_nl_knob("NL_ER3",2300):reloq61_nl_knob("NL_R3",2300),f2=previous>=35&&previous<=38?1200:1400,most=1400;
        if(previous!=43&&f2==1400)f2=most=limited("NL_R2",1200,1900,1400);
        target(f,0,480,440);target(f,1,f2,most);target(f,2,f3,f3);
        int drop=rolls_on(state,&p)?0:limited("NL_R3DROP",0,500,300);
        if(drop) { /* stay clear of the second formant */
            int end=f[8]-drop,least=(f[4]>most?f[4]:most)+300;
            if(end<least)end=least;
            if(end<f[8])f[10]=(int16_t)end;
        }
    }
    if(!reloq61_nl_mouth()||!mouth(name,previous,after,reloq_dede61_syllable_stress(state,&p)>0,f)||getenv("NL_FIT"))trial_tones(name,previous,after,f);
    if(getenv("NL_TRACE"))show("F>",name,f);
}
/* A trill is one or two brief tongue contacts that dip the voice. */
struct fall { int value,fade; int32_t half,end; };
static int16_t level(const struct fall *f,int32_t t)
{return (int16_t)(t<=f->half?f->value:f->value-(int)((int64_t)f->fade*(t-f->half)/(f->end-f->half)));}
int reloq61_nl_trill(void *state,int32_t at,int16_t stream,int16_t value,int32_t from,int32_t to,int32_t first,int32_t last)
{
    struct reloq61_spr_phone p;
    if(!reloq61_nl()||!reloq61_spr_phone_at(state,at,&p))return 0;
    struct reloq61_spr_phone next,left;
    unsigned name=reloq61_spr_feature(state,&p,0),after=reloq61_spr_phone_at(state,p.after,&next)?reloq61_spr_feature(state,&next,0):0;
    int softer=value<30?0:name==27&&after>=28&&after<=50&&!(prior(state,&p,&left)&&reloq61_spr_feature(state,&left,0)==34)?limited("NL_WSOFT",-2,15,5):
        name==34&&after!=26&&after!=27?limited("NL_ASOFT",0,8,0):name==8?-limited("NL_VVOICE",-15,8,0):
        in_je(state,&p,name,after)?je_softer(state,&p,name):final_en(state,&p,name)?limited("NL_ENSOFT",0,24,6):
        linking_en(state,&p,name)?limited("NL_ENMSOFT",0,24,6):0;
    if(value>=30)softer-=trial("GAIN",name,-20,12,name==4?12:0);   /* d: chosen by ear, blind set 46 C */
    if(value>0&&value<30&&after==15&&(name==2||name==4||name==6))softer-=limited("NL_DVOICE",value,50,reloq61_nl_mouth()?45:value)-value;   /* voice while the mouth is closed */
    value=(int16_t)(value-softer);
    if(from==to&&from>last&&is_vowel(state,&p)) {
        /* Loudness of vowel and soft r is one line, planned at the vowel; this
         * request is its end. Dip before it, as the tongue comes near. */
        int dip=reloq61_nl_knob("NL_RDIP",0),tap=limited("NL_RTAP",0,24,8),fade=after==25&&value>30?limited("NL_RFADE",0,15,10):0;
        if(after==25&&rolls_on(state,&next)){tap=limited("NL_RLTAP",0,24,14);fade=0;}
        /* The fade starts halfway, so that the vowel itself keeps its strength. */
        const struct fall fall={value,fade,first+(from-first)/2,from};
        int32_t half=fall.half;
        if(after==25&&from-first>=600000&&tap>0&&value>tap+fade) {
            /* Quick contacts, as in the rolling r but lighter. They replace the slow dip. */
            int taps=from-first>=900000?limited("NL_RTAPS",1,2,2):1;
            if(fade&&half<from-taps*350000-50000)reloq61_submit_interval(state,stream,value,half,half);
            for(int i=taps;i>0;--i) {
                int32_t t=from-i*350000;
                reloq61_submit_interval(state,stream,level(&fall,t),t-50000,t);
                reloq61_submit_interval(state,stream,(int16_t)(level(&fall,t+150000)-tap),t+100000,t+200000);
            }
            reloq61_submit_interval(state,stream,level(&fall,from),from-50000,from-40000);
        } else if(after==25&&from-first>=900000&&dip>0&&value>dip+fade) {
            if(fade&&half<from-600000)reloq61_submit_interval(state,stream,value,half,half);
            reloq61_submit_interval(state,stream,level(&fall,from-600000),from-600000,from-590000);
            reloq61_submit_interval(state,stream,(int16_t)(level(&fall,from-335000)-dip),from-420000,from-250000);
            reloq61_submit_interval(state,stream,level(&fall,from-100000),from-100000,from-90000);
        } else if(fade)reloq61_submit_interval(state,stream,value,half,half);
        if(fade) {
            reloq61_submit_interval(state,stream,level(&fall,from),from,to);
            return 1;
        }
    }
    if(softer) {
        reloq61_submit_interval(state,stream,value,from,to);
        return 1;
    }
    if(reloq61_spr_feature(state,&p,0)!=15)return 0;
    if(last-first<200000||from<first||from>=last)return 0;
    if(from!=first)return 1; /* the first request already covered the whole phone */
    int open=reloq61_nl_knob("NL_ROPEN",51),shut=reloq61_nl_knob("NL_RSHUT",40);
    int taps=last-first>=700000?2:1;
    int32_t period=(last-first)/taps;
    for(int i=0;i<taps;i++) {
        int32_t t=first+i*period;
        reloq61_submit_interval(state,stream,(int16_t)open,t,t+period/5);
        reloq61_submit_interval(state,stream,(int16_t)shut,t+period*2/5,t+period*7/10);
        reloq61_submit_interval(state,stream,(int16_t)open,t+period*9/10,t+period-10000);
    }
    return 1;
}

/* Melody. Every pitch target is a percentage of the voice's range at a place in the syllable:
 * 99 is the end of a phrase, 100 and 120 are the peaks of accents, 20 then 0 the end before a comma. */
void reloq61_nl_pitch(void *state,int32_t phrase,int32_t time,int16_t place,int16_t *percent)
{
    static _Thread_local int32_t last_phrase,last_time;
    static _Thread_local int peaks,low;
    if(!reloq61_nl())return;
    /* An interrupted sentence leaves no end target; the clock then starts again. */
    if(phrase!=last_phrase||time<last_time)peaks=low=0;
    last_phrase=phrase;last_time=time;
    int was=*percent;
    if(reloq61_german_is_question(state,phrase)) {
        /* "Komt hij morgen?" dips to 25 on its last accent; from there the same top sounds excited. */
        if(was==25)low=1;
        if(place==99&&was==150)*percent=(int16_t)(low?limited("NL_QLOWEND",100,250,130):limited("NL_QEND",100,250,170));
    } else if(place==99) {
        if(was==0)*percent=(int16_t)limited("NL_COMMAEND",0,200,80);
        else if(was==-35)*percent=(int16_t)limited("NL_FALLEND",-80,0,-42);
        last_phrase=0;
    } else if(was==-20&&place>=70) {
        *percent=(int16_t)limited("NL_FALLMID",-80,0,-28);
    } else if(was==20&&place>=70) {
        *percent=(int16_t)limited("NL_COMMAMID",0,150,40);
    } else if(was==100||was==120) {
        int first=limited("NL_PEAK1",0,220,125),step=limited("NL_PEAKSTEP",0,50,12),least=limited("NL_PEAKMIN",50,150,112);
        if(first) {
            int now=first-step*peaks;
            *percent=(int16_t)(now>least?now:first<least?first:least);
        }
        ++peaks;
    }
    if(getenv("NL_TRACE"))fprintf(stderr,"P place %d %d>%d\n",place,was,*percent);
}

/* The end tone is placed in the last syllable, a silent t or fading r included: "Waar is het?"
 * would rise, and "in Utrecht." fall, after the voice has stopped. Measure up to the end of the voice instead. */
void reloq61_nl_voice_end(void *state,int32_t begin,int32_t *end,int16_t *place,int percent)
{
    int fall=percent<0;
    if(!reloq61_nl()||(*place!=70&&*place!=90&&*place!=99)||!limited(fall?"NL_FALLVOICE":"NL_VOICEEND",0,1,1))return;
    if(!fall)*place=(int16_t)(*place!=99?limited("NL_RISEAT",3,60,10):limited("NL_RISEEND",70,99,80));
    for(int i=0;i<4;++i) {
        int32_t node=vgetsc(state,1,0,*end,2);
        while(node&&(*EVV_AT(const int32_t *,node)&2))node=vgetsc(state,1,0,node,2);
        if(!node)return;
        struct reloq61_spr_phone p={node,EVV_AT(const int32_t *,node)[1]&~3};
        unsigned name=reloq61_spr_feature(state,&p,0);
        int32_t before=*EVV_AT(const int32_t *,node)&~3;
        if((name>20&&name!=25&&name!=51)||!before||before==begin)return;
        *end=before;
    }
}
