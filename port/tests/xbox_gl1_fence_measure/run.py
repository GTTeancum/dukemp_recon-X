"""Numeric model of calls around the exact existing three GL fence hooks."""
import pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
src=(r/'port/platform/xbox_pbgl_compat.cpp').read_text()
inc=(r/'port/platform/xbox_gl1_fence_measure.inc').read_text()
guard='#if defined(DUKEMP_XBOX_GL1_FENCE_MEASURE) && DUKEMP_XBOX_GL1_FENCE_MEASURE\n'
hooks=[]
for label,name in [('texture completion','del()'),('prior texture use','img(int level)'),('prior subimage use','sub(int level)')]:
    i=src.index('    checked("'+label+'");')
    start=src.rfind(guard,0,src.rfind(guard,0,i))
    end=src.index('#endif\n',src.index('    gft_end(gft_kind,gft_first,gft_last);',i))+len('#endif\n')
    hook=src[start:end];assert hook.count('glFinish();')==1 and hook.count('checked(')==1
    hooks.append('static void '+name+'{\n'+hook+'}\n')
pre=r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct LARGE_INTEGER{long long QuadPart;};
static unsigned checks,queries,freq_queries,fences,checked_calls,phase;
static uint64_t counter=0xfffffff0ull,delay;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static bool QueryPerformanceFrequency(LARGE_INTEGER*p){++freq_queries;p->QuadPart=3375000;return true;}
static bool QueryPerformanceCounter(LARGE_INTEGER*p){++queries;ck(phase==0||phase==2);phase=phase==0?1u:3u;p->QuadPart=(long long)counter;return true;}
static void glFinish(){ck(phase==1);phase=2;++fences;counter+=delay;}
static void checked(const char*){ck(phase==3);phase=0;++checked_calls;}
'''
suf=r'''
int main(){
 volatile auto&r=duke_xbox_gl1_fence_receipt;
 ck(r.size==212&&!r.sequence&&!r.status);
 uint32_t counts[5]={};uint64_t sums[5]={},maxima[5]={};
 for(unsigned n=0;n<128;++n){
    const unsigned k=n%5;
    delay=n%3==0?0u:n%7==0?(1ull<<32)+n:3u+n;
    ++counts[k];sums[k]+=delay;if(delay>maxima[k])maxima[k]=delay;
    if(k==4)del();else if(k<2)img(k?5:0);else sub(k==3?2:0);
    ck(!phase&&gft.attempts==n+1&&gft.completed==n+1&&!gft.reason&&!gft.invalid);
    ck(gft.entered[k]==counts[k]&&gft.returned[k]==counts[k]&&gft.valid[k]==counts[k]);
    ck(gft_value(gft.ticks[k])==sums[k]&&gft_value(gft.maximum[k])==maxima[k]&&gft_value(gft.last_ticks)==delay);
    const unsigned done=n+1,published=done<64?1u:done/64u*64u;
    ck(r.completed==published&&!(r.sequence&1)&&r.status==1&&!r.reason&&gft_value(gft.frequency)==3375000);
 }
 ck(fences==128&&checked_calls==128&&freq_queries==1&&queries==256&&r.samples==3&&r.attempts==128&&r.completed==128);
 for(unsigned k=0;k<5;++k){
    ck(r.entered[k]==counts[k]&&r.returned[k]==counts[k]&&r.valid[k]==counts[k]);
    ck(r.ticks[k].lo==(uint32_t)sums[k]&&r.ticks[k].hi==(uint32_t)(sums[k]>>32));
    ck(r.maximum[k].lo==(uint32_t)maxima[k]&&r.maximum[k].hi==(uint32_t)(maxima[k]>>32));
 }
 printf("PASS passive fence %u checks, %u modeled existing fences and checks, %u counter calls, %u frequency, %u sparse snapshots\n",checks,fences,queries,freq_queries,r.samples);
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'fence.cpp';f.write_text(pre+inc+''.join(hooks)+suf)
    for opt in ('-O0','-O2'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=c++17',opt,'-DDUKEMP_XBOX_GL1_FENCE_MEASURE=1','-fsanitize=address,undefined','-fsanitize-trap=undefined',str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
