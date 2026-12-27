/* Dutch text to phonemes. RELOQ61_NL_STANDALONE builds it without the engine, for score.py. */
#include <stdlib.h>
#include <string.h>
#ifndef RELOQ61_NL_STANDALONE
#include "delta.h" /* malloc and free must be the engine's own */
#endif
#include "reloq61_dutch_text.h"
#include "reloq_inline_tags.h"

/* The engine drops a pronunciation group that is too long and reads its source aloud. */
enum { WORD_LIMIT=60, PHONES=4*WORD_LIMIT, GROUP_LIMIT=96 };
struct output { char *text;size_t length,capacity;int failed; int running; };

static void append(struct output *b,const char *s,size_t n)
{
    if(!n||b->failed)return;
    if(b->length+n+1>b->capacity) {
        size_t cap=2*(b->length+n+1);
        char *p=realloc(b->text,cap);
        if(!p){b->failed=1;return;}
        b->text=p;b->capacity=cap;
    }
    memcpy(b->text+b->length,s,n);b->length+=n;b->text[b->length]=0;
}
static void put(struct output *b,const char *s){append(b,s,strlen(s));}
static int in(int c,const char *s){return c&&strchr(s,c)!=NULL;}
static int starts(const char *w,const char *s){return !strncmp(w,s,strlen(s));}
static int listed(const char *w,size_t n,const char *list)
{
    for(const char *p=list;n&&p&&*p;p=strchr(p,' '),p+=p!=NULL)
        if(*p==*w&&!strncmp(p,w,n)&&(p[n]==' '||!p[n]))return 1;
    return 0;
}
static int lower(int c){return (c>='A'&&c<='Z')||(c>=192&&c<=222&&c!=215)?c+32:c;}
static int letter(int c){c=lower(c);return (c>='a'&&c<='z')||(c>=223&&c<=255&&c!=247);}
static int digit(int c){return c>='0'&&c<='9';}
static int apostrophe(int c){return c=='\''||c==0x92||c==0x91;}
static int space(int c){return c==' '||c=='\t'||c==160;}

/* Spelling after folding: E=\350 (open e), 1=\351 (closed e), 2=\353 3=\357 4=\366 5=\374
 * for vowels that start a new syllable. */
static int fold(int c)
{
    switch(c=lower(c)) {
    case 224:case 225:case 226:case 227:case 228:case 229:return 'a';
    case 231:return 's';
    case 232:case 234:return 'E';
    case 233:return '1';
    case 235:return '2';
    case 236:case 237:case 238:return 'i';
    case 239:return '3';
    case 241:return 'n';
    case 242:case 243:case 244:case 245:return 'o';
    case 246:return '4';
    case 249:case 250:case 251:return 'u';
    case 252:return '5';
    case 253:case 255:return 'y';
    }
    return c;
}
#define VOWEL_LETTERS "aeiouyE12345"
#define VOWELS "aAeEiIoOuyY@QUW"
static int vl(int c){return in(c,VOWEL_LETTERS);}
static int vowel(int c){return in(c,VOWELS);}

static const struct {const char *word,*phones;} words[]={
#include "reloq61_dutch_words.inc"
};
static const char *known(const char *w)
{
    for(size_t i=0;i<sizeof words/sizeof *words;++i)if(words[i].word[0]==*w&&!strcmp(words[i].word,w))return words[i].phones;
    return NULL;
}

struct syllable { int at,schwa,digraph,open,coda; };

/* Letters of one morpheme to phones. '7' and '8' stand for an open and a closed
 * single e, which only become e, E or schwa once the stress is known. */
static int letters(const char *w,char *o,char *wide)
{
    int n=(int)strlen(w),k=0,seen=0;
#define P(c) (wide[k]=0,o[k++]=(c))
#define L(c) (wide[k]=1,o[k++]=(c))
    for(int i=0;i<n;) {
        const char *s=w+i;int c=*s;
        if(vl(c)) {
            int first=!seen;seen=1;
            static const struct {const char *in,*out;} many[]={
                {"eeuw","ew"},{"ieuw","iw"},{"aai","aj"},{"ooi","oj"},{"oei","uj"},{"eau","o"},{"ouw","W"},{"auw","W"},
                {"aa","a"},{"ee","e"},{"oo","o"},{"uu","y"},{"ij","Ej"},{"ei","Ej"},{"ui","Uj"},{"eu","Q"},{"ou","W"},{"au","W"},
                {"oe","u"},{"ie","i"},{"11","e"},{"1e","e"},{"e1","e"}};
            size_t m=0;
            for(;m<sizeof many/sizeof *many&&!starts(s,many[m].in);++m){}
            if(m<sizeof many/sizeof *many&&!(starts(s,"ieu")&&s[3]!='w')) {
                size_t len=strlen(many[m].in);
                for(const char *p=many[m].out;*p;++p)L(*p);
                /* ouwe keeps its w as a glide only in spelling. */
                i+=(int)len;continue;
            }
            if(i&&starts(s,"air")&&(!s[3]||!strcmp(s+3,"e"))){L('E');i+=2;continue;}
            if(starts(s,"ieu")&&s[3]!='w'){P('i');L('Q');i+=3;continue;}   /* serieuze */
            if(c=='u'&&s[1]=='w'){P('y');P('w');i+=2;continue;}
            if(c=='y'&&vl(s[1])&&(!i||vl(w[i-1]))){P('j');++i;continue;}
            int j=i+1;while(j<n&&!vl(w[j]))++j;
            int cons=j-i-1,open;
            const char *t=s+1;
            if(c=='i'&&(!strcmp(t,"sch")||!strcmp(t,"sche")||!strcmp(t,"schs"))){P('i');++i;continue;}
            if(!cons)open=1;
            else if(j==n)open=0;
            else if(cons==1)open=*t!='x';
            else if(cons==2)open=(in(*t,"ptkbdgfvc")&&in(t[1],"rl"))||starts(t,"th")||starts(t,"ph");
            else open=0;
            if(starts(t,"ch"))open=0;
            if(!strcmp(t,"h"))open=1;
            switch(c) {
            case 'a':P(open?'a':'A');break;
            case 'o':case '4':P(open?'o':'O');break;
            case 'u':P(open?'y':'Y');break;
            case '5':P('y');break;
            case 'i':case 'y':case '3':P(open?'i':'I');break;
            case 'E':P('E');break;
            case '1':L('e');break;
            default:
                if(!cons&&j==n&&!first)P('@');
                else P(open?'7':'8');
            }
            ++i;continue;
        }
        /* consonants */
        if(starts(s,"sch")&&i&&(!s[3]||(w[i-1]=='i'&&!strcmp(s+3,"e")))){P('s');i+=3;continue;}   /* technisch, medische */
        /* Native spelling has z here, so a single s is borrowed and voiced: muziek, president. */
        if(c=='s'&&k&&!wide[k-1]&&vl(w[i-1])&&vl(s[1])){P('z');++i;continue;}
        if(!strcmp(s,"ciaal")||!strcmp(s,"cieel")||!strcmp(s,"ciale")||!strcmp(s,"ci\353le")||!strcmp(s,"ci2le")){P('S');i+=2;if(*(w+i)=='2'){L('e');++i;}continue;}
        if(starts(s,"schr")){P('s');P('x');i+=3;continue;}
        if(starts(s,"sch")){P('s');P('x');i+=3;continue;}
        if(starts(s,"ch")){P('x');i+=2;continue;}
        /* professioneel, chocola */
        if(starts(s,"tion")&&vl(s[4])&&i){P('S');i+=2;continue;}
        if(starts(s,"ssion")&&vl(s[5])){P('S');i+=3;continue;}
        if(!i&&starts(s,"ch")&&in(s[2],"aiou")&&!starts(s,"cha4")&&!starts(s,"chao")&&!starts(s,"chor")&&!starts(s,"chol")){P('S');i+=2;continue;}
        /* huishouden, mishandeld: two sounds; not fashion or bishop */
        /* heengaan, wijngaard: ng is one sound only after a short vowel; bingo, mango have both */
        if(i>1&&starts(s,"ng")&&((in(w[i-1],"aeou")&&w[i-1]==w[i-2])||starts(w+i-2,"ij")||starts(w+i-2,"ie")||starts(w+i-2,"oe"))){P('n');++i;continue;}
        if(i>1&&starts(s,"ng")&&in(s[2],"ao")&&!s[3]){P('G');P('g');i+=2;continue;}
        if(i&&starts(s,"sh")&&(starts(s+1,"hou")||starts(s+1,"han")||starts(s+1,"hof")||starts(s+1,"hel")||starts(s+1,"herk")||starts(s+1,"heren")||starts(s+1,"hui")||starts(s+1,"haar")||starts(s+1,"hal")||starts(s+1,"hart")||starts(s+1,"hond")||starts(s+1,"hulp")||starts(s+1,"hoog"))){P('s');++i;continue;}
        if(starts(s,"sh")){P('S');i+=2;continue;}
        if(c=='h'&&i&&vl(w[i-1])&&!s[1]){++i;continue;}
        if(starts(s,"sj")){P('S');i+=2;continue;}
        if(starts(s,"ng")&&!in(s[2],"rl")){P('G');i+=2;continue;}
        if(c=='n'&&in(s[1],"kxq")){P('G');++i;continue;}
        if(starts(s,"th")){P('t');i+=2;continue;}
        if(starts(s,"ph")){P('f');i+=2;continue;}
        if(starts(s,"qu")){P('k');P('w');i+=2;continue;}
        if(starts(s,"tie")&&i&&!s[3+(s[3]=='s')]&&!in(w[i-1],"s")) {
            if(!in(w[i-1],"kcp"))P('t');
            P('s');++i;continue;
        }
        if(starts(s,"ti2")&&i){P('t');P('s');++i;continue;}   /* Kroati\353 */
        if(starts(s,"wr")){P('v');++i;continue;}
        if(c=='c'){P(in(s[1],"eiy12")?'s':'k');i+=1+(s[1]=='k'||(s[1]=='c'&&!in(s[2],"ei")));continue;}
        if(c=='x'){P('k');P('s');++i;continue;}
        if(c=='g'||c=='q'){P(c=='g'?'x':'k');++i;continue;}
        if(in(c,"bdfhjklmnprstvwz"))P(c);
        if(c==223)P('s');
        ++i;
    }
#undef P
#undef L
    o[k]=0;
    return k;
}

static int unvoice(int c){return c=='b'?'p':c=='d'?'t':c=='v'?'f':c=='z'?'s':c;}
static int voice(int c){return c=='p'?'b':c=='t'?'d':c=='f'?'v':c=='s'?'z':c=='k'?'g':c;}

