#!/usr/bin/env python3
"""Optional read-only numeric markers for ordinary library unload only.
No gameplay, state, rendering, synchronization or allocator changes.
"""
import hashlib,pathlib,sys
if len(sys.argv)!=5:raise SystemExit('usage: CHECKED_SYS_SRC GL_SRC LOGICAL_SYS_SRC NEW_DIR')
a,b,logical,o=map(pathlib.Path,sys.argv[1:]);s=a.read_text();g=b.read_text()
assert hashlib.sha256(logical.read_bytes()).hexdigest()=='7900fb109f8d1745998a5e79a220df08d2528d5551e59b5d54d3f54d9880d6e7'
assert hashlib.sha256(s.encode()).hexdigest()=='460f551152cf83e51a426c0850200fad26d9a845bac3b408c3317944adcf56b8'
assert hashlib.sha256(g.encode()).hexdigest()=='d434e296392cb13924fe09d02449396dd465227d777d65cd24efac6be3878f47'
assert not o.exists();o.mkdir()
def one(s,a,b):assert s.count(a)==1,a;return s.replace(a,b,1)
s=one(s,'int sys_unload_library(vprocess_t *proc)\n{',r'''
struct ShutdownReceipt {
    unsigned int magic[4],version,size,sequence,status,events,last_module,last_phase,gl_enter,gl_return;
    unsigned int module_phase[32];
};
typedef char shutdown_receipt_abi[(sizeof(ShutdownReceipt)==180)?1:-1];
extern "C" { __attribute__((aligned(16))) volatile ShutdownReceipt duke_library_shutdown_measure={
    {0x454b5544,0x4d44534c,0x314c4758,0x54504352},1,sizeof(ShutdownReceipt)
}; }
extern "C" void duke_library_shutdown_note(unsigned int module,unsigned int phase)
{
    volatile ShutdownReceipt&r=duke_library_shutdown_measure;
    const unsigned int n=r.sequence;
    __atomic_store_n(&r.sequence,n+1,__ATOMIC_SEQ_CST);
    ++r.events;r.last_module=module;r.last_phase=phase;
    if(module<32)r.module_phase[module]=phase;
    if(module==32&&phase==1)++r.gl_enter;
    if(module==32&&phase==2)++r.gl_return;
    r.status=1;
    __atomic_store_n(&r.sequence,n+2,__ATOMIC_RELEASE);
}

int sys_unload_library(vprocess_t *proc)
{''')
s=one(s,'\t\t\t\tloaded_dlls[0].proc->unlock();','\t\t\t\tduke_library_shutdown_note(i,1);\n\t\t\t\tloaded_dlls[0].proc->unlock();\n\t\t\t\tduke_library_shutdown_note(i,2);')
s=one(s,'\t\t\t\tif (shutdown)\n\t\t\t\t\tshutdown();\n\t\t\t\tmessage("unloading library %s", loaded_dlls[i].name);','''\t\t\t\tif (shutdown) {
\t\t\t\t\tduke_library_shutdown_note(i,3);
\t\t\t\t\tshutdown();
\t\t\t\t\tduke_library_shutdown_note(i,4);
\t\t\t\t} else duke_library_shutdown_note(i,5);
\t\t\t\tduke_library_shutdown_note(i,6);
\t\t\t\tmessage("unloading library %s", loaded_dlls[i].name);
\t\t\t\tduke_library_shutdown_note(i,7);''')
s=one(s,'\t\t\tloaded_dlls[i].proc = 0;\n\t\t\treturn i;','\t\t\tloaded_dlls[i].proc = 0;\n\t\t\tduke_library_shutdown_note(i,8);\n\t\t\treturn i;')
g=one(g,'extern "C" __declspec(dllexport) void DLL_shutdown()\n{\n\tgl_free();\n}','''extern "C" void duke_library_shutdown_note(unsigned int,unsigned int);
extern "C" __declspec(dllexport) void DLL_shutdown()
{
    duke_library_shutdown_note(32,1);
    gl_free();
    duke_library_shutdown_note(32,2);
}''')
(o/'sys.cpp').write_text('#line 1 "'+str(logical.resolve())+'"\n'+s)
(o/'gl_dll.cpp').write_text('#line 1 "'+str(b.resolve())+'"\n'+g)
