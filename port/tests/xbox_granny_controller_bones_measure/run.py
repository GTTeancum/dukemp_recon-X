"""Detached original controller ring ownership and bone-size observer."""
import hashlib,json,pathlib,subprocess,sys,tempfile
d=pathlib.Path(__file__).resolve().parent;r=d.parents[2]
def patched(name,overlay):
    s=(r/name).read_text()
    for c in json.loads((r/'port'/overlay).read_text())['changes']:
        for f,a,b,*n in c.get('edits',[]):
            if f==name:
                assert s.count(a)==(n or [1])[0]
                s=s.replace(a,b)
    return s
owned=patched('src/granny/owned_pointer.h','overlay.json')
owner_list=patched('src/granny/owner_list.h','overlay.json')
assert hashlib.sha256(owned.encode()).hexdigest()=='103dc3fb949a601eb2a179f01fbcbc035fc102fb52da382a64ffc881b888ca8a'
assert hashlib.sha256(owner_list.encode()).hexdigest()=='2a789643007e9297a3acf79cc053b765665d06b81c5b1a0dbe04a59c38b74560'
pre=(d/'prefix.cpp').read_text().replace('#include "granny/owner_list.h"\n',owner_list+'\n')
stub=(d/'stub.cpp').read_text()
name='xbox_granny_controller_bones_measure_overlay.json'
new=patched('src/granny/controller.cpp',name)
edits=json.loads((r/'port'/name).read_text())['changes'][0]['edits']
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE) && DUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE\n'
a,b=edits[0][1:];block=b[len(a+guard):-len('#endif\n')]
assert hashlib.sha256(block.encode()).hexdigest()=='d3ff84b162256304250dad088455a7fd9e5386803f9234f61304e5deafc87a1a'
u='\tcbo_note(0,0,true,0,Skeletons.GetCount(),(uint32_t)GetCurrentThreadId());\n'
v='\tcbo_note(3,0,true,Skeletons.GetCount(),0,(uint32_t)GetCurrentThreadId());\n'
wrap=lambda s:guard+s+'#endif\n'
i=new.index('bool controller::Add(');j=new.index('bool controller::AddAffector(',i)
body=new[i:j]
fixture=pre+owned+'\n'+stub+'\n'+guard+block.replace('#include "port.h"\n','')+'#endif\n'+body+'\ncontroller::controller(){\n'+wrap(u)+'}\ncontroller::~controller(){\n'+wrap(v)+'}\n'+(d/'suffix.cpp').read_text()
assert len(fixture.encode())==20553 and hashlib.sha256(fixture.encode()).hexdigest()=='a2aea0abbd32a19bdd6f987a24f606c376450e2ab811252fdbf1830fb6f24d81',(len(fixture.encode()),hashlib.sha256(fixture.encode()).hexdigest())
compiler=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'clang++');lli=compiler.with_name('lli')
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2','s'):
        for arm in (0,1):
            p=pathlib.Path(tmp)/f'fixture-{opt}-{arm}.bc'
            subprocess.run([str(compiler),'-x','c++','-std=gnu++98','-fms-extensions','-O'+opt,'-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing','-fwrapv','-I'+str(r/'src'),'-I'+str(r/'port/include'),'-DDUKEMP_XBOX=1',f'-DDUKEMP_XBOX_GRANNY_CONTROLLER_BONES_MEASURE={arm}','-emit-llvm','-c','-o',str(p),'-'],input=fixture,text=True,check=True)
            subprocess.run([str(lli),str(p)],check=True)
