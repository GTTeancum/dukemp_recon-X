#!/usr/bin/env python3
"""Static PE32/map/module audit for a separate OPT:REF link; never runs a guest."""
import argparse
import json
import re
import struct
from pathlib import Path

PAGE = 4096
R, W, X = 0x40000000, 0x80000000, 0x20000000
MODULES = {'client':'sys/client', 'ds8':'sys/ds8', 'duke_base':'duke/sys/duke_base',
           'gl':'sys/gl', 'input':'sys/input', 'loaders':'sys/loaders', 'p3shared':'p3shared',
           'pmd':'sys/pmd', 'prism3d':'', 'psm':'sys/psm', 'skmod':'sys/skmod', 'granny':'granny'}
NEEDS = {'duke_base':'sys/pmd', 'skmod':'granny'}
RECEIPT = re.compile(r'_?duke_xbox_[A-Za-z0-9_]*_receipt(?:\.[A-Za-z0-9_]+)?\Z')


def need(ok, what):
    if not ok:
        raise ValueError(what)


def power2(n):
    return n > 0 and not (n & (n-1))


def no_overlap(spans, what):
    end = 0
    for a, b in sorted(spans):
        need(0 <= a < b and a >= end, 'overlapping or invalid '+what)
        end = b


def page_count(spans):
    pages = end = 0
    for a,b in sorted((a//PAGE,(b+PAGE-1)//PAGE) for a,b in spans if a < b):
        pages += max(0,b-max(a,end))
        end = max(end,b)
    return pages


class PE:
    def __init__(self, data):
        self.data = data
        need(len(data)>=64 and data[:2]==b'MZ','DOS header')
        p, = struct.unpack_from('<I',data,0x3c)
        need(p>=64 and p+24<=len(data) and data[p:p+4]==b'PE\0\0','PE signature')
        machine,n,_,_,_,oplen,_=struct.unpack_from('<HHIIIHH',data,p+4)
        op=p+24
        need(machine==0x14c and 1<=n<=96 and oplen>=96 and op+oplen+40*n<=len(data),'i386 PE header extent')
        need(struct.unpack_from('<H',data,op)[0]==0x10b,'not PE32')
        self.entry=struct.unpack_from('<I',data,op+16)[0]
        self.base,sa,fa=struct.unpack_from('<3I',data,op+28)
        self.image,self.headers=struct.unpack_from('<2I',data,op+56)
        need(power2(sa) and power2(fa) and self.base+self.image<=0x100000000
             and op+oplen+40*n<=self.headers<=len(data) and self.headers<=self.image,'PE extent/alignment')
        self.sections=[]
        virtual=[]; raw=[]
        for i in range(n):
            name,vs,va,rs,rp,_,_,_,_,flags=struct.unpack_from('<8s6I2HI',data,op+oplen+40*i)
            name=name.split(b'\0',1)[0].decode('ascii')
            extent=max(vs,rs)
            need(bool(name) and va%sa==0 and va+extent<=self.image,'mapped section extent '+name)
            if extent:
                need(va>=self.headers,'section over PE headers')
                virtual.append((va,va+extent))
            if rs:
                need(rp>=self.headers and rp%fa==0 and rp+rs<=len(data),'raw section extent '+name)
                raw.append((rp,rp+rs))
            self.sections.append(dict(index=i,name=name,virt=vs,rva=va,raw=rs,file=rp,flags=flags,extent=extent))
        no_overlap(virtual,'virtual PE sections'); no_overlap(raw,'raw PE sections')
        need(self.section(self.base+self.entry,1)['flags'] & X,'non-executable PE entry')

    def section(self, va, size):
        need(type(va) is int and type(size) is int and size>0 and self.base<=va
             and va+size<=self.base+self.image,'unmapped VA')
        rva=va-self.base
        matches=[s for s in self.sections if s['rva']<=rva and rva+size<=s['rva']+s['extent']]
        need(len(matches)==1,'VA not in exactly one section')
        return matches[0]

    def read(self, va, size):
        s=self.section(va,size);off=va-self.base-s['rva']
        need(s['flags']&R and off+size<=s['raw'],'value not in readable initialized PE section')
        return self.data[s['file']+off:s['file']+off+size]

    def cstr(self, va):
        s=self.section(va,1);off=va-self.base-s['rva']
        need(s['flags']&R and off<s['raw'],'string outside initialized section')
        data=self.data[s['file']+off:s['file']+min(s['raw'],off+256)]
        end=data.find(b'\0');need(end>=0,'unterminated PE name')
        val=data[:end].decode('ascii')
        need(all(' '<=c<='~' for c in val),'nonprintable PE name')
        return val

    def words(self, va, count):
        return struct.unpack('<'+'I'*count,self.read(va,4*count)) if count else ()

    def metrics(self):
        s=self.sections
        return dict(file_bytes=len(self.data),image_bytes=self.image,header_bytes=self.headers,
            total_virtual_bytes=sum(v['virt'] for v in s),total_raw_bytes=sum(v['raw'] for v in s),
            virtual_page_estimate=page_count([(0,self.headers)]+[(v['rva'],v['rva']+v['virt']) for v in s]),
            mapped_page_estimate=page_count([(0,self.headers)]+[(v['rva'],v['rva']+v['extent']) for v in s]),
            sections=[dict(index=v['index'],name=v['name'],rva=v['rva'],virtual_bytes=v['virt'],raw_bytes=v['raw'],
                           flags=f"{v['flags']:08x}",mapped_pages=page_count([(v['rva'],v['rva']+v['extent'])])) for v in s])


class Map:
    def __init__(self, text):
        self.by_name={};self.by_addr={}
        for line in text.splitlines():
            f=line.split()
            if len(f)<4 or not re.fullmatch(r'[0-9A-Fa-f]{4}:[0-9A-Fa-f]{8}',f[0]) or not re.fullmatch(r'[0-9A-Fa-f]{8,16}',f[2]):
                continue
            name,addr=f[1],int(f[2],16)
            f=f[3:]
            while f and f[0] in {'f','i'}:
                f=f[1:]
            if not f or addr>0xffffffff:
                continue
            owner=' '.join(f)
            self.by_name.setdefault(name,set()).add((addr,owner))
            self.by_addr.setdefault(addr,set()).add((name,owner))
        need(bool(self.by_name),'no LLD map symbols parsed')

    def named(self,name):
        matches=self.by_name.get(name,set())
        need(len(matches)==1,'missing/ambiguous exact map symbol '+name)
        return next(iter(matches))

    def identity(self,addr):
        vals=sorted(self.by_addr.get(addr,set()))
        need(bool(vals),'unresolved exact map address '+hex(addr))
        return vals


def generated(text):
    declarations=re.findall(r'^extern char (s_\w+) __asm__\("([^"\\]+)"\);$',text,re.M)
    aliases=dict(declarations);need(len(aliases)==len(declarations),'duplicate generated alias')
    tables={};used=set()
    for m,body in re.findall(r'^static const port_symbol_t t_(\w+)\[\] = \{\n(.*?)^\};$',text,re.M|re.S):
        need(m in MODULES and m not in tables,'unexpected/duplicate symbol table')
        lines=[line.strip() for line in body.splitlines() if line.strip()]
        need(bool(lines) and lines[-1]=='{ 0, 0 },','missing generated symbol sentinel')
        pairs=[];seen=set()
        for line in lines[:-1]:
            z=re.fullmatch(r'\{\s*"(\w+)",\s*&(s_\w+)\s*\},',line)
            need(z is not None,'unparsed generated symbol line')
            api,a=z.groups();need(api not in seen and a in aliases and a not in used,'duplicate/unresolved dynamic API')
            seen.add(api);used.add(a);pairs.append((api,aliases[a]))
        tables[m]=pairs
    need(set(tables)==set(MODULES) and used==set(aliases),'generated symbol table coverage')
    rows=re.findall(r'^port_module_t port_modules\[\] = \{\n(.*?)^\};$',text,re.M|re.S)
    need(len(rows)==1,'missing generated module table')
    lines=[line.strip() for line in rows[0].splitlines() if line.strip()]
    need(len(lines)==13 and lines[-1]=='{ 0, 0, 0, 0, 0, false },','generated module extent')
    out=[];seen=set()
    for line in lines[:-1]:
        z=re.fullmatch(r'\{\s*"([^"\\]*)",\s*t_(\w+),\s*FIRST\((\w+)\),\s*LAST\((\w+)\),\s*(?:"([^"\\]*)"|0),\s*false\s*\},',line)
        need(z is not None,'unparsed generated module row')
        name,m,f,l,dep=z.groups()
        need(m in MODULES and m not in seen and m==f==l and name==MODULES[m]
             and dep==NEEDS.get(m),'wrong original module/dependency')
        seen.add(m);out.append((m,name,dep,tables[m]))
    need(seen==set(MODULES),'module coverage')
    return out


def image_audit(pe, mp, spec, table_symbol, root_names):
    t,owner=mp.named(table_symbol)
    need(re.search(r'(^|[:/\\])modules_table\.cpp\.obj(?:$|\s)',owner) is not None,'module table unexpected owner')
    need(pe.section(t,24*13)['flags']&W,'module table not writable')
    modules=[];count=0
    for i,(key,name,dep,apis) in enumerate(spec):
        np,sp,first,last,dp,isopen=struct.unpack('<5IB3x',pe.read(t+i*24,24))
        need(np and sp and pe.cstr(np)==name and ((pe.cstr(dp) if dp else None)==dep)
             and isopen==0,'wrong module row '+key)
        exports=[]
        for j,(api,decorated) in enumerate(apis):
            sn,addr=pe.words(sp+8*j,2)
            want,where=mp.named(decorated)
            need(sn and addr and pe.cstr(sn)==api and addr==want and where!='<absolute>', 'dynamic symbol mismatch '+key+':'+api)
            pe.section(addr,1)
            exports.append(dict(api=api,symbol=decorated,owner=where))
        need(pe.words(sp+8*len(apis),2)==(0,0),'dynamic symbol sentinel '+key)
        need(first>=4 and first%4==last%4==0 and first<=last and (last-first)%4==0
             and (last-first)//4<=4096,'constructor range '+key)
        section=pe.section(first-4,last-first+8)
        need(section['flags']&R and not section['flags']&(W|X),'constructor scope not read-only '+key)
        need(pe.words(first-4,1)==pe.words(last,1)==(0,),'constructor sentinels '+key)
        ctors=[];actual=0
        for v in pe.words(first,(last-first)//4):
            if v in (0,0xffffffff):
                ctors.append(dict(skipped=f'{v:08x}'))
            else:
                need(pe.section(v,1)['flags']&X,'non-executable constructor '+key)
                identity=mp.identity(v)
                need(any(where!='<absolute>' and not sym.startswith('.') for sym,where in identity),'constructor owner missing '+key)
                ctors.append(dict(identity=identity));actual+=1
        count+=actual
        modules.append(dict(module=key,name=name,needs=dep,exports=exports,constructor_count=actual,constructor_slots=ctors))
    need(pe.read(t+12*24,24)==b'\0'*24,'module table terminal record')
    need(len(modules)==12 and count==198,'expected 12 modules and 198 constructor pointers; got '+str((len(modules),count)))
    roots={}
    for name in root_names:
        v,where=mp.named(name)
        s=pe.section(v,4)
        need(s['flags']&W and not s['flags']&X and where!='<absolute>','receipt not ordinary writable memory '+name)
        roots[name]=where
    return dict(table_owner=owner,entry_identity=mp.identity(pe.base+pe.entry),
                module_count=len(modules),constructor_count=count,modules=modules,receipt_roots=roots)


def compare(base,bmap,candidate,cmap,source,table_symbol,extra_roots=()):
    spec=generated(source)
    detected={n for n in bmap.by_name if RECEIPT.fullmatch(n)}
    candidate_detected={n for n in cmap.by_name if RECEIPT.fullmatch(n)}
    roots=sorted(detected|set(extra_roots))
    need(bool(roots),'no named telemetry roots specified or detected')
    missing=sorted(set(roots)-set(cmap.by_name));need(not missing,'missing receipt roots: '+', '.join(missing))
    need(detected==candidate_detected,'candidate named receipt set differs')
    a=image_audit(base,bmap,spec,table_symbol,roots)
    b=image_audit(candidate,cmap,spec,table_symbol,roots)
    need(a['table_owner']==b['table_owner'],'module table owner changed')
    need(a['entry_identity']==b['entry_identity'],'native PE entry identity changed')
    need(a['receipt_roots']==b['receipt_roots'],'receipt owner changed')
    for x,y in zip(a['modules'],b['modules']):
        need(x==y,'module exports or constructor slot identity/order differs: '+x['module'])
    return a


def verify_ctor_manifest(proof, expected):
    """Optional independently collected isolated COFF relocation identities, in member order."""
    need(isinstance(expected,dict) and set(expected)==set(MODULES),'COFF constructor manifest module coverage')
    for mod in proof['modules']:
        actual=[slot['identity'] for slot in mod['constructor_slots'] if 'identity' in slot]
        want=expected[mod['module']]
        need(isinstance(want,list) and len(want)==len(actual)==mod['constructor_count'],'COFF constructor manifest count '+mod['module'])
        for i,(row,identities) in enumerate(zip(want,actual)):
            need(isinstance(row,list) and len(row)==2 and all(isinstance(x,str) and x for x in row)
                 and tuple(row) in identities,'COFF constructor manifest mismatch '+mod['module']+':'+str(i))


def byte_metrics(a,b):
    d={k:b[k]-a[k] for k in ('file_bytes','image_bytes','header_bytes','total_virtual_bytes',
        'total_raw_bytes','virtual_page_estimate','mapped_page_estimate')}
    def byname(m,name,key):return sum(s[key] for s in m['sections'] if s['name']==name)
    names=sorted({s['name'] for m in (a,b) for s in m['sections']})
    return dict(candidate_minus_baseline=d,section_deltas=[dict(name=n,
        virtual_bytes=byname(b,n,'virtual_bytes')-byname(a,n,'virtual_bytes'),
        raw_bytes=byname(b,n,'raw_bytes')-byname(a,n,'raw_bytes')) for n in names],
        baseline=a,candidate=b)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for opt in ('baseline-pe','baseline-map','candidate-pe','candidate-map','modules-source'):
        p.add_argument('--'+opt,type=Path,required=True)
    p.add_argument('--module-table-symbol',required=True,help='exact decorated table symbol from original table object llvm-nm')
    p.add_argument('--receipt-root',action='append',default=[],help='additional exact named existing ordinary receipt symbol')
    p.add_argument('--ctor-manifest',type=Path,help='independently observed ordered COFF relocation [symbol,owner] tuples by module')
    a=p.parse_args();metrics=None
    try:
        base=PE(a.baseline_pe.read_bytes());cand=PE(a.candidate_pe.read_bytes())
        metrics=byte_metrics(base.metrics(),cand.metrics())
        proof=compare(base,Map(a.baseline_map.read_text(encoding='utf-8')),cand,
                      Map(a.candidate_map.read_text(encoding='utf-8')),a.modules_source.read_text(encoding='utf-8'),
                      a.module_table_symbol,a.receipt_root)
        if a.ctor_manifest is not None:
            verify_ctor_manifest(proof,json.loads(a.ctor_manifest.read_text(encoding='utf-8')))
        proof['independent_coff_manifest_checked']=a.ctor_manifest is not None
        result=dict(status='PASS_STATIC_DIAGNOSTIC_ONLY',metrics=metrics,proof=proof)
        code=0
    except (ValueError,OSError,struct.error) as e:
        result=dict(status='HOLD',error=str(e),metrics=metrics);code=2
    result['scope']='PE section page estimates only; not actual physical memory, native execution, source-equivalence or campaign acceptance'
    print(json.dumps(result,sort_keys=True,indent=2));return code

if __name__=='__main__':raise SystemExit(main())
