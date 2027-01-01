"""Exact host arithmetic qualification of optional pure-yaw matrix.
No original data, guest, or runtime scene is used."""
import argparse
import hashlib
import pathlib
import subprocess

here=pathlib.Path(__file__).resolve().parent
root=here.parents[2]
port=root/'port'
def extract(s,start,semi=False):
    i=s.index(start);b=s.index('{',i);n=1;j=b+1
    while n:
        if s[j]=='{':n+=1
        if s[j]=='}':n-=1
        j+=1
    return s[i:j+int(semi)]
def fixture():
    src=(port/'functions/cpu.cpp').read_text()
    new=extract(src,'static void __fastcall rotate_all(')
    opening='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_YAW_MATRIX) && DUKEMP_XBOX_YAW_MATRIX\nstatic inline uint32_t yaw_matrix_bits'
    b=src.index(opening);e=src.index('#endif\n',b)+len('#endif\n')
    block=src[b:e]
    old=new.replace('#if !defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_YAW_MATRIX) || !DUKEMP_XBOX_YAW_MATRIX\n\tmatrix_t x, y, z, t;\n#endif\n','\tmatrix_t x, y, z, t;\n').replace('#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_YAW_MATRIX) && DUKEMP_XBOX_YAW_MATRIX\n\tif (yaw_matrix_exact(m, v, s, c)) return;\n\tmatrix_t x, y, z, t;\n#endif\n','')
    assert hashlib.sha256(old.encode()).hexdigest()=='ebb43734d729c0e404d7e2c2919903e95d85bedaa5634c60540b586214412d44'
    assert hashlib.sha256(block.encode()).hexdigest()=='82e87a39e620d11d4c0719218b332464a5239b42443b88428e1edb6264da5679'
    trig=(root/'src/p3shared/trig.cpp').read_text()
    repl={'UNIT':extract((port/'include/cpu_calls.h').read_text(),'inline void cpu_unit(')+'\n#define unit_matrix(m) cpu_unit(m)',
          'ROWS':extract(src,'struct rows_t {',True),
          'SPARSE':extract(src,'static void __fastcall mult_sparse_matrix('),
          'TRIG':extract(trig,'float default_sin_d(')+'\n'+extract(trig,'float default_cos_d('),
          'OLD':old.replace('rotate_all','rotate_old',1),'BLOCK':block,
          'NEW':new.replace('rotate_all','rotate_new',1).replace('if (yaw_matrix_exact(m, v, s, c)) return;','if (yaw_matrix_exact(m, v, s, c)) { ++accepted; return; }')}
    s=(here/'host.cpp.in').read_text()
    for k,v in repl.items():s=s.replace('@'+k+'@',v)
    assert len(s)==9225 and hashlib.sha256(s.encode()).hexdigest()=='5633af898126e98b71c82bcc418600200c89dca28ddbd5729cf095584694f768'
    return s.encode()

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--llvm-dir',type=pathlib.Path,required=True)
    args=p.parse_args()
    llvm=args.llvm_dir.resolve(); source=fixture()
    for opt in ('-O0','-O2','-Os'):
        bc=subprocess.run([str(llvm/'clang++'),'-x','c++','-','-std=gnu++98','-I'+str(port/'include'),opt,'-ffp-model=strict','-ffp-contract=off','-fno-strict-aliasing','-emit-llvm','-c','-o','-'],input=source,stdout=subprocess.PIPE,check=True).stdout
        r=subprocess.run([str(llvm/'lli'),'-'],input=bc,stdout=subprocess.PIPE,check=True)
        assert r.stdout==b'PASS 11322624 checks/246144 cases/fast27008/fallback219136\n',r.stdout
        print(opt,r.stdout.decode().strip())
if __name__=='__main__':main()