static int ending(const char *w,const char *s){size_t n=strlen(w),m=strlen(s);return n>m&&!strcmp(w+n-m,s);}
/* w[0..n) ends in a native -er: kinder(en), verander(en), luister(en). */
static int native_er(const char *w,size_t n)
{
    static const char list[]="achter ijzer over rover ander kinder luister wijder nader verander herinner inner wonder zonder vorder lever hinder zeker beter meester fluister schilder gader ouder broeder dochter zuster hamer kamer nummer letter cijfer offer eier lieder blader volker goeder kalver lammer runder rader honder tover tover zuiver donder slinger vinger honger opper kikker koester bewonder luider duister minder ginder binder moeder vader water winter zomer polder schouder ladder modder adder ader ijver oever klever dapper wapper stotter schitter huiver klapper kleder beender raker maker zwanger jammer hunker flikker lekker wakker akker slenter klungel plunder roder veer teer zweer beer keer leer peer heer meer pleister knuister klooster rooster ouster ankers anker plaster bibber rammer timmer hommer sluimer mijmer schemer weiger knipper haper ketter";
    for(size_t i=0;i+3<=n;++i)if(listed(w+i,n-i,list))return 1;
    /* spijker, peuter, dobber: one long sound or a double consonant before the -er, and nothing before that */
    size_t v=strcspn(w,VOWEL_LETTERS);
    if(n>v+3&&!vl(w[n-3])) {
        const char *t=w+v;size_t left=n-2-v;
        if(left==3&&t[2]!='n'&&(starts(t,"eu")||starts(t,"ui")||starts(t,"ij"))&&!starts(w,"neu"))return 1;
        if(left==3&&!vl(t[1])&&t[1]==t[2]&&in(t[1],"bdgkt")&&!starts(w,"flat"))return 1;
    }
    return 0;
}
/* One morpheme, with stress. Dutch counts from the right; schwa never carries it. */
static void morpheme(const char *w,char *out)
{
    char o[PHONES],wide[PHONES];
    struct syllable y[WORD_LIMIT];
    int n=letters(w,o,wide),count=0;
    for(int i=0;i<n;++i)if(vowel(o[i])||o[i]=='7'||o[i]=='8') {
        int coda=0,j=i+1;
        while(j<n&&!vowel(o[j])&&o[j]!='7'&&o[j]!='8'){++j;++coda;}
        if(count<WORD_LIMIT)y[count++]=(struct syllable){i,o[i]=='@',wide[i],j<n&&coda<2,j==n?coda:0};
    }
    int full=0;
    for(int i=0;i<count;++i)if(!y[i].schwa)++full;
    /* Borrowed verbs in -eren carry their stress there: proberen, but luisteren. */
    int verb=-1;size_t len=strlen(w);
    static const char *const verbs[]={"eren","erend","erende","ering","eringen","2ren",NULL};
    for(int i=0;verbs[i];++i) {
        size_t m=strlen(verbs[i]);
        int back=i<2||i==3||i==5?2:3;
        if(len>m+1&&!strcmp(w+len-m,verbs[i])&&count>back&&(i==5||!native_er(w,len-m+2)))verb=count-back;
    }
    /* Endings with schwa: -en -er -el -em and what follows them. */
    /* studenten, momenten, but not gemeenten or groenten */
    int student=ending(w,"enten")&&!vl(w[len-6]);
    /* dames, excuses; in lerares and prinses the ending is stressed */
    int plural=ending(w,"es")&&!ending(w,"ares")&&!ending(w,"eres")&&!ending(w,"esses")&&!listed(w,len,"adres succes proces congres progres expres abces absces reces recces cipres exces acces prinses barones moeras delicates bordes cypres kompres compres noblesse voogdes gravinnes les hertogines stewardes");
    /* wisselende: both e's before the last are weak, but not in legende or verdelende */
    int participle=ending(w,"ende")&&!ending(w,"benemende")&&!listed(w,len,"legende ellende")&&
        !(count==4&&(!strncmp(w,"be",2)||!strncmp(w,"ver",3)||!strncmp(w,"ont",3)||!strncmp(w,"her",3)));
    for(int i=count-1;i>0&&full>1;--i) {
        if(y[i].schwa)continue;
        if(i==verb||(student&&i==count-2))break;
        const char *t=o+y[i].at;
        if(*t=='8'&&plural&&i==count-1&&!strcmp(t+1,"s"))y[i].schwa=1;
        else if(*t=='8'&&!(t[1]=='m'&&strstr(w,"stem"))&&(listed(t+1,strlen(t+1),"n r l m rst rst@ ld lt@ ld@ ns rs ls ms nd nt@ rt lt mt md md@ md@n rd rst lst nst nts rts")||
           (i<count-1&&in(t[1],"rln"))))y[i].schwa=1;
        else if(*t=='7'&&((i==count-1-(count>1&&y[count-1].schwa)&&!ending(w,"onele")&&!ending(w,"inele")&&!ending(w,"inelen"))||(participle&&i==count-3))&&in(t[1],"rlnm"))y[i].schwa=1;
        else if(*t=='I'&&(!strcmp(t+1,"x")||!strcmp(t+1,"xst")||!strcmp(t+1,"xst@")||!strcmp(t+1,"xs")||!strcmp(t+1,"xd")||!strcmp(t+1,"xd@")||!strcmp(t+1,"xd@n")||ending(w,"igt")||ending(w,"igden")))y[i].schwa=1;
        else if(*t=='i'&&(!strcmp(t+1,"x@")||!strcmp(t+1,"x@r")||!strcmp(t+1,"x8r")||!strcmp(t+1,"x8n")||!strcmp(t+1,"xIG")||!strcmp(t+1,"xIG8n")||(!y[i].digraph&&(ending(w,"igend")||ending(w,"igende"))&&i==count-2-(participle!=0))))y[i].schwa=1;
        else break;
        --full;
    }
    int stress=-1,last=-1,plain=1,glide=0;
    for(int i=0;i<count;++i)if(!y[i].schwa){last=i;}
    if(last>=0) {
        int a[WORD_LIMIT],m=0;
        for(int i=0;i<count;++i)if(!y[i].schwa)a[m++]=i;
        /* -ing never carries the stress: melding, meldingen */
        if(m>1&&!strncmp(o+y[last].at,"IG",2)&&(ending(w,"ing")||ending(w,"ings")||ending(w,"ingen"))){
            --m;last=a[m-1];
            while(verb<0&&m>1&&((o[y[last].at]=='7'&&in(o[y[last].at+1],"lrn"))||!strncmp(o+y[last].at,"ixIG",4))){y[last].schwa=1;--m;last=a[m-1];}   /* koppeling, uitnodiging */
        }
        for(int i=0;i<m-1;++i)if(y[a[i]].digraph)plain=0;
        const struct syllable *z=&y[last];
        int final=last==count-1;
        if(m==1)stress=last;
        else if(!plain)stress=a[0];
        else if(!final)stress=last;
        else if((z->digraph&&z->coda)||z->coda>1)stress=last;
        else if(z->coda)stress=m>2&&y[a[m-2]].open?a[m-3]:a[m-2];
        else stress=o[z->at]=='i'&&z->at&&(in(o[z->at-1],"xr")||(m>2&&in(o[z->at-1],"fm")))?last:a[m-2];
        if(z->coda&&final&&o[z->at]=='8'&&!strcmp(o+z->at+1,"s"))stress=last;
        if(m>1&&final&&!z->digraph&&(ending(w,"et")||ending(w,"at")||ending(w,"ot")||ending(w,"on")||ending(w,"in")||ending(w,"ek")))stress=last;
        if(m>1&&(ending(w,"erij")||ending(w,"iek")||ending(w,"ieke")||ending(w,"ieken")))stress=last;
        if(m>1&&(ending(w,"ator")||ending(w,"ators")))stress=a[m-2];
        /* paraplu, menu, individu; most others are not like this: accu, sudoku */
        static const char *const last_u[]={"paraplu","menu","individu","residu","continu","discontinu","parvenu","revu","vendu","ambigu","tiramisu","dejavu","fiadu",NULL};
        for(int i=0;m>1&&last_u[i];++i) {
            size_t k=strlen(last_u[i]);
            if(!strncmp(w,last_u[i],k)&&(len==k||listed(w+k,len-k,"s ut tje tjes utje utjes")))stress=last;
        }
        if(m>1&&ending(w,"ties")&&z->at&&in(o[z->at-1],"s"))stress=a[m-2];
        if(m>1&&final&&(!strcmp(o+z->at,"ar")||!strcmp(o+z->at,"ars"))&&z->digraph)stress=a[0];
        else if(m>2&&stress==a[m-2]&&vowel(o[y[stress].at+1]))stress=a[m-3];
        if(m>1&&len>5&&(!strcmp(w+len-3,"age")||!strcmp(w+len-4,"ages"))){stress=a[m-1];o[y[stress].at]='a';o[y[stress].at+1]='Z';}
        if(m>1&&(ending(w,"1")||ending(w,"1s")))stress=last;   /* caf\351 */
        if(m>1&&(ending(w,"isch")||ending(w,"ische")))stress=a[m-2];   /* biologisch, medische */
        if(m>2&&(ending(w,"ica")||ending(w,"ica's")))stress=a[m-3];   /* harmonica */
        if(verb>=0)stress=verb;
        /* Itali\353, bacteri\353n, Australi\353r: just before the i */
        if(count>2&&(ending(w,"i2")||ending(w,"i2n")||ending(w,"i2s")||ending(w,"i2r")||ending(w,"i2rs"))){stress=count-3;y[stress].schwa=0;glide=!getenv("NL_IEJ")||atoi(getenv("NL_IEJ"));}
    }
    for(int i=0;i<count;++i) {
        char *t=o+y[i].at;
        if(y[i].schwa)*t='@';
        else if(*t=='8')*t=i>0&&i!=stress&&in(t[1],"rl")?'@':'E';
        else if(*t=='7')*t=i!=stress&&i>0&&!vowel(t[1])?'@':'e';
    }
    int k=0;
    for(int i=0,s=0;i<n;++i) {
        int c=o[i];
        if(s<count&&y[s].at==i){if(s==stress)out[k++]='\'';++s;}
        out[k++]=(char)c;
        if(glide&&i==y[count-2].at)out[k++]='j';   /* Itali-j\353 */
    }
    out[k]=0;
}

/* Join two analysed parts. With stress 1 the left part keeps the main stress,
 * with 2 the right part, and the other one is reduced to secondary. */
static void join(char *out,const char *a,const char *b,int stress)
{
    char t[2*PHONES];int k=0;
    for(;*a&&k<PHONES;++a)t[k++]=*a=='\''&&stress==2?',':*a;
    t[k++]='|';
    for(;*b&&k<2*PHONES-2;++b)t[k++]=*b=='\''&&stress==1?',':*b;
    t[k]=0;t[PHONES-1]=0;strcpy(out,t);
}

