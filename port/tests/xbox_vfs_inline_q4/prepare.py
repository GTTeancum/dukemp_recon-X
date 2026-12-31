"""Extract exact source routines and apply the same audited overlays as Xbox core."""
from pathlib import Path
import json,sys
root,out=map(Path,sys.argv[1:])
names=['src/prism3d/vfs.cpp','src/prism3d/vfs_dir.cpp']
files={n:(root/n).read_text() for n in names}
for name in ['xbox_vfs_compact_dir_overlay.json','xbox_zip_compact_inode_overlay.json','xbox_vfs_small_buckets_overlay.json','xbox_vfs_inline_q4_overlay.json']:
    for change in json.loads((root/'port'/name).read_text())['changes']:
        for n,a,b in change['edits']:
            if n in files:
                assert files[n].count(a)==1,(n,a)
                files[n]=files[n].replace(a,b,1)
s=files[names[0]]
begin=s.index('#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_COMPACT_ZIP_INODE)')
end=s.index('void vfs_mount_add(',begin)
a=s.index('void vfs_prune(vfs_inode *n, vfs_mount *m)\n{')
b=s.index('int vfs_unmount(',a)
c=s.index('int vfs_inode_fstat(vfs_file *f, struct _stat *st)\n{')
d=s.index('P3_EXPORT int vfs_mkdir(',c)
(out/'source_vfs.cpp').write_text('#include "prism3d/vfs.h"\n#include <stddef.h>\n#include <stdlib.h>\n#include <string.h>\n'+s[begin:end]+s[a:b]+s[c:d])
(out/'source_vfs_dir.cpp').write_text(files[names[1]])

# Exact port-owned _stat layout for the original directory stat operation.
prelude=(root/'port/include/prelude.h').read_text()
stat_line='struct port_stat_t { int st_mode, st_size; time_t st_mtime; };'
assert prelude.count(stat_line)==2
(out/'fixture_compat.h').write_text('#include <time.h>\n#include <sys/stat.h>\n'+stat_line+'\n#define _stat port_stat_t\n')
