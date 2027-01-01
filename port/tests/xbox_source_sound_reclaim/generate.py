#!/usr/bin/env python3
"""Synthetic typed metadata owners; source callback/ticket bodies exact; no media."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];r=root/'port/platform';assert len(sys.argv)==2;out=pathlib.Path(sys.argv[1]);assert not out.exists()
def checked(name,digest):
 s=(r/name).read_bytes();assert hashlib.sha256(s).hexdigest()==digest,name;return s
obs=checked('xbox_source_sound_cache.inc','f7e30d20ea72f517a120cb0365a111d7cf57d369100dc471375a7c947cdeaf8e')
# Host layout and scalar physical fixture declarations come only from prefix.
remove=b'\n#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM\n#include "xbox_source_sound_reclaim.inc"\n#endif\n';assert obs.endswith(remove);obs=obs[:-len(remove)]
obs=b'\n'.join(x for x in obs.split(b'\n') if not x.startswith(b'_Static_assert(sizeof(sound_item_t)') and x!=b'#include "xbox_memory.h"')
q=b'''extern "C" int port_xbox_sound_encoded_bytes(const port_sound_t *s,uint32_t *out)
{
    if(!s||!out)return 0;
    if(!s->file){if(s->size)return 0;*out=0;return 1;}
    if(s->size<=0||(uint32_t)s->size>64u*1024u*1024u)return 0;
    *out=(uint32_t)s->size;return 1;
}
'''
app=checked('xbox_audio_source_reclaim.inc','307de56d799054c3775554fb704786fa7bd365d9122a5682f57746e215d66dbd')
delete=b'''void port_sound_delete(port_sound_t *s)
{
    if(output&&psr_armed&&psr_armed==s){
        const uint32_t ticket=psr_next;psr_armed=0;
        order(ORDER_FORGET,s,0,(int)ticket);psr_posted=ticket;return;
    }
    if(output)order(ORDER_FORGET,s,0);
}
'''
s=checked('sound.cpp','6c23b6d44a36a2348d856dd54af4e3b976b52fe4771094dcbdab10b3ebbca591');a=b'void *sound_device_t::ci_mem_load(c_item_t *item)\n';b=b'port_voice_t *sound_device_t::open_voice(';assert s.count(a)==s.count(b)==1;f=s[s.index(a):s.index(b)];f=f.replace(b'#if defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE\n',b'').replace(b'#endif\n',b'')
core=checked('xbox_source_sound_reclaim.inc','4b73a6b1aac723f4ef2da301d2ebce84e79732afbb9621db03a2dbc1d343f71e')
v=(p/'prefix.cpp').read_bytes()+obs+q+b'#define DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE 1\n'+app+delete+f+core+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=="d5ca8ca25881df6cad727952a691a3b471b82a0130ae86e0921b4b7605789563";out.write_bytes(v);print(len(v),hashlib.sha256(v).hexdigest())