static int has_vowel(const char *w){for(;*w;++w)if(vl(*w))return 1;return 0;}
static int onset(const char *w)
{
    size_t n=strcspn(w,VOWEL_LETTERS);
    return w[n]&&(n<2||listed(w,n,"bl br ch cl cr dr dw fl fr gl gn gr kl kn kr kw ph pl pr ps qu sch schr sj sl sm sn sp spl spr st str th tj tr ts tw vl vr wr zw sc sk"));
}
/* A full vowel somewhere, not only the e of an ending. */
static int full(const char *w)
{
    static const char endings[]="e en er el em es ens ers els ere eren ene elen";
    if((starts(w,"ge")||starts(w,"be")||starts(w,"ver"))&&w[2+(*w=='v')]&&!vl(w[2+(*w=='v')])&&full(w+2+(*w=='v')))return onset(w);
    const char *v=strpbrk(w,VOWEL_LETTERS);
    if(!v||!onset(w))return 0;
return *v!='e'||in(v[1],"eiu")||!listed(v,strlen(v),endings);
}

/* Borrowed words keep in-, op-, af- as part of the stem: informatie, natuur. */
static int foreign(const char *w)
{
    static const char *const begin[]={"natu","nati","nami","indone","nazi","naar","inter","indu","indi","infor","insec","inspe","insti","instr","intel","inten","opera","opti","afri","afgha","omeg","omel","onli","ink","inca","inno","inves","info","inner",NULL};
    for(int i=0;begin[i];++i)if(starts(w,begin[i]))return 1;
    size_t n=strlen(w);
    return n>5&&(!strcmp(w+n-3,"tie")||!strcmp(w+n-4,"ties"));
}
static const char stems[]=
#include "reloq61_dutch_stems.inc"
;
/* Length of a listed stem that is all of w, allowing for its inflection. */
static int stem(const char *w,size_t n)
{
    char t[WORD_LIMIT+1];
    if(n<2||n>=WORD_LIMIT)return 0;
    if(listed(w,n,stems))return 1;
    if(n>3&&w[n-1]=='s'&&listed(w,n-1,stems))return 1;
    size_t cut=n>4&&!strncmp(w+n-2,"en",2)?2:n>4&&w[n-1]=='e'?1:n>4&&w[n-1]=='n'&&w[n-2]=='r'?0:0;
    if(!cut)return 0;
    n-=cut;
    if(listed(w,n,stems))return 1;
    if(n<2||vl(w[n-1]))return 0;
    memcpy(t,w,n);
    if(w[n-1]==w[n-2])return listed(t,n-1,stems);
    t[n-1]=(char)unvoice(t[n-1]);if(t[n-1]=='t')t[n-1]='d';
    if(listed(t,n,stems))return 1;
    if(n>2&&vl(w[n-2])&&!vl(w[n-3])) {   /* bomen, straten, brieven */
        t[n]=t[n-1];t[n-1]=t[n-2];return listed(t,n+1,stems);
    }
    return 0;
}
/* pis-pot-vis-pis: nothing but listed words of three letters or more. Returns where the last one starts. */
static size_t all_stems(const char *w,size_t n)
{
    for(size_t i=3;i+3<=n;++i)if(stem(w+i,n-i)&&(stem(w,i)||all_stems(w,i)))return i;
    return 0;
}
/* A left part may also carry a linking s or en: stadsdeel, boekenkast. */
static size_t compound(const char *w,size_t n)
{
    for(size_t i=2;i+2<=n;++i)if(stem(w+i,n-i)) {
        char t[WORD_LIMIT+1];
        memcpy(t,w,i);t[i]=0;
        if(stem(w,i)||(i>2&&known(t)&&strchr(known(t),'\'')))return i;
    }
    size_t last=all_stems(w,n);
    if(last)return last;
    /* A noun with a linking en, before any word: hondenhok, kippensoep. */
    for(size_t i=5;i+3<=n;++i)
        if(!strncmp(w+i-2,"en",2)&&!listed(w,i,stems)&&!listed(w,i,"talen legen valen weten kopen paten poten")&&stem(w,i)&&full(w+i)&&!vl(w[i])&&!listed(w+i,n-i,"dom schap schappen heid heden loos loze baar bare ste sten"))return i;
    for(size_t i=3;i+3<=n;++i)if(stem(w+i,n-i)&&onset(w)) {
        /* Short or inflected endings only look like words: wan-delen. */
        if(n-i<(listed(w+i,n-i,stems)?i>3&&n-i==3&&!listed(w+i,3,"dag man vak bed tas zak bad bak bus hal mes net")?4:3+(i==3):7))continue;
        char t[WORD_LIMIT+1];
        memcpy(t,w,i);t[i]=0;
        /* Unknown left part: it must end like a word. */
        if(has_vowel(t)&&!vl(w[i-1])&&!(vl(w[i-2])&&!vl(w[i-3])&&in(w[i-1],"bdvz")&&i<4)&&!in(w[i-1],"vzc")&&strcmp(t+i-2,"ch"))return i;
        if(has_vowel(t)&&!strcmp(t+i-2,"ch"))return i;
    }
    return 0;
}

/* Verbs with only e and schwa, which full() cannot tell from an ending. */
static const char bare[]="keren leren nemen geven lezen delen spreken steken breken eten weten treden heffen weren sterven scheren smeren teren zweren zenden wenden";

static const char *const units[]={"nul","een","twee","drie","vier","vijf","zes","zeven","acht","negen","tien","elf","twaalf","dertien","veertien","vijftien","zestien","zeventien","achttien","negentien"};
static const char *const tens[]={"","","twintig","dertig","veertig","vijftig","zestig","zeventig","tachtig","negentig"};

/* 1 to 9 with 20 to 90: the stress is on the tens, and the vowel of "en" is weak. */
static void tens_and_units(char *out,unsigned ones,unsigned ten,int ordinal)
{
    *out=0;
    if(ones){strcpy(out,ones==1?"\351\351n":units[ones]);strcat(out,"|'n|");}
    strcat(out,tens[ten]);if(ordinal)strcat(out,"ste");
}
static int written_number(const char *w,char *out)
{
    for(unsigned ones=1;ones<10;++ones) {
        const char *t=units[ones];size_t m=strlen(t);
        if(ones==1&&starts(w,"11n"))t="11n";
        if(!starts(w,t)||(strncmp(w+m,"en",2)&&strncmp(w+m,"2n",2)))continue;
        for(unsigned ten=2;ten<10;++ten) {
            size_t k=strlen(tens[ten]);
            if(!starts(w+m+2,tens[ten])||(w[m+2+k]&&strcmp(w+m+2+k,"ste")))continue;
            tens_and_units(out,ones,ten,w[m+2+k]!=0);return 1;
        }
    }
    return 0;
}

