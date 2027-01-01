"""Exact source string owner fixture with synthetic text only."""
import json,pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
src=(r/'src/granny/granny_string.cpp').read_text()
for f,old,new in json.loads((r/'port/xbox_granny_string_measure_overlay.json').read_text())['changes'][0]['edits']:
    assert f=='src/granny/granny_string.cpp' and src.count(old)==1
    src=src.replace(old,new)
body=src[src.index('static string_block EmptyBlock'):]
text=(r/'src/granny/text.cpp').read_text()
def take(a,b):
    i=text.index(a);return text[i:text.index(b,i)]
text1=take('int CompareText(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts)\n','\nbool TextStartsEqual')
text2=take('int CompareText(char const *A, char const *B, bool CaseCounts)\n','\nbool TextIsEqual')
length=take('uint32 TextLength(char const *Text)\n','\nbool IsDigit')
block=(r/'port/include/xbox_granny_string_measure.inc').read_text().replace('#include "port.h"\n','').replace('&&sizeof(string_block)==12','')
pre=r'''
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_STRING_MEASURE 1
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include "granny/array.h"
#include "granny/granny_string.h"
#include "granny/text.h"
static unsigned checks,cases,text_checks;
static uint64_t header_live,text_live,alloc_usable,free_usable,peak_usable;
static unsigned header_blocks,text_blocks;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD source string %u case%u\n",checks,cases);abort();}}
static size_t port_block_size(void*p){return p?malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
static void *own(size_t n,bool text){
 void *p=malloc(n?n:1);if(!p)abort();uint64_t u=malloc_usable_size(p);
 if(text){++text_blocks;text_live+=u;}else{++header_blocks;header_live+=u;}
 alloc_usable+=u;if(header_live+text_live>peak_usable)peak_usable=header_live+text_live;
 return p;
}
static void discard(void *p,bool text){
 if(p){uint64_t u=malloc_usable_size(p);
  if(text){ck(text_blocks&&text_live>=u);--text_blocks;text_live-=u;}
  else{ck(header_blocks&&header_live>=u);--header_blocks;header_live-=u;}
  free_usable+=u;
 }
 free(p);
}
void *operator new(size_t n){return own(n,false);}
void *operator new[](size_t n){return own(n,true);}
void operator delete(void*p){discard(p,false);}
void operator delete[](void*p){discard(p,true);}
void MemoryCopy(void*d,const void*s,uint32 n){if(n)memcpy(d,s,n);}
void MemorySet(void*d,uint8 b,uint32 n){if(n)memset(d,b,n);}
char ToLower(char c){return c>='A'&&c<='Z'?char(c+('a'-'A')):c;}
'''
suf=r'''
static uint32_t made,gone,live,peak_live,requested,peak_req,max_text;
static uint64_t join(uint32_t lo,uint32_t hi){return ((uint64_t)hi<<32)|lo;}
static void note_create(unsigned n){
 ++made;++live;requested+=13+n;
 if(live>peak_live)peak_live=live;if(requested>peak_req)peak_req=requested;if(n>max_text)max_text=n;
}
static void note_release(unsigned n){ck(live&&requested>=13+n);++gone;--live;requested-=13+n;}
static void inspect(){
 volatile granny_string_receipt_t &r=duke_granny_string_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x52545347u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==100&&r.sequence==2*(made+gone)&&r.events==made+gone&&!r.invalid);
 ck(r.status==(made?1u:0u)&&r.owner_thread==(made?28u:0u)&&!granny_string_busy);
 ck(r.created==made&&r.released==gone&&r.live==live&&r.peak_live==peak_live);
 ck(header_blocks==live&&text_blocks==live&&r.header_bytes==header_live&&r.text_bytes==text_live);
 ck(r.requested==requested&&r.peak_requested==peak_req&&r.peak_usable==peak_usable&&r.max_text==max_text);
 ck(join(r.alloc_usable_lo,r.alloc_usable_hi)==alloc_usable&&join(r.free_usable_lo,r.free_usable_hi)==free_usable);
 ck(alloc_usable-free_usable==header_live+text_live);
}
static void checktext(const string&s,const char*want){
 const char *got=s.GetText();ck(got!=0);
 for(unsigned i=0;i<=strlen(want);++i){ck(got[i]==want[i]);++text_checks;}
 ck(s.Compare(want)==0);
}
static void one(unsigned seed){
 char x[128],y[128],both[255];
 unsigned xn=seed%127,yn=(seed*7+3)%127;
 for(unsigned i=0;i<xn;++i)x[i]=(char)('A'+(seed*3+i*11)%26);
 x[xn]=0;
 for(unsigned i=0;i<yn;++i)y[i]=(char)('a'+(seed*5+i*7)%26);
 y[yn]=0;
 if(seed%17==0){strcpy(y,x);yn=xn;}
 memcpy(both,x,xn);memcpy(both+xn,y,yn+1);
 {
  string empty;checktext(empty,"");inspect();
  string a(x);note_create(xn);checktext(a,x);inspect();
  string b(y);note_create(yn);checktext(b,y);ck(a.GetText()!=b.GetText());inspect();
  string copy(a);ck(copy.GetText()==a.GetText());ck(copy.Compare(a)==0);inspect();
  b=a;note_release(yn);ck(b.GetText()==a.GetText()&&b.GetText()==copy.GetText());inspect();
  const char *old=copy.GetText();
  a+=y;note_create(xn+yn);checktext(a,both);ck(copy.GetText()==old&&b.GetText()==old&&a.GetText()!=old);checktext(copy,x);inspect();
  copy=y;note_create(yn);checktext(copy,y);ck(b.GetText()==old);inspect();
  b=copy;note_release(xn);ck(b.GetText()==copy.GetText());checktext(b,y);inspect();
  a+="";note_create(xn+yn);note_release(xn+yn);checktext(a,both);inspect();
 }
 note_release(yn);note_release(xn+yn);inspect();ck(!live&&!requested&&!header_live&&!text_live);
 ++cases;
}
int main(){
 ck(sizeof(string_block)==16);inspect();
 for(unsigned seed=0;seed<256;++seed)one(seed);
 ck(cases==256&&made==5*cases&&gone==made);
 printf("PASS %u checks %u cases %u exact text bytes %u created/released\n",checks,cases,text_checks,made);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'string.cpp';f.write_text(pre+'\n'+text1+'\n'+text2+'\n'+length+'\n'+block+'\n'+body+suf)
    for opt in ('-O0','-O2','-Os'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=gnu++98','-fms-extensions','-Wall','-Wextra','-Werror','-Wno-delete-incomplete','-Wno-missing-exception-spec','-Wno-writable-strings','-Wno-missing-field-initializers','-fno-strict-aliasing','-I'+str(r/'src'),'-I'+str(r/'port/include'),str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
