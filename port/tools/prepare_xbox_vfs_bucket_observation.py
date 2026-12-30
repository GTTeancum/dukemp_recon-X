#!/usr/bin/env python3
import argparse, hashlib
from pathlib import Path

def sha(b): return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok: raise SystemExit(msg)
def pinned(path,want):
    b=path.read_bytes();require(sha(b)==want,'source pin mismatch: '+path.name)
    return b.decode('utf-8')
def once(s,a,b):
    require(s.count(a)==1,'nonunique source anchor: '+a.splitlines()[0])
    return s.replace(a,b,1)

def main():
    ap=argparse.ArgumentParser()
    for key in ('vfs','vfs-os','vfs-dir','header','observer','out'): ap.add_argument('--'+key,type=Path,required=True)
    a=ap.parse_args()
    v=pinned(a.vfs,'20dc1eec91f04b85a729541d05eaaad1453975e6d27da41949457332f993f973')
    o=pinned(a.vfs_os,'13a2d675500244b88904bed9db812c19d5682dc5117ac5936355d7bcdefda995')
    d=pinned(a.vfs_dir,'2762ab6e3e167e541f43dd3900f4373cbb95960aa3ecdddedc02463abec4f3b6')
    h=pinned(a.header,'e290c54affec322176bf2e97e11facbfa0bfa3105aebd90a33f82a18e6a1c8dd')
    impl=pinned(a.observer,'8137cb2c82348991785962da92cb67a5f20987fedf190d6874b855654562aedc')
    g='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_VFS_BUCKET_MEASURE)\n'
    decl=g+'''extern "C" void duke_vfs_bucket_begin();
extern "C" unsigned duke_vfs_bucket_usable(void *);
extern "C" unsigned duke_vfs_bucket_slots(const void *,const void *,unsigned);
extern "C" void duke_vfs_bucket_commit(unsigned,unsigned,unsigned,unsigned,unsigned);
extern "C" void duke_vfs_hash_commit(unsigned,unsigned);
#endif
'''
    v=once(v,'#define DIR_HASH_SIZE 16\n',impl+'#define DIR_HASH_SIZE 16\n')
    v=once(v,'\tn->mode = _S_IFDIR;\n\te = vfs_new_dirent(".", 1);','\tn->mode = _S_IFDIR;\n'+g+'''    duke_vfs_bucket_begin();
    duke_vfs_hash_commit(0,n->hash_mask==15?duke_vfs_bucket_usable(n->hash):0xffffffffu);
#endif
	e = vfs_new_dirent(".", 1);''')
    v=once(v,'\tif (!(count & 15)) {\n\t\tlist = (vfs_dirent **)mem_sys_realloc(list, (count + 16) * sizeof(vfs_dirent *));',g+'''    duke_vfs_bucket_begin();
    unsigned old_slots=list?(unsigned)count:0u,old_bytes=duke_vfs_bucket_usable(list);
#endif
	if (!(count & 15)) {
		list = (vfs_dirent **)mem_sys_realloc(list, (count + 16) * sizeof(vfs_dirent *));''')
    v=once(v,'\tlist[pos] = e;\n}', '\tlist[pos] = e;\n'+g+'''    duke_vfs_bucket_commit(0,old_slots,old_bytes,old_slots?old_slots+1u:2u,duke_vfs_bucket_usable(list));
#endif
}''')
    v=once(v,'\t\t\tvfs_dirent **d = p;\n\n\t\t\tfor (; *p; p++) {','\t\t\tvfs_dirent **d = p;\n'+g+'''            duke_vfs_bucket_begin();
            vfs_dirent **measured_base=p;unsigned measured_bytes=duke_vfs_bucket_usable(p);
#endif

			for (; *p; p++) {''')
    v=once(v,'\t\t\t*d = 0;\n\t\t}', '\t\t\t*d = 0;\n'+g+'''            duke_vfs_bucket_commit(1,duke_vfs_bucket_slots(measured_base,p,measured_bytes),measured_bytes,
                duke_vfs_bucket_slots(measured_base,d,measured_bytes),measured_bytes);
#endif
		}''')
    v=once(v,'\tp = vfs_root->hash[vfs_hash("..", 2) & vfs_root->hash_mask];\n','\tp = vfs_root->hash[vfs_hash("..", 2) & vfs_root->hash_mask];\n'+g+'''    duke_vfs_bucket_begin();vfs_dirent **measured_base=p;unsigned measured_bytes=duke_vfs_bucket_usable(p);
#endif
''')
    v=once(v,'\tfor (; (*p = p[1]) != 0; p++)\n\t\t;\n\tDEC_LINKS(vfs_root);','\tfor (; (*p = p[1]) != 0; p++)\n\t\t;\n'+g+'''    unsigned new_slots=duke_vfs_bucket_slots(measured_base,p,measured_bytes);
    duke_vfs_bucket_commit(2,new_slots+1u,measured_bytes,new_slots,measured_bytes);
#endif
	DEC_LINKS(vfs_root);''')
    o=once(o,'static int os_unlink(vfs_dirent *e, vfs_inode *dir)\n{\n',decl+'static int os_unlink(vfs_dirent *e, vfs_inode *dir)\n{\n')
    o=once(o,'\tfor (p = dir->hash[e->hash & dir->hash_mask]; *p != e; p++)\n',g+'''    duke_vfs_bucket_begin();vfs_dirent **measured_base=dir->hash[e->hash & dir->hash_mask];unsigned measured_bytes=duke_vfs_bucket_usable(measured_base);
#endif
	for (p = dir->hash[e->hash & dir->hash_mask]; *p != e; p++)
''')
    o=once(o,'\tfor (; (*p = p[1]) != 0; p++)\n\t\t;\n\tvfs_put_inode(n, 1);','\tfor (; (*p = p[1]) != 0; p++)\n\t\t;\n'+g+'''    unsigned new_slots=duke_vfs_bucket_slots(measured_base,p,measured_bytes);
    duke_vfs_bucket_commit(2,new_slots+1u,measured_bytes,new_slots,measured_bytes);
#endif
	vfs_put_inode(n, 1);''')
    d=once(d,'static void dir_release(vfs_inode *n)\n{\n\tfor (int i = 0; i <= n->hash_mask; i++)\n\t\tmem_sys_free(n->hash[i]);\n\tmem_sys_free(n->hash);\n\tvfs_free_inode(n);\n}',decl+'''static void dir_release(vfs_inode *n)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_VFS_BUCKET_MEASURE)
    for (int i=0;i<=n->hash_mask;++i){
        vfs_dirent **list=n->hash[i];
        if(list){
            duke_vfs_bucket_begin();unsigned bytes=duke_vfs_bucket_usable(list);
            unsigned slots=bytes>=4u&&bytes<=64u*1024u*1024u&&!list[0]?1u:0xffffffffu;
            mem_sys_free(list);
            duke_vfs_bucket_commit(3,slots,bytes,0,0);
        }else mem_sys_free(list);
    }
    duke_vfs_bucket_begin();unsigned hash_bytes=n->hash_mask==15?duke_vfs_bucket_usable(n->hash):0xffffffffu;
    mem_sys_free(n->hash);
    duke_vfs_hash_commit(hash_bytes,0);
#else
	for (int i = 0; i <= n->hash_mask; i++)
		mem_sys_free(n->hash[i]);
	mem_sys_free(n->hash);
#endif
	vfs_free_inode(n);
}''')
    outputs=[('vfs.cpp',v,'959b1c1b9371a4f05cf1282df589eec99089047c171e6488f05f923f3b6f5028'),
             ('vfs_os.cpp',o,'7a10da4d19e7e5ed534b069d4413e7b241db3cfcaeb895ad9aa09ee73616b9f5'),
             ('vfs_dir.cpp',d,'aefa0af229adf706206e19edc44db9ba9f068640b09e135c1cf8d5e9af1ac8f6'),
             ('xbox_vfs_bucket_measure.h',h,'e290c54affec322176bf2e97e11facbfa0bfa3105aebd90a33f82a18e6a1c8dd')]
    for name,text,want in outputs:
        require(sha(text.encode())==want,'generated source mismatch: '+name)
    require(not a.out.exists(),'fresh output directory required')
    a.out.mkdir(parents=True,exist_ok=False)
    for name,text,want in outputs:
        p=a.out/name
        with p.open('xb') as f: f.write(text.encode('utf-8'))
        require(sha(p.read_bytes())==want,'source readback mismatch: '+name)
        print(want,name)

if __name__=='__main__': main()