static void analyse(const char *w,char *out,int depth)
{
    char a[PHONES],b[PHONES],part[WORD_LIMIT+1];
    const char *entry=known(w);
    size_t n=strlen(w);
    if(entry) {
        /* A function word inside a compound is a full word: eenheid, uitgang. */
        if(depth&&*w!='\''&&!strchr(entry,'\''))entry=strcmp(w,"een")?entry:"'en";
        *out='\'';strcpy(out+(depth&&*w!='\''&&!strchr(entry,'\'')),entry);return;
    }
    if(written_number(w,part)){analyse(part,out,depth);return;}
    if(n>9&&(ending(w,"honderd")||ending(w,"duizend"))) {   /* zevenhonderd */
        memcpy(part,w,n-7);part[n-7]=0;
        if(written_number(part,a)||listed(part,n-7,"twee drie vier vijf zes zeven acht negen tien elf twaalf dertien veertien vijftien zestien zeventien achttien negentien twintig dertig veertig vijftig zestig zeventig tachtig negentig")) {
            analyse(part,a,depth+1);analyse(w+n-7,b,depth+1);join(out,a,b,1);return;
        }
    }
    for(const char *big=w;depth<6&&(big=strpbrk(big,"hd"));++big)   /* tweehonderdvierentwintig */
        if((starts(big,"honderd")||starts(big,"duizend"))&&big[7]&&(written_number(big+7,part)||listed(big+7,strlen(big+7),"een twee drie vier vijf zes zeven acht negen tien elf twaalf dertien veertien vijftien zestien zeventien achttien negentien twintig dertig veertig vijftig zestig zeventig tachtig negentig"))) {
            memcpy(part,w,(size_t)(big+7-w));part[big+7-w]=0;
            analyse(part,a,depth+1);analyse(big+7,b,depth+1);join(out,a,b,2);return;
        }
    /* Inflected exceptions: elkaars, signalen are looked up without their ending. */
    for(size_t m=1;m<3&&n>m+2;++m) {
        const char *tail=m==2?"en":w[n-1]=='s'?"s":"e";
        if(strcmp(w+n-m,tail))continue;
        memcpy(part,w,n-m);part[n-m]=0;
        entry=known(part);
        if(!entry||!strchr(entry,'\'')||(*tail=='e'&&!vl(part[n-m-1])&&vl(part[n-m-2])&&!vl(part[n-m-3]))||(m==1&&*tail=='s'&&in(w[n-2],"sxz"))||(*tail=='e'&&vowel(entry[strlen(entry)-1])))continue;
        strcpy(out,entry);
        size_t k=strlen(out);
        if(*tail=='e'&&w[n-m-1]=='d')out[k-1]='d';
        strcat(out,m==2?"@n":*tail=='s'?"s":"@");return;
    }
    static const char *const degree[]={"er","ere","ste",NULL};
    for(int i=0;degree[i];++i) {   /* belangrijker, belangrijkste */
        size_t m=strlen(degree[i]);
        if(n<m+5||!ending(w,degree[i]))continue;
        memcpy(part,w,n-m);part[n-m]=0;entry=known(part);
        if(!entry||!strchr(entry,'\'')||!in(part[n-m-1],"gk"))continue;
        strcpy(out,entry);strcat(out,i==2?"st@":i?"@r@":"@r");return;
    }
    /* het regent, hij opende: not like student */
    static const char *const past[]={"t","d","de","den",NULL};
    for(int i=0;past[i];++i) {
        size_t m=strlen(past[i]);
        if(n>m+3&&ending(w,past[i])&&listed(w,n-m,"regen zegen teken reken open adem wapen effen loochen oefen wasem bliksem")) {
            memcpy(part,w,n-m);part[n-m]=0;analyse(part,out,depth+1);
            strcat(out,i<2?"t":i==2?"d@":"d@n");return;
        }
    }
    if(n>8&&ending(w,"heid")) {
        memcpy(part,w,n-4);part[n-4]=0;
        if(known(part)){analyse(part,a,depth+1);join(out,a,"h'Ejt",1);return;}
    }
    const char *bar=strchr(w,'|');
    if(bar) {
        memcpy(part,w,(size_t)(bar-w));part[bar-w]=0;
        analyse(part,a,depth+1);analyse(bar+1,b,depth+1);
        join(out,a,b,strchr(b,'\'')?2:1);return;
    }
    if(depth<6) {
        static const char *const stressed[]={"bijeen","achter","binnen","boven","buiten","tegen","samen","terug","tussen","neer","mede","aan","uit","voor","door","over","onder","bij","weg","mee","toe","af","op","om","in","na","on",NULL};
        static const struct {const char *in,*out;} weak[]={{"ver","v@r"},{"ont","Ont"},{"her","hEr"},{"be","b@"},{"ge","x@"},{NULL,NULL}};
        static const char *const tails[]={"tien","schapper","schappers","heid","heden","schap","schappen","loos","loze","baar","bare","zaam","zame","achtig","achtige",NULL};
        /* waarom, erin, daarvan: the second half has the stress */
        static const char *const pro[]={"er","daar","hier","waar","achter",NULL};
        for(int i=0;pro[i];++i) {
            size_t m=strlen(pro[i]);
            if(starts(w,pro[i])&&listed(w+m,n-m,"aan achter af beneden bij binnen boven buiten door heen in langs mee na naar naartoe naast om onder op over tegen toe tussen uit van vandaan voor vooruit")) {
                analyse(w+m,b,depth+1);if(!strchr(b,'\'')){memmove(b+1,b,strlen(b)+1);*b='\'';}
                join(out,i?(i==1?"dar":i==2?"hir":i==3?"war":"Axt@r"):"@r",b,2);
                char *cut=strchr(out,'|');memmove(cut,cut+1,strlen(cut));
                return;
            }
        }
        static const char *const inner[]={"overleef","overlev","overleed","overled","overlijd","overtuig","overkoepel","overschat","overlap","overkap","overbelicht","overcompens","overreag","overtred","overhoop","onderscheid","onderstut","ondertunnel","ondervoed","aaneen","aanschouw","overschrijd","overschreed","overschred","overdenk","overhaast","overbrug","overspoel","overspan","overrompel","overstem","overstelp","overschaduw","overdonder","overstijg","overmeester","overmand","overnacht","overpeinz","overvleugel","overwinter","overweldig","ondermijn","ondervang","onderstreep","onderstrep","ondergraaf","ondergrav","ondergaan","ondergeschikt","onderdruk","ondergaa","doorboor","doorbor","doorgrond","doorkruis","omgeven","omgeef","omgev","omklem","omschrijf","omschrijv","omschrev","omvat","omzeil","omlijst","omcirkel","aanbid","aanvaard","overwin","overwon","overwog","overweeg","overweg","overheers","overdrij","overdre","overtref","overtroff","overkom","overkwam","overlaat","overhandig","overval","ondervind","ondervond","onderneem","ondernem","ondernom","ondersteun","onderbre","onderbrak","onderhandel","onderzoeken","onderzocht","onderteken","onderschat","onderwijzen","ondervra","voorkom","voorspel","voorzie","doorzoek","doorsta","achtervolg","achterhaal","omarm","omsingel","omring","omhels","voldoen","voldoe","volgens",NULL};
        for(int i=0;stressed[i];++i) {
            size_t m=strlen(stressed[i]);int second=1;
            if(starts(w,stressed[i])&&n>m+2&&(full(w+m)||listed(w+m,n-m,bare))&&((m>2&&strcmp(stressed[i],"weg"))||!vl(w[m])||(!strcmp(stressed[i],"on")&&(starts(w+m,"over")||starts(w+m,"op")||starts(w+m,"om")||starts(w+m,"af")||starts(w+m,"aa")||starts(w+m,"uit")||starts(w+m,"even")||starts(w+m,"eer")||starts(w+m,"ein")||starts(w+m,"echt"))))&&!(m==2&&foreign(w))&&!starts(w,"toets")&&!starts(w,"bijen")&&!(starts(w,"ont")&&!vl(w[3]))) {
                for(int q=0;inner[q];++q)if(starts(w,inner[q]))second=2;
                /* aanwezig, onschuldig, afhankelijk: just before the ending */
                if(ending(w,"ig")||ending(w,"ige")||ending(w,"lijk")||ending(w,"lijke")||ending(w,"baar")||ending(w,"bare"))second=2;
                /* onbekend, onverwacht, but ongeduld */
                if(!strcmp(stressed[i],"on")&&(starts(w+m,"be")||starts(w+m,"ge")||starts(w+m,"ver"))&&(ending(w,"d")||ending(w,"t")||ending(w,"de")||ending(w,"te"))&&!starts(w,"ongeduld")&&!starts(w,"onverstand")&&!starts(w,"ongedierte"))second=2;
                const char *p=known(stressed[i]);
                if(p){strcpy(a,p);if(!strchr(a,'\'')){memmove(a+1,a,strlen(a)+1);*a='\'';}}
                else morpheme(stressed[i],a);
                analyse(w+m,b,depth+1);join(out,a,b,second);return;
            }
        }
        for(int i=0;weak[i].in;++i) {
            size_t m=strlen(weak[i].in);
            if(starts(w,weak[i].in)&&n>m+1&&(full(w+m)||listed(w+m,n-m,bare))&&!(m==3&&starts(w,"hers")&&w[4]=='e')&&!(m==2&&in(w[m],"eiu"))) {
                strcpy(part,w+m);
                /* be\353indigen, ge\357nteresseerd: the dots only separate the prefix */
                if(*part=='2')*part='e';else if(*part=='3')*part='i';
                analyse(part,b,depth+1);join(out,weak[i].out,b,2);return;
            }
        }
        for(int i=0;tails[i];++i) {
            size_t m=strlen(tails[i]);
            if(n>m+2&&!strcmp(w+n-m,tails[i])) {
                memcpy(part,w,n-m);part[n-m]=0;
                if(!has_vowel(part))continue;
                analyse(part,a,depth+1);morpheme(tails[i],b);join(out,a,b,1);return;
            }
        }
        static const char *const lijk[]={"lijk","lijke","lijks","lijker","lijkse","lijkst","lijkste","lijken","lijking","lijkingen",NULL};
        for(int i=0;lijk[i];++i) {
            size_t m=strlen(lijk[i]);
            if(n>m+2&&!strcmp(w+n-m,lijk[i])) {
                memcpy(part,w,n-m);part[n-m]=0;
                if(!has_vowel(part)||!strcmp(part,"ge")||(lijk[i][4]=='i'&&ending(part,"ge")))continue;
                analyse(part,a,depth+1);
                strcpy(b,"l@k");
                if(lijk[i][4])strcat(b,lijk[i][4]=='i'?(lijk[i][7]?"IG@n":"IG"):lijk[i][4]=='s'?(lijk[i][5]=='e'?"s@":lijk[i][5]?(lijk[i][6]?"st@":"st"):"s"):lijk[i][5]=='r'?"@r":lijk[i][5]=='n'?"@n":"@");
                join(out,a,b,1);return;
            }
        }
        /* spelletje, dingetje, bloemetje; not pakketje */
        for(size_t m=4;m<6;++m) {
            if(n<m+4||strcmp(w+n-m,m==4?"etje":"etjes")||listed(w,n,"pakketje pakketjes buffetje buffetjes balletje palletje palletjes"))continue;
            int x=w[n-m-1],y=w[n-m-2],twice=x==y&&!vl(x);
            if(!twice&&!(x=='g'&&y=='n')&&!(!vl(x)&&vl(y)&&vl(w[n-m-3])))break;
            memcpy(part,w,n-m-(size_t)twice);part[n-m-(size_t)twice]=0;
            analyse(part,a,depth+1);join(out,a,m==4?"@tj@":"@tj@s",1);
            char *cut=strrchr(out,'|');memmove(cut,cut+1,strlen(cut));   /* spe-l@-tj@, not spel-@-tj@ */
            return;
        }
        static const char *const je[]={"tje","tjes","pje","pjes","kje","kjes","je","jes",NULL};
        for(int i=0;je[i];++i) {
            size_t m=strlen(je[i]);
            if(n>m+1&&!strcmp(w+n-m,je[i])) {
                memcpy(part,w,n-m);part[n-m]=0;
                if(!has_vowel(part))continue;
                /* boompje, but kop-je; stoeltje, but dut-je */
                char x=part[n-m-1],y=n-m>1?part[n-m-2]:0;
                if((*je[i]=='p'&&x!='m')||(*je[i]=='k'&&x!='n')||(*je[i]=='t'&&vl(x)&&!vl(y)))continue;
                analyse(part,a,depth+1);
                size_t end=strlen(a);
                if(m<4&&je[i][0]=='j'&&end&&a[end-1]=='s'){a[end-1]='S';strcpy(out,a);strcat(out,m==2?"@":"@s");return;}   /* huisje */
                b[0]=0;if(m>3||(m==3&&je[i][0]!='j')){b[0]=je[i][0];b[1]=0;}
                strcat(b,je[i][m-1]=='s'?"j@s":"j@");
                join(out,a,b,1);return;
            }
        }
        /* Nouns that start a compound, before any word: hersenschade, bijenzwerm. */
        static const char *const first[]={"hersen","toets","snel","tabel","braille","blader","systeem","regel","commando","document","lettertype","toetsenbord","spraak","scherm","alinea","symbool","radio","media","video","heren","bloed","brood","vast","los","vrij","rond","recht","bloot","schoon","kwijt","zoek","cookie","klanten","batterij","gegevens","virus","proef","netwerk","contact","browser","wachtwoord","gebruikers","feedback","laptop","internet","beveiligings","facebook","youtube","google","software","computer","standaard","status","account","telefoon","tekst","focus","menu","data","taal","start","thuis","koppeling","keuze","webshop","hoofd","water","winter","wapen","zomer","zonne","bijen","school","kinder","wereld","kerst","familie","klimaat","vakantie","internet","energie","natuur","milieu","drugs","super","kanker","jeugd","hand","land","zelf","wind","zand","deur","vuur","brand","slaap","apen","gas","open","stil","dicht","voort","hoog",NULL};
        for(int i=0;first[i];++i) {
            size_t m=strlen(first[i]);
            if(!starts(w,first[i])||n<m+3||vl(w[m])||w[m]==w[m-1]||starts(w,"gast")||starts(w,"hoogte")||!full(w+m))continue;
            strcpy(part,first[i]);analyse(part,a,depth+1);analyse(w+m,b,depth+1);
            if(!strcmp(part,"hersen"))strcpy(a,"h'Ers@n");
            join(out,a,b,(ending(w,"ig")&&!ending(w,"tuig"))||ending(w,"ige")||ending(w,"lijk")||ending(w,"lijke")||
                /* zelfgemaakt, zelfbewust */
                (starts(w,"zelf")&&(starts(w+m,"ge")||starts(w+m,"be")||starts(w+m,"ver")||starts(w+m,"vol"))&&(ending(w,"d")||ending(w,"t")||ending(w,"de")||ending(w,"te")||ending(w,"aan")))?2:1);return;
        }
        size_t cut=compound(w,n);
        /* werkloosheids|cijfer, regerings|leider, productie|lijn */
        static const char *const link[]={"heids","iteits","ings","atie","ctie","ntie","itie","utie",NULL};
        for(int i=0;!cut&&link[i];++i)for(const char *t=w;(t=strstr(t,link[i]));++t) {
            size_t m=(size_t)(t-w),k=m+strlen(link[i]);
            memcpy(part,w,m);part[m]=0;
            if(m>1&&has_vowel(part)&&n>k+2&&(i<3||!vl(w[k]))&&!(w[k]=='k'&&!vl(w[k+1])&&!in(w[k+1],"lr"))&&full(w+k)){cut=k;break;}
        }
        if(cut) {
            memcpy(part,w,cut);part[cut]=0;
            analyse(part,a,depth+1);analyse(w+cut,b,depth+1);join(out,a,b,1);return;
        }
    }
    morpheme(w,out);
}

