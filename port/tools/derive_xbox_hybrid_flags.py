import importlib.util,json,hashlib,subprocess,pathlib,sys,re,shlex
P=pathlib.Path
base,o2,src,ar=map(lambda x:P(x).resolve(),sys.argv[1:5]);mode=sys.argv[5]
spec=importlib.util.spec_from_file_location('source_modules',src/'port/tools/modules.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
cmds=json.loads((o2/'compile_commands.json').read_text());byout={str(P(r['output'])):r for r in cmds if 'output' in r}
need=lambda ok,msg:None if ok else (_ for _ in ()).throw(ValueError(msg))
ninja=(base/'build.ninja').read_text();rows=[];seen=set()
def normalized(p):
 b=p.read_bytes();need(b[:2]==b'\x4c\x01','not i386 COFF');return hashlib.sha256(b[:4]+bytes(4)+b[8:]).hexdigest()
for a in sorted((base/'modules').glob('*.a')):
 mod=a.stem;b=o2/'modules'/a.name
 names=subprocess.check_output([str(ar),'t',str(a)],text=True).splitlines();need(names==subprocess.check_output([str(ar),'t',str(b)],text=True).splitlines(),'archive order '+mod)
 objs=(base/'modules'/f'{mod}.txt').read_text().splitlines();need(len(objs)==len(names),'obj list count '+mod)
 for i,(member,path) in enumerate(zip(names,objs)):
  obj=P(path).resolve();rel=obj.relative_to(base).as_posix();need(member==f'{i:03}_{obj.name}','member mapping')
  r=byout[rel];unit=P(r['file']).resolve();need(unit.is_relative_to(src) and unit not in seen,'source path/collision');seen.add(unit)
  z=re.search(r'^build '+re.escape(rel)+r': [^ \n]+ '+re.escape(str(unit))+r'(?=[ |\n])',ninja,re.M);need(z is not None,'actual baseline ninja source mapping '+rel)
  isolated=base/'modules'/f'{mod}.dir'/member
  pre=m.nxdk_coff_ctors(obj,'.CRT$XCU');post=m.nxdk_coff_ctors(isolated,'ctor_'+mod+'$m')
  n=sum(len(rr) for raw,rr in pre);need(n==sum(len(rr) for raw,rr in post),'isolated ctor count '+member)
  optobj=o2/rel;opt=m.nxdk_coff_ctors(optobj,'.CRT$XCU');need(n or not opt,'new O2 ctor in original ctor-free unit')
  toks=shlex.split(r['command']);need([x for x in toks if re.fullmatch(r'-O(?:[0-3szg]|fast)',x)]==['-O2'],'actual checked O2 command flags')
  rows.append(dict(module=mod,member=member,relative_object=rel,source=str(unit),ctors=n,keep_o0=bool(n),expected_normalized_sha256=normalized(obj if n else optobj),baseline_sha=normalized(obj),o2_sha=normalized(optobj)))
need(len(rows)==595 and len(seen)==595 and sum(r['ctors'] for r in rows)==198 and sum(r['keep_o0'] for r in rows)==198,'actual 595/198 owner coverage')
if mode=='json':print(json.dumps(rows,sort_keys=True,indent=2))
elif mode=='cmake':
 print('# Private actual baseline ctor owner override; no production flags.')
 for r in rows:
  if r['keep_o0']:
   need(']==]' not in r['source'],'unsafe CMake quote')
   print('# '+r['module']+':'+r['member']+' '+r['baseline_sha'])
   print('set_property(SOURCE [==['+r['source']+']==] APPEND PROPERTY COMPILE_OPTIONS "-O0")')
else:raise ValueError('mode cmake or json')
