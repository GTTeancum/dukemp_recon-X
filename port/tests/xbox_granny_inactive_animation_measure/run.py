"""Positive source-extracted Notify with numeric counted-owner model."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
p=r/'src/granny/rst_affector.cpp'
s=p.read_text()
edits=json.loads((r/'port/xbox_granny_inactive_animation_measure_overlay.json').read_text())['changes'][0]['edits']
for f,a,b in edits:
    assert f==str(p.relative_to(r)) and s.count(a)==1
    s=s.replace(a,b)
block=edits[0][2][len(edits[0][1]):]
method=s[s.index('void rst_affector::Notify('):s.index('\nrst_affector::rst_affector(')]
pre=r'''#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_INACTIVE_ANIMATION_MEASURE 1
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
'''
model=r'''static uint32_t expected[IAM_NUM],events,checks,notifications;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD %u\n",checks);abort();}}
struct rst_controller {};
template<class T> struct counted {uint16_t ReferenceCount,LockCount;};
template<class T> struct reference {counted<T>*Counted;};
struct rst_affector {
 void *Object;reference<rst_controller> Controller;bool Active,Uncontrolled;
 bool GetUncontrolled(){return Uncontrolled;}
 void SetActive(bool x){Active=x;}
 void Notify(void*,int);
};
'''
suf=r'''static void inspect(){
 volatile granny_inactive_animation_receipt_t&r=duke_granny_inactive_animation_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x414e4947u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==80&&r.sequence==events*2&&r.events==events&&!r.invalid&&!inactive_animation_busy);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u));
 for(unsigned i=0;i<IAM_NUM;++i)ck(r.total[i]==expected[i]);
 ck(r.total[IAM_ONE]+r.total[IAM_TWO]+r.total[IAM_MORE]==events);
 ck(r.total[IAM_UNLOCKED]+r.total[IAM_LOCKED]==events);
}
int main(){
 inspect();
 int object=1,other=2;
 for(unsigned refs=1;refs<=64;++refs)for(unsigned locks=0;locks<refs;++locks)
  for(unsigned kind=0;kind<2;++kind)for(unsigned controlled=0;controlled<2;++controlled)
   for(unsigned matched=0;matched<2;++matched) {
    counted<rst_controller> owner={(uint16_t)refs,(uint16_t)locks};
    rst_affector a={&object,{&owner},true,!controlled};
    a.Notify(matched?&object:&other,kind);++notifications;
    ck(a.Active==!matched&&a.Uncontrolled==!controlled&&owner.ReferenceCount==refs&&owner.LockCount==locks);
    if(matched&&controlled&&kind==0){
     ++events;++expected[refs==1?IAM_ONE:refs==2?IAM_TWO:IAM_MORE];
     expected[IAM_REFERENCES]+=refs;++expected[locks?IAM_LOCKED:IAM_UNLOCKED];expected[IAM_LOCKS]+=locks;
     if(!locks&&refs==1)++expected[IAM_EXCLUSIVE_UNLOCKED];
     if(!locks&&refs==2)++expected[IAM_TWO_UNLOCKED];
    }
    inspect();
   }
 ck(events==2080&&notifications==16640&&expected[IAM_EXCLUSIVE_UNLOCKED]==1&&expected[IAM_TWO_UNLOCKED]==1);
 printf("PASS %u checks %u ordinary notifications %u matching controlled close events refs%u locks%u exclusive%u twin%u\n",checks,notifications,events,expected[IAM_REFERENCES],expected[IAM_LOCKS],expected[IAM_EXCLUSIVE_UNLOCKED],expected[IAM_TWO_UNLOCKED]);
}
'''
fixture=pre+block+model+method+'\n'+suf
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)/'fixture.cpp';p.write_text(fixture)
    for opt in ('0','2','s'):
        out=pathlib.Path(d)/('fixture-'+opt)
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=c++11','-O'+opt,str(p),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