/* Voicing across the whole word, then syllables, then SPR. */
static int legal(const char *s,int n)
{
    if(n<2)return *s!='G';
    return listed(s,(size_t)n,"bl br dr dw fl fr xl xr xn kl kn kr kw pl pr sl sm sn sp spl spr st str sx sxr tr ts tw tj vl vr zw sk skr pj kj nj sj Sr dZ");
}
static void finish(const char *in_phones,char *o)
{
    int k=0;char t[PHONES];
    for(const char *p=in_phones;*p&&k<PHONES-1;++p)t[k++]=*p;
    t[k]=0;
#define NEXT(i,j) int j=(i)+1;while(in(t[j],"|',"))++j
    /* final devoicing, also before a boundary or a voiceless consonant */
    for(int i=k-1;i>=0;--i) {
        if(!in(t[i],"bdvz"))continue;
        NEXT(i,j);
        int edge=!t[j]||t[i+1]=='|';
        if(edge||(in(t[j],"ptkfsxS")))t[i]=(char)unvoice(t[i]);
    }
    for(int i=0;t[i];++i) {
        if(!in(t[i],"ptkfsx"))continue;
        NEXT(i,j);
        /* op|bouwen keeps its p; voiced, the two would merge */
        if(in(t[j],"bd")){if(t[i+1]=='|'&&t[i]!='k'&&!(t[i]=='p'&&t[j]=='b'))t[i]=(char)voice(t[i]);}
        else if(in(t[j],"vz"))t[j]=(char)unvoice(t[j]);
    }
    /* double consonants, also across a boundary */
    int m=0;
    for(int i=0;t[i];++i) {
        NEXT(i,j);
        if(!in(t[i],"|',")&&!vowel(t[i])&&t[i]==t[j]&&t[i]!='j'){if(t[i+1]=='|'){t[i+1]=t[i+1];}continue;}
        o[m++]=t[i];
    }
    o[m]=0;
#undef NEXT
}
static void emit(struct output *b,const char *p)
{
    char c[PHONES],mark[PHONES],edge[PHONES];int n=0,stress='0',cut=0;
    for(;*p&&n<PHONES-1;++p) {
        if(*p=='\'')stress='1';
        else if(*p==',')stress='2';
        else if(*p=='|')cut=1;
        else {mark[n]='0';edge[n]=(char)cut;cut=0;if(vowel(*p)){mark[n]=(char)stress;stress='0';}c[n++]=*p;}
    }
    if(!n)return;
    size_t begin=b->length;
    put(b,"`[");
    int from=0;
    while(from<n) {
        int v=from;while(v<n&&!vowel(c[v]))++v;
        int end=n,w=v+1;
        while(w<n&&!vowel(c[w]))++w;
        if(w<n) {
            int s=v+1;
            for(int i=v+1;i<=w;++i)if(edge[i]){s=i;goto cutdone;}
            while(s<w&&!legal(c+s,w-s))++s;
            /* A short vowel closes its syllable. */
            if(s==v+1&&s<w&&w-s>1&&in(c[v],"AEIOY"))++s;
cutdone:    end=s;
        }
        char syllable[3*PHONES];size_t k=0;
        syllable[k++]='.';syllable[k++]=v<n?mark[v]:'0';
        for(int i=from;i<end;++i) {
            int x=c[i];
            const char *q=x=='Q'?"'oe'":x=='U'?"'OE'":x=='W'?"'aw'":NULL;
            if(q){memcpy(syllable+k,q,4);k+=4;}
            else syllable[k++]=(char)x;
        }
        if(b->length-begin+k+1>GROUP_LIMIT){put(b,"] `[");begin=b->length-2;}
        append(b,syllable,k);
        from=end;
    }
    put(b,"]");
}

static const char *const names[]={"'a","b'e","s'e","d'e","'e","'Ef","x'e","h'a","'i","j'e","k'a","'El","'Em","'En","'o","p'e","k'y","'Er","'Es","t'e","'y","v'e","w'e","'Iks","'Ej","z'Et"};
static void say(struct output *b,const char *w,int alone)
{
    char p[PHONES],o[PHONES];
    if(b->length&&!space(b->text[b->length-1])&&b->text[b->length-1]==']')put(b," ");
    analyse(w,p,0);
    if(alone&&!strchr(p,'\'')&&*w!='\'') {   /* a function word read by itself */
        const char *q=!strcmp(w,"het")?"h'Et":!strcmp(w,"een")?"'en":NULL;
        if(q)strcpy(p,q);else {memmove(p+1,p,strlen(p)+1);*p='\'';}
    }
    finish(p,o);
    /* komt ze: s and f after a t, but not in digits, which must stay clear. "ik zoek" keeps its z: a full s sounds German, chosen by ear in blind set 99 A */
    size_t n=b->length;
    if(b->running&&n>2&&b->text[n-1]==' '&&b->text[n-2]==']'&&b->text[n-3]=='t'&&in(*o,"vz"))*o=(char)unvoice(*o);
    emit(b,o);
}
static void unit(struct output *b,unsigned n,int ordinal)
{
    char w[24];
    if(!ordinal){if(n==1)emit(b,"'en");else say(b,units[n],0);return;}
    if(n==1)strcpy(w,"eerste");else if(n==3)strcpy(w,"derde");
    else {strcpy(w,units[n]);strcat(w,n==8?"ste":"de");}
    say(b,w,0);
}
static void cardinal(struct output *b,unsigned long long v,int ordinal)
{
    static const struct {unsigned long long size;const char *name;} big[]={{1000000000000ULL,"biljoen"},{1000000000ULL,"miljard"},{1000000ULL,"miljoen"}};
    char w[40];
    for(int i=0;i<3;++i)if(v>=big[i].size) {
        cardinal(b,v/big[i].size,0);put(b," ");v%=big[i].size;
        strcpy(w,big[i].name);if(!v&&ordinal)strcat(w,"|ste");
        say(b,w,0);
        if(!v)return;
        put(b," ");
    }
    /* 1984 is negentienhonderd vierentachtig, 2024 tweeduizend vierentwintig. */
    if(v>=1000&&!(v>=1100&&v<2000&&v/100%10)) {
        if(v>=2000){cardinal(b,v/1000,0);put(b," ");}
        v%=1000;say(b,!v&&ordinal?"duizendste":"duizend",0);if(!v)return;put(b," ");
    }
    if(v>=100) {
        if(v>=200){cardinal(b,v/100,0);put(b," ");}
        v%=100;say(b,!v&&ordinal?"honderdste":"honderd",0);if(!v)return;put(b," ");
    }
    if(v<20){unit(b,(unsigned)v,ordinal);return;}
    tens_and_units(w,(unsigned)(v%10),(unsigned)(v/10),ordinal);
    say(b,w,0);
}
static int hour_word(const unsigned char *s)
{
    while(space(*s))++s;
    return lower(s[0])=='u'&&lower(s[1])=='u'&&lower(s[2])=='r'&&!letter(s[3]);
}
static int hour_minutes(const unsigned char *s)   /* length of 9.00 or 17.30 */
{
    size_t n=digit(s[0])&&digit(s[1])?2:1;
    return digit(s[0])&&(n==1||s[0]<'3')&&s[n]=='.'&&s[n+1]<'6'&&digit(s[n+1])&&digit(s[n+2])&&!digit(s[n+3])?(int)n+3:0;
}
/* Decimals have a comma, so 9.30 after om, van or tot and in 9.00-17.30 is a time. */
static int dotted_time(const unsigned char *s,size_t at,size_t i)
{
    if(!hour_minutes(s)||(s[i+3]=='.'&&digit(s[i+4])))return 0;
    if(s[i+3]=='-'&&hour_minutes(s+i+4))return 1;
    if(at>4&&s[-1]=='-'&&digit(s[-2])&&digit(s[-3])&&s[-4]=='.')return 1;
    char w[8];size_t k=at,n=0;const unsigned char *text=s-at;
    while(k&&space(text[k-1]))--k;
    size_t end=k;while(k&&letter(text[k-1]))--k;
    if(end==at||end-k>5)return 0;
    for(;k<end;++k)w[n++]=(char)lower(text[k]);
    return n&&listed(w,n,"om van tot vanaf rond");
}
/* 1.250.000, but neither 192.168.178.1 nor 192.168.100.200 */
static int thousands(const unsigned char *s)
{
    int groups=1,small=1;size_t i=0;
    for(;;++groups) {
        size_t from=i;unsigned v=0;
        while(digit(s[i])&&i-from<4)v=10*v+(unsigned)(s[i++]-'0');
        if(i-from>3||(groups>1&&i-from!=3))return 0;
        small&=v<256;
        if(s[i]!='.'||!digit(s[i+1]))return groups>1&&!(groups==4&&small);
        ++i;
    }
}
/* at: place of s in the text, for what stands before it */
static size_t number(struct output *b,const unsigned char *s,int money,size_t at)
{
    size_t i=0,count=0;unsigned long long v=0;
    int zero=s[0]=='0'&&digit(s[1]);
    int grouped=!(at>1&&s[-1]=='.'&&digit(s[-2]))&&thousands(s);
    while(digit(s[i])||(grouped&&s[i]=='.'&&count&&digit(s[i+1])&&digit(s[i+2])&&digit(s[i+3]))) {
        if(digit(s[i])){if(count<16)v=10*v+(unsigned)(s[i]-'0');++count;}
        ++i;
    }
    if(count<3&&(s[i]==':'||s[i]=='.')&&s[i+1]<'6'&&digit(s[i+1])&&digit(s[i+2])&&!digit(s[i+3])&&s[i+3]!=':'&&(s[i]==':'||hour_word(s+i+3)||dotted_time(s,at,i))) {
        unsigned minutes=(unsigned)(10*(s[i+1]-'0')+s[i+2]-'0');
        cardinal(b,v,0);put(b," ");say(b,"uur",0);
        if(minutes){put(b," ");cardinal(b,minutes,0);}
        i+=3;
        /* 14:30 uur says uur once */
        size_t j=i;while(space(s[j]))++j;
        return hour_word(s+j)?j+3:i;
    }
    if(zero||count>(grouped||money?15:7)) {   /* order and customer numbers */
        for(size_t j=0;j<i;++j)if(digit(s[j])){if(j)put(b," ");unit(b,(unsigned)(s[j]-'0'),0);}
        return i;
    }
    size_t e=s[i]=='e'?1:!strncmp((const char *)s+i,"ste",3)?3:!strncmp((const char *)s+i,"de",2)?2:0;
    if(e&&v&&!letter(s[i+e])){cardinal(b,v,1);return i+e;}
    cardinal(b,v,0);
    if(money){put(b," ");say(b,"euro",0);}
    if(s[i]==','&&digit(s[i+1])) {
        if(!money){put(b," ");say(b,"komma",0);}
        size_t j=++i;while(digit(s[j]))++j;
        unsigned cents=(unsigned)(10*(s[i]-'0')+(digit(s[i+1])?s[i+1]-'0':0));
        if(j-i==2&&(s[i]!='0'||money)){if(cents){put(b," ");cardinal(b,cents,0);}}
        else for(;i<j;++i){put(b," ");unit(b,(unsigned)(s[i]-'0'),0);}
        i=j;
    }
    return i;
}
static const struct {const char *key,*text;} abbreviations[]={
    {"d.w.z.","dat wil zeggen"},{"o.a.","onder andere"},{"m.a.w.","met andere woorden"},{"i.v.m.","in verband met"},{"i.p.v.","in plaats van"},
    {"t.o.v.","ten opzichte van"},{"a.u.b.","alstublieft"},{"n.v.t.","niet van toepassing"},{"z.o.z.","zie ommezijde"},{"t/m","tot en met"},{"mvg","met vriendelijke groet"},{"p.p.","per persoon"},{"en/of","en of"},{"d.d.","de dato"},{"p/w","per week"},{"p/m","per maand"},{"e.a.","en anderen"},{"t.n.v.","ten name van"},{"z.g.a.n.","zo goed als nieuw"},{"t.e.a.b.","tegen elk aannemelijk bod"},{"afd.","afdeling"},{"art.","artikel"},
    {"dhr.","de heer"},{"mevr.","mevrouw"},{"mw.","mevrouw"},{"bijv.","bijvoorbeeld"},{"bv.","bijvoorbeeld"},{"enz.","enzovoort"},{"etc.","etcetera"},
    {"nr.","nummer"},{"blz.","bladzijde"},{"tel.","telefoon"},{"ca.","circa"},{"dr.","dokter"},{"prof.","professor"},{"incl.","inclusief"},{"excl.","exclusief"},{"max.","maximaal"},{"min.","minimaal"},{"m.b.t.","met betrekking tot"},{"t.a.v.","ten aanzien van"},{"z.s.m.","zo snel mogelijk"},{"o.l.v.","onder leiding van"},{"e.d.","en dergelijke"},{"a.s.","aanstaande"},{"jl.","jongstleden"},
    {"mr.","meester"},{"drs.","doctorandus"},{"ir.","ingenieur"},{"ing.","ingenieur"},{"vs.","versus"},{"st.","sint"},{"zgn.","zogenaamd"},{"resp.","respectievelijk"},{"i.o.","in opdracht"},{"t.z.t.","te zijner tijd"},{"b.v.","bijvoorbeeld"},{"evt.","eventueel"},{"m.n.","met name"},
    {"km/u","kilometer per uur"},{"km/h","kilometer per uur"}};
