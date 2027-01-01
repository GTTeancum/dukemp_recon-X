"""Actual ordinary source precache and immutable eligibility, typed synthetic owners; no media."""
from pathlib import Path
import hashlib,sys,subprocess,tempfile,os
d=Path(__file__).resolve().parent;r=d.parents[2];platform=r/'port/platform'
def check(f,h):
    s=f.read_text();assert hashlib.sha256(s.encode()).hexdigest()==h,f;return s
def one(s,a,b):
    assert s.count(a)==1,a;return s.replace(a,b)
pre=(d.parent/'xbox_source_sound_reclaim/prefix.cpp').read_text()
pre=one(pre,'static unsigned pages=511,checks;','static unsigned pages=511,checks,queries,threads;')
pre=one(pre,'bool port_xbox_memory_info(port_xbox_memory_t*m){*m=','extern "C" unsigned long GetCurrentThreadId(){++threads;return 28;}\nbool port_xbox_memory_info(port_xbox_memory_t*m){++queries;*m=')
pre=one(pre,'class sound_device_t:public snd_device_t {public:','enum {SEF_STREAM=1,HS_idle=0,HS_running=1};\nstruct snd_element_t{unsigned flags;c_item_t*item;};\nclass sound_device_t:public snd_device_t {public:int state=HS_idle;void snd_precache_sound(snd_element_t*);')
obs=check(platform/'xbox_source_sound_cache.inc','f7e30d20ea72f517a120cb0365a111d7cf57d369100dc471375a7c947cdeaf8e')
end='\n#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM\n#include "xbox_source_sound_reclaim.inc"\n#endif\n';assert obs.endswith(end);obs=obs[:-len(end)]
obs='\n'.join(x for x in obs.split('\n') if not x.startswith('_Static_assert(sizeof(sound_item_t)') and x!='#include "xbox_memory.h"')
q='''extern "C" int port_xbox_sound_encoded_bytes(const port_sound_t *s,uint32_t *out)
{
    if(!s||!out)return 0;
    if(!s->file){if(s->size)return 0;*out=0;return 1;}
    if(s->size<=0||(uint32_t)s->size>64u*1024u*1024u)return 0;
    *out=(uint32_t)s->size;return 1;
}
void port_sound_delete(port_sound_t *s){if(output)order(ORDER_FORGET,s,0);}
'''
inc=check(platform/'xbox_source_sound_precache.inc','881c5605f57b61c4ac9ade12220132a91dbf6dc671b2f958c8a7cb89f982dd48')
src=check(platform/'sound.cpp','6c23b6d44a36a2348d856dd54af4e3b976b52fe4771094dcbdab10b3ebbca591')
i=src.index('void *sound_device_t::ci_mem_load(c_item_t *item)\n');j=src.index('port_voice_t *sound_device_t::open_voice(',i)
body=src[i:j]
m='''static unsigned first_refs,precache_moves;
static void ci_mlru_move_to_start(c_item_t*i){
 ++precache_moves;auto&l=i->manager->mem_lru;
 if(l.first==i)return;
 auto*n=i->m_lru.prev,*o=i->m_lru.next;ck(n&&n->m_lru.next==i);
 n->m_lru.next=o;if(o)o->m_lru.prev=n;else l.last=n;
 i->m_lru.prev=nullptr;i->m_lru.next=l.first;l.first->m_lru.prev=i;l.first=i;
}
'''
inline=(r/'src/include/plugins/p3_inl.h').read_text();i=inline.index('inline void *ci_get_mem_nofail(');j=inline.index('\n// As ci_get_mem;',i)
precache=src[src.index('void sound_device_t::snd_precache_sound('):src.index('void sound_device_t::snd_listener(')]
fixture=pre+obs+q+'#if defined(DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE\n'+inc+'#endif\n'+body+m+inline[i:j]+precache+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==18186 and hashlib.sha256(fixture.encode()).hexdigest()=='82fa333174046398888b18472668f3d9ea370154c520f34d89198fb254db5510',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
cc=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2'):
        for arm in (0,1):
            obj=Path(tmp)/f'fixture-{opt}-{arm}.o';exe=obj.with_suffix('')
            subprocess.run([cc,'-std=c++17','-O'+opt,'-DDUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE=1',f'-DDUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE={arm}','-fsanitize=address,undefined','-fsanitize-trap=undefined','-x','c++','-c','-o',str(obj),'-'],input=fixture,text=True,check=True)
            subprocess.run([cc,'-fsanitize=address',str(obj),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