static void say_words(struct output *b,const char *t)
{
    char w[WORD_LIMIT+1];
    while(*t) {
        size_t m=strcspn(t," ");
        memcpy(w,t,m);w[m]=0;b->running=1;say(b,w,0);b->running=0;t+=m;if(*t){put(b," ");++t;}
    }
}
static size_t abbreviation(struct output *b,const unsigned char *s)
{
    for(size_t i=0;i<sizeof abbreviations/sizeof *abbreviations;++i) {
        const char *k=abbreviations[i].key;size_t n=0;
        while(k[n]&&lower(s[n])==k[n])++n;
        if(k[n]||letter(s[n])||digit(s[n]))continue;
        say_words(b,abbreviations[i].text);
        /* The last dot may also end the sentence. */
        if(k[n-1]=='.') {
            size_t j=n;while(space(s[j]))++j;
            if(!s[j]||s[j]=='\n'||s[j]=='\r')return n-1;
        }
        return n;
    }
    return 0;
}
static void spell(struct output *b,int c)
{
    c=lower(c);
    if(digit(c)){unit(b,(unsigned)(c-'0'),0);return;}
    int f=fold(c);
    f=f=='E'||f=='1'||f=='2'?'e':f=='3'?'i':f=='4'?'o':f=='5'?'u':f;
    if(f>='a'&&f<='z')emit(b,names[f-'a']);
}
/* tv, sms, NVDA: one word with the stress on the last letter; cd's and pc'tje keep their ending */
static void initials(struct output *b,const char *w)
{
    static const char *const endings[][2]={{"'s","s"},{"'en","@n"},{"'er","@r"},{"'ers","@rs"},{"'je","j@"},{"'jes","j@s"},{"'tje","tj@"},{"'tjes","tj@s"}};
    char p[PHONES];int k=0;size_t n=strlen(w),e=0;const char *tail=strchr(w,'\'');
    if(tail){while(e<8&&strcmp(tail,endings[e][0]))++e;if(e<8)n=(size_t)(tail-w);else tail=NULL;}
    for(size_t i=0;i<n;++i) {
        int f=fold((unsigned char)w[i]);
        if(f<'a'||f>'z')continue;
        for(const char *q=names[f-'a'];*q&&k<PHONES-8;++q)p[k++]=*q=='\''&&i+1<n?',':*q;
        if(i+1<n)p[k++]='|';
    }
    p[k]=0;
    if(tail)strcat(p,endings[e][1]);
    if(b->length&&b->text[b->length-1]==']')put(b," ");
    emit(b,p);
}
/* Dutch names for every symbol that the engine would otherwise read in German. */
static const char *symbol(int c)
{
    static const struct {int sign;const char *name;} signs[]={
        {'%',"procent"},{128,"euro"},{'&',"en"},{'+',"plus"},{'=',"is"},{'@',"apenstaartje"},{'#',"hekje"},{'$',"dollar"},{'*',"sterretje"},
        {'/',"slash"},{'\\',"backslash"},{'<',"kleiner dan"},{'>',"groter dan"},{'^',"dakje"},{'_',"laag streepje"},{'|',"verticale streep"},{'~',"tilde"},
        {0xa2,"cent"},{0xa3,"pond"},{0xa5,"yen"},{0xa7,"paragraaf"},{0xa9,"copyright"},{0xae,"geregistreerd"},{0xb0,"graden"},{0xb1,"plusminus"},
        {0xb2,"kwadraat"},{0xb3,"tot de derde"},{0xb5,"micro"},{0xbc,"een kwart"},{0xbd,"een half"},{0xbe,"drie kwart"},{0xd7,"keer"},{0xf7,"gedeeld door"},
        {0x89,"promille"},{0x98,"tilde"},{0xa4,"valutateken"},{0xa6,"verticale streep"},{0xa8,"trema"},{0xac,"niet"},{0xb6,"alinea"},{0xb9,"tot de eerste"}};
    for(size_t i=0;i<sizeof signs/sizeof *signs;++i)if(signs[i].sign==c)return signs[i].name;
    return NULL;
}
/* A unit directly after a number: 5 km, 3kg, 20 m2. Returns its length. */
static size_t measure(struct output *b,const unsigned char *s,size_t at)
{
    static const struct {const char *key,*text;} units_after[]={
        {"km\262","vierkante kilometer"},{"km2","vierkante kilometer"},{"m\262","vierkante meter"},{"m2","vierkante meter"},{"m\263","kubieke meter"},{"m3","kubieke meter"},
        {"cm\262","vierkante centimeter"},{"cm2","vierkante centimeter"},{"cm\263","kubieke centimeter"},{"cm3","kubieke centimeter"},
        {"km","kilometer"},{"m","meter"},{"cm","centimeter"},{"mm","millimeter"},{"kg","kilo"},{"g","gram"},{"gr","gram"},{"mg","milligram"},
        {"l","liter"},{"dl","deciliter"},{"cl","centiliter"},{"ml","milliliter"},{"kWh","kilowatt uur"},{"kW","kilowatt"},{"W","watt"},{"V","volt"},
        {"Hz","hertz"},{"kHz","kilohertz"},{"MHz","megahertz"},{"GHz","gigahertz"},{"kB","kilobyte"},{"KB","kilobyte"},{"MB","megabyte"},{"GB","gigabyte"},{"TB","terabyte"},
        {"Mb","megabit"},{"Gb","gigabit"},{"Mbps","megabit per seconde"},{"Gbps","gigabit per seconde"},{"Mbit","megabit"},{"ms","milliseconden"},
        {"jan","januari"},{"feb","februari"},{"mrt","maart"},{"apr","april"},{"aug","augustus"},{"sep","september"},{"sept","september"},{"okt","oktober"},{"nov","november"},{"dec","december"},{"u","uur"},{"min","minuten"},{"sec","seconden"},{"\260C","graden celsius"},{"\260F","graden fahrenheit"}};
    if(!at||!(digit(s[at-1])||(at>1&&space(s[at-1])&&(digit(s[at-2])||(s[at-2]>=0xbc&&s[at-2]<=0xbe)))))return 0;
    for(size_t i=0;i<sizeof units_after/sizeof *units_after;++i) {
        size_t n=strlen(units_after[i].key);
        int next=strncmp((const char *)s+at,units_after[i].key,n)?'a':s[at+n];
        if(letter(next)||digit(next)||apostrophe(next)||next=='/'||next==0xb2||next==0xb3)continue;
        size_t d=at-(size_t)!digit(s[at-1]);
        int one=s[d-1]=='1'&&(d==1||!(digit(s[d-2])||in(s[d-2],".,")));
        const char *text=units_after[i].text;
        say_words(b,one&&!strcmp(text,"minuten")?"minuut":one&&!strcmp(text,"seconden")?"seconde":text);
        /* 23 dec. t/m: the dot ends the short form, not the sentence */
        const unsigned char *dot=s+at+n;
        if(!listed(units_after[i].key,n,"jan feb mrt apr aug sep sept okt nov dec"))return n;
        return n+(dot[0]=='.'&&dot[1]==' '&&((letter(dot[2])&&dot[2]==lower(dot[2]))||digit(dot[2])));
    }
    return 0;
}
/* 24-12-2026, 24/12/2026 and 2026-12-24. Returns the length. */
static size_t date(struct output *b,const unsigned char *s)
{
    static const char *const months[]={"januari","februari","maart","april","mei","juni","juli","augustus","september","oktober","november","december"};
    unsigned part[3];size_t size[3],i=0;int mark=0;
    for(int k=0;k<3;++k) {
        size_t from=i;part[k]=0;
        while(digit(s[i])&&i-from<5)part[k]=10*part[k]+(unsigned)(s[i++]-'0');
        size[k]=i-from;
        if(!size[k]||(k<2&&!in(s[i],"-/"))||(k==1&&s[i]!=mark))return 0;
        if(k<2)mark=s[i++];
    }
    int iso=size[0]==4&&mark=='-';
    unsigned day=part[iso?2:0],year=part[iso?0:2];
    if(size[iso?0:2]!=4||size[iso?2:0]>2||size[1]>2||!day||day>31||!part[1]||part[1]>12||digit(s[i])||letter(s[i])||(in(s[i],"-/")&&digit(s[i+1])))return 0;
    cardinal(b,day,0);put(b," ");say(b,months[part[1]-1],0);put(b," ");cardinal(b,year,0);
    return i;
}
/* The second half of a telephone number: 020-1234567. */
static size_t subscriber(struct output *b,const unsigned char *s,size_t at)
{
    size_t n=0,i=at;
    while(digit(s[at+n]))++n;
    if(n<6||n>8||!at||!in(s[at-1],"- "))return 0;
    for(--i;i&&digit(s[i-1]);--i){}
    if(i>1&&s[i-1]==' '&&at-1-i==1) {   /* +31 6 12345678 */
        size_t k=i-1;while(k&&digit(s[k-1]))--k;
        if(k&&s[k-1]=='+'){for(k=0;k<n;++k){if(k)put(b," ");unit(b,(unsigned)(s[at+k]-'0'),0);}return n;}
    }
    if(s[i]!='0'||at-1-i<2||at-1-i>4||(i&&(letter(s[i-1])||in(s[i-1],".,:-/"))))return 0;
    for(size_t k=0;k<n;++k){if(k)put(b," ");unit(b,(unsigned)(s[at+k]-'0'),0);}
    return n;
}

/* Is s[from..to) the last word of a clause without any stressed word, as in
 * "Is dat van hem?" or a single word? Then it must carry the stress itself. */
static int only_function_words(const unsigned char *s,size_t from,size_t to)
{
    size_t i=from;
    while(i&&!in(s[i-1],".!?;:,\n"))--i;
    for(;s[i]&&!in(s[i],".!?;:,\n");) {
        char w[WORD_LIMIT+1];int n=0;
        if(digit(s[i])||s[i]==128)return 0;
        if(!letter(s[i])){++i;continue;}
        if(i>=to)return 0;
        for(;(letter(s[i])||apostrophe(s[i]))&&n<WORD_LIMIT;++i)w[n++]=(char)(apostrophe(s[i])?'\'':lower(s[i]));
        w[n]=0;
        const char *p=known(w);
        if(!p||strchr(p,'\''))return 0;
    }
    return 1;
}

/* Is the part before s[end] a question with a question word and more: waar woon je, met wie ga je?
 * These fall at the end, unlike yes/no questions and short ones: hoe heet je? */
static int question_word(const unsigned char *s,size_t end)
{
    const char *knob=getenv("NL_WHFALL");
    if(knob&&!atoi(knob))return 0;
    size_t i=end;
    while(i&&!in(s[i-1],".,!?;:\n"))--i;
    for(int words=0;words<3;++words) {
        char w[16];size_t k=0;
        while(i<end&&!letter(s[i]))++i;
        while(i<end&&letter(s[i])){if(k<sizeof w-1)w[k++]=(char)lower(s[i]);++i;}
        if(!k)return 0;
        if(listed(w,k,"wie wat waar waarom waarvoor waarmee waarin waarop waarvan waaraan waarheen waardoor waarover waarnaar waaruit waarbij waartoe hoe hoeveel hoelang hoezo wanneer welk welke wiens")) {
            for(int after=0;;++after) {
                while(i<end&&!letter(s[i])&&!digit(s[i]))++i;
                if(i==end)return 0;
                for(k=0;i<end&&(letter(s[i])||digit(s[i]));++i)if(k<sizeof w-1)w[k++]=(char)lower(s[i]);
                if(after&&!listed(w,k,"je jij u ik hij ie ze zij we wij het t er dat dit"))return 1;
            }
        }
        if(!listed(w,k,"en maar dus want van in op met voor aan bij tot om uit over naar sinds door vanaf"))return 0;
    }
    return 0;
}
/* A final r rolls into a word that starts with a vowel: "later is" becomes la-te-ris.
 * Only spaces may stand between them, so there is no link across a pause. */
static void link_r(char *o,size_t *at,size_t n)
{
    char *g=o;
    while((g=strstr(g,"r] "))) {
        char *next=g+2,*start=g;
        while(*next==' ')++next;
        while(start>o&&*start!='[')--start;
        /* The letter R stays whole on both sides. */
        if(strncmp(next,"`[.",3)||!next[3]||!in(next[4],VOWELS "'")||!strncmp(start,"[.1Er]",6)||!strncmp(next,"`[.1Er]",7)||strcspn(next,"]")>=GROUP_LIMIT){++g;continue;}
        size_t r=(size_t)(g-o),v=(size_t)(next+4-o);
        memmove(g,g+1,v-r-1);o[v-1]='r';
        /* shortcut: rescans the whole map per link, index the map if long texts get slow */
        for(size_t i=0;i<=n;++i)if(at[i]>r&&at[i]<v)--at[i];
        g=o+v;
    }
}

/* What a sign means between or before figures and in addresses, NULL if it says nothing. */
static const char *sign(const unsigned char *s,size_t i)
{
    int before=i?s[i-1]:' ',next=s[i+1];
    if(s[i]=='.') {   /* 2.7.0, nos.nl, rapport.docx; not "goed.Dan" or a.s. */
        if(digit(before)&&digit(next))return "punt";
        return i>1&&(letter(before)||digit(before))&&(letter(s[i-2])||digit(s[i-2]))&&(letter(next)||digit(next))&&next==lower(next)&&(letter(s[i+2])||digit(s[i+2]))?"punt":NULL;
    }
    if(s[i]=='-'&&digit(before)&&digit(next)) {   /* 10-12 uur, 19:00-21:30 */
        size_t j=i+1,k=i;
        if(i>3&&strspn((const char *)s+i-4,"0123456789")==4&&(i==4||!digit(s[i-5]))&&strspn((const char *)s+j,"0123456789")==4&&in(s[i-4],"12")&&strncmp((const char *)s+i-4,(const char *)s+j,4)<0)return "tot";   /* 2024-2025 */
        if(hour_minutes(s+j)&&i>4&&s[i-3]=='.')return "tot";
        while(digit(s[j])||(in(s[j],":.")&&digit(s[j+1])))++j;
        while(k&&(digit(s[k-1])||s[k-1]==':'))--k;
        return j-i<7&&i-k<6&&(hour_word(s+j)||(i-k>3&&s[i-3]==':'&&s[j-3]==':'))?"tot":NULL;
    }
    if(s[i]=='-'&&(space(before)||before=='(')&&(digit(next)||(next==128&&digit(s[i+2])))) {
        while(i&&space(s[i-1]))--i;
        return i&&digit(s[i-1])?NULL:"min";
    }
    if(s[i]=='x') {
        size_t j=i+1;
        if(digit(before))return !letter(next)&&(before!='0'||(i>1&&digit(s[i-2])))?"keer":NULL;   /* 3x3, 2x per dag, not 0x10 */
        if(!space(before)||!space(next))return NULL;   /* Windows 10 x64 */
        while(i&&space(s[i-1]))--i;
        while(space(s[j]))++j;
        return i&&digit(s[i-1])&&(digit(s[j])||s[j]==128)?"keer":NULL;
    }
    return NULL;
}

/* Willem III is de derde, Wereldoorlog II is twee, anything else (IV-infuus) stays spelled. Returns 1 for the ordinal, 2 for the cardinal. */
static int roman(const unsigned char *s,size_t from,size_t to,unsigned *value)
{
    static const char *const numerals[]={"I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII","XIII","XIV","XV","XVI","XVII","XVIII","XIX","XX","XXI","XXII","XXIII"};
    char w[16];size_t i=from,k=0,n=0;
    if(i<2||s[i-1]!=' '||s[to]=='-'||(to-from==1&&s[to]=='.'&&s[to+1]==' '&&letter(s[to+2])))return 0;
    while(k<sizeof numerals/sizeof *numerals&&(strlen(numerals[k])!=to-from||strncmp((const char *)s+from,numerals[k],to-from)))++k;
    if(k==sizeof numerals/sizeof *numerals)return 0;
    *value=(unsigned)k+1;
    for(--i;i&&letter(s[i-1]);--i){}
    if(from-1-i>=sizeof w)return 0;
    for(;i<from-1;++i)w[n++]=(char)lower(s[i]);
    if(listed(w,n,"willem lodewijk karel filips philips frederik hendrik jacobus johannes paulus pius benedictus leo gregorius clemens innocentius urbanus alexander peter nicolaas george edward richard charles elizabeth elisabeth napoleon otto ramses catharina boudewijn albert leopold christiaan gustaaf floris reinoud dirk constantijn franciscus"))return 1;
    if(listed(w,n,"wereldoorlog hoofdstuk deel"))return 2;
    return to-from>1&&listed(w,n,"type bijlage fase klasse groep artikel boek titel tabel categorie")?2:0;
}
/* ma, di, wo ... only beside another day (ma t/m vr) or before a figure (za 9-17 uur): zo and ma are words too. */
static const char *weekday(const unsigned char *s,size_t from,size_t to)
{
    static const char *const days[][2]={{"ma","maandag"},{"di","dinsdag"},{"wo","woensdag"},{"do","donderdag"},{"vr","vrijdag"},{"za","zaterdag"},{"zo","zondag"}};
    char w[3]={0},v[3]={0};size_t d=0,i;
    if(to-from!=2)return NULL;
    w[0]=(char)lower(s[from]);w[1]=(char)lower(s[from+1]);
    while(d<7&&strcmp(w,days[d][0]))++d;
    if(d==7)return NULL;
    if(s[to]==' '&&digit(s[to+1])&&!in(w[0],"mdz"))return days[d][1];
    if(s[to]==' '&&digit(s[to+1])&&!strcmp(w,"za"))return days[d][1];
    if(s[to]==' '&&digit(s[to+1])) {   /* ma 5 jan. */
        i=to+1;while(digit(s[i]))++i;
        if(s[i]==' '&&letter(s[i+1])&&letter(s[i+2])&&letter(s[i+3])) {
            char m[3]={(char)lower(s[i+1]),(char)lower(s[i+2]),(char)lower(s[i+3])};
            if(listed(m,3,"jan feb mrt maa apr mei jun jul aug sep okt nov dec"))return days[d][1];
        }
    }
    for(int side=0;side<2;++side) {
        int until=0;
        i=side?to:from;
        for(int word=0;word<2;++word) {
            size_t a,z;
            if(side){while(s[i]&&in(s[i]," ,-"))++i;a=i;while(letter(s[i])||s[i]=='/')++i;z=i;}
            else{while(i&&in(s[i-1]," ,-"))--i;z=i;while(i&&(letter(s[i-1])||s[i-1]=='/'))--i;a=i;}
            if(z-a==3&&(!strncmp((const char *)s+a,"t/m",3)||!strncmp((const char *)s+a,"tot",3))){until=1;continue;}
            if(z-a!=2)break;
            v[0]=(char)lower(s[a]);v[1]=(char)lower(s[a+1]);
            if(!strcmp(v,"en"))continue;
            for(size_t k=0;k<7;++k)if(k!=d&&!strcmp(v,days[k][0])&&(until||!(d%6==0&&k%6==0)))return days[d][1];   /* pa en ma, zo */
            break;
        }
    }
    return NULL;
}
/* NL91 ABNA 0417 1643 00, sign by sign with a pause between the groups */
static size_t iban(struct output *b,const unsigned char *s)
{
    size_t i=0;
    for(const char *f="AA00AAAA0000000000";*f;++f,++i) {
        if(i&&s[i]==' ')++i;
        if(*f=='0'?!digit(s[i]):s[i]<'A'||s[i]>'Z')return 0;
    }
    if(letter(s[i])||digit(s[i]))return 0;
    for(size_t k=0;k<i;++k){if(s[k]==' ')put(b,",");else{if(k)put(b," ");spell(b,s[k]);}}
    return i;
}
/* 1/3 deel, 3/4 liter; a bare 1/3 can be a date or a page */
static size_t fraction(struct output *b,const unsigned char *s,size_t at)
{
    char w[12];size_t n=0;
    if((at&&(digit(s[at-1])||in(s[at-1],"/.,-")))||s[at+1]!='/'||s[at+2]<'2'||!digit(s[at+2])||s[at]>=s[at+2]||s[at]=='0'||s[at+3]!=' ')return 0;
    while(letter(s[at+4+n])&&n<sizeof w){w[n]=(char)lower(s[at+4+n]);++n;}
    if(n==sizeof w||!n||!listed(w,n,"deel van liter kop kopje eetlepel theelepel el tl kilo kg l uur jaar"))return 0;
    int said=s[at]=='1'&&at>3&&s[at-1]==' '&&lower(s[at-4])=='e'&&s[at-3]=='e'&&s[at-2]=='n';   /* een 1/3 deel */
    if(s[at+2]=='2')say_words(b,said?"halve":"een halve");
    else {
        if(said){}else if(s[at]=='1')say(b,"een",0);else cardinal(b,(unsigned)(s[at]-'0'),0);
        put(b," ");
        if(s[at+2]=='4')say(b,"kwart",0);else cardinal(b,(unsigned)(s[at+2]-'0'),1);
    }
    return 3;
}

/* Trial: ik ben as ig ben, met twee with one t. Only across a space, never across a pause. */
static void join_words(char *o,size_t *at,size_t n)
{
    static const char hard[]="ptkfs",soft[]="bdgvz";
    for(char *g=o;(g=strstr(g,"] `["))&&g>o;++g) {
        const char *h=strchr(hard,g[-1]);char *next=g+4;
        if(!g[-1]||next[0]!='.'||!digit(next[1])||!next[2])continue;
        if(h&&*h&&in(next[2],"bd")&&soft[h-hard]!=next[2]) {   /* the engine hardens every coda, so the softened sound opens the next word */
            size_t from=(size_t)(g-1-o),to=(size_t)(next+2-o);
            memmove(g-1,g,to-from-1);o[to-1]=soft[h-hard];
            for(size_t i=0;i<=n;++i)if(at[i]>from&&at[i]<to)--at[i];
            --g;continue;
        }
        if((g[-1]!=next[2]||!in(g[-1],"ptkfsxmnlr"))&&!(h&&*h&&in(next[2],"bd")))continue;
        size_t r=(size_t)(g-1-o);
        memmove(g-1,g,strlen(g)+1);
        /* shortcut: rescans the whole map per join, index the map if long texts get slow */
        for(size_t i=0;i<=n;++i)if(at[i]>r)--at[i];
        --g;
    }
}

int reloq61_nl_text(const char *text,int tags,char **out,size_t **map)
{
    size_t n=strlen(text),*at=calloc(n+1,sizeof *at);
    unsigned char *s=malloc(n+1);
    struct output b={0};
    int spelling=0;
    if(!at||!s){free(at);free(s);return -1;}
    for(size_t i=0;i<=n;++i) {
        int c=(unsigned char)text[i];
        s[i]=(unsigned char)(c==0x96||c==0x97?'-':c==0x8a?'S':c==0x9a?'s':c==0x8e?'Z':c==0x9e?'z':c==0x9f?'Y':c==0x8c?0xd6:c==0x9c?0xf6:c);
    }
    for(size_t i=0;i<n&&!b.failed;) {
        size_t from=i,old=b.length,used;int c=s[i];
        struct reloq_inline_tag tag=tags?reloq_inline_tag_read(s+i,n-i,1):(struct reloq_inline_tag){0};
        if(tag.length) {
            if(tag.kind==RELOQ_TAG_SPELL)spelling=tag.value;
            else append(&b,text+i,tag.length);
            i+=tag.length;
        } else if(spelling&&(letter(c)||digit(c))) {
            spell(&b,c);put(&b," ");++i;
        } else if(digit(c)||(c==128&&(digit(s[i+1])||(space(s[i+1])&&digit(s[i+2]))))) {
            if(c==128)while(!digit(s[i]))++i;
            if((used=c==128?0:date(&b,s+i))||(used=c==128?0:fraction(&b,s,i))||(used=subscriber(&b,s,i)))i+=used;
            else i+=number(&b,s+i,c==128,i);
            if(letter(s[i]))put(&b," ");
        } else if(!spelling&&c>='A'&&c<='Z'&&(!i||!letter(s[i-1]))&&(used=iban(&b,s+i))) {
            i+=used;
        } else if(!spelling&&sign(s,i)) {
            put(&b," ");say_words(&b,sign(s,i));put(&b," ");++i;
        } else if((letter(c)||c==0xb0)&&(!i||!letter(s[i-1]))&&((used=measure(&b,s,i))||(used=i>1&&s[i-1]=='.'&&letter(s[i-2])?0:abbreviation(&b,s+i)))) {
            i+=used;
        } else if(letter(c)||(apostrophe(c)&&letter(s[i+1])&&(!i||!letter(s[i-1])))) {
            char w[WORD_LIMIT+1];int k=0,caps=1,raw=0;
            size_t j=i;
            char exact[WORD_LIMIT+1];
            while(j<n&&k<WORD_LIMIT&&(letter(s[j])||((apostrophe(s[j])||s[j]==0xad)&&letter(s[j+1])))) {
                if(s[j]==0xad){++j;continue;}   /* a soft hyphen only marks where the line may break */
                if(s[j]!=lower(s[j])||apostrophe(s[j])){}else caps=0;
                exact[k]=(char)(apostrophe(s[j])?'\'':lower(s[j]));
                w[k++]=(char)(apostrophe(s[j])?'\'':fold(s[j]));++j;
            }
            w[k]=exact[k]=0;raw=k;i=j;
            if(!strcmp(exact,"e")&&s[i]=='-'&&lower(s[i+1])=='m'&&lower(s[i+2])=='a'&&lower(s[i+3])=='i'&&lower(s[i+4])=='l') {
                ++i;put(&b,"`[.1i.2mel");
                i+=4;if(lower(s[i])=='s'){put(&b,"s");++i;}
                put(&b,"]");goto mapped;
            }
            int alone=!strchr(text,'`')&&only_function_words(s,from,i);
            unsigned nth=0;int order=caps?roman(s,from,i,&nth):0;const char *day=weekday(s,from,i);
            if(order){if(order==1){say(&b,"de",0);put(&b," ");}cardinal(&b,nth,order==1);}
            else if(day)say(&b,day,0);
            else if(raw==1&&lower(c)!='u')spell(&b,c);
            else if(known(exact)){b.running=1;say(&b,exact,alone);b.running=0;}
            else if(!has_vowel(w)||(caps&&raw>1&&(raw<4||!onset(w))))
                initials(&b,exact);
            else {
                /* foto's and Anna's: the apostrophe only marks an open vowel */
                char *q=strchr(w,'\'');
                if(q)memmove(q,q+1,strlen(q));
                if(q&&!strcmp(q,"s")) {
                    char p[PHONES],o[PHONES];*q=0;
                    if(b.length&&b.text[b.length-1]==']')put(&b," ");
                    analyse(w,p,0);strcat(p,"s");finish(p,o);emit(&b,o);
                } else {b.running=1;say(&b,w,alone);b.running=0;}
            }
            if(letter(s[i])||digit(s[i]))put(&b," ");
        } else {
            const char *name=symbol(c);
            ++i;
            if(name&&c>=0xbc&&c<=0xbe&&from&&digit(s[from-1])){put(&b," ");say(&b,"en",0);}   /* 2\275 */
            if(name){put(&b," ");say_words(&b,name);put(&b," ");}
            /* A loose backtick would start an engine control. */
            else if(c=='?'&&question_word(s,from))put(&b,".");
            /* A spaced dash and an ellipsis are pauses. */
            else if((c==0x85&&from)||(c=='-'&&from>1&&space(s[from-1])&&space(s[from+1])&&(letter(s[from-2])||digit(s[from-2]))))put(&b,",");
            /* f.b.i.: only the last dot can end a sentence */
            else if(c=='.'&&from&&letter(s[from-1])&&(from==1||!letter(s[from-2]))&&letter(s[i])&&!letter(s[i+1]))put(&b," ");
            /* Any other sign against a phoneme group would make the engine read the group out as text. */
            else if(c<' '||in(c," .,!?:;")) {
                append(&b,(const char *)s+from,1);
                /* Two groups without a space between count as one, which can get too long for the engine. */
                if(c>' '&&(letter(s[i])||digit(s[i])))put(&b," ");
            }
            else if(c=='('||c==')'){put(&b," ");append(&b,(const char *)s+from,1);put(&b," ");}
            else put(&b," ");
        }
mapped:
        at[from]=old;
        for(size_t k=from+1;k<=i;++k)at[k]=b.length;
    }
    if(!b.text)b.text=calloc(1,1);
    free(s);
    if(b.failed||!b.text){free(b.text);free(at);return -1;}
    const char *link=getenv("NL_RLINK");
    if(link&&atoi(link)==1&&!strstr(text,"`["))link_r(b.text,at,n); /* phonemes typed by the user stay as typed */
    const char *join=getenv("NL_JOIN");
    if(join&&atoi(join)==1&&b.length&&!strstr(text,"`["))join_words(b.text,at,n);
    *out=b.text;*map=at;return 0;
}
