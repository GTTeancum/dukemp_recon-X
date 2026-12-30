import struct
import unittest
from audit_xbox_link_gc import PE, Map, compare, byte_metrics, verify_ctor_manifest, MODULES, NEEDS, R, W, X

TABLE='fixture_module_table'
RECEIPT='_duke_xbox_fixture_receipt'


def fixture(base=0x10000, extra=True):
    # Deliberately non-executable synthetic contents; PE flags only describe fixtures.
    sects=[('.text',0x1000,0x1000,0x400,R|X),('.rdata',0x2000,0x2000,0x1400,R),
           ('.data',0x4000,0x1000,0x3400,R|W)]
    if extra:sects.append(('.unused',0x5000,0x1000,0x4400,R))
    buf=bytearray(0x5400 if extra else 0x4400);p=0x80;op=p+24;sh=op+0xe0
    buf[:2]=b'MZ';struct.pack_into('<I',buf,0x3c,p);buf[p:p+4]=b'PE\0\0'
    struct.pack_into('<HHIIIHH',buf,p+4,0x14c,len(sects),0,0,0,0xe0,0x102)
    struct.pack_into('<H',buf,op,0x10b);struct.pack_into('<I',buf,op+16,0x1000)
    struct.pack_into('<3I',buf,op+28,base,0x1000,0x200)
    struct.pack_into('<2I',buf,op+56,0x6000 if extra else 0x5000,0x400)
    for i,(name,rva,size,raw,flags) in enumerate(sects):
        struct.pack_into('<8s6I2HI',buf,sh+40*i,name.encode(),size,rva,size,raw,0,0,0,0,flags)
    cursor=0;rows=[];decl=[];tables=[];moduledata=[];slot=0;loc={};manifest={}
    def va(rva):return base+rva
    def rdata(b):
        nonlocal cursor
        cursor=(cursor+3)&~3;at=cursor;cursor+=len(b)
        assert cursor<=0x2000
        buf[0x1400+at:0x1400+cursor]=b
        return va(0x2000+at)
    def string(x):return rdata(x.encode('ascii')+b'\0')
    def off(addr):return 0x1400+addr-va(0x2000)
    def symbol(name,rva,owner,seg=1):rows.append(f' {seg:04x}:{rva:08x} {name} {va(rva):08x} f {owner}')
    symbol('fixture_entry',0x1000,'fixture_start.obj')
    symbol(TABLE,0x4000,'modules_table.cpp.obj',3)
    symbol(RECEIPT,0x4400,'fixture_receipt.obj',3)
    for i,(m,name) in enumerate(MODULES.items()):
        api='FixtureApi';alias='s_'+m+'_'+api;decor='_FixtureApi'+('' if m=='p3shared' else '.'+m)
        decl.append(f'extern char {alias} __asm__("{decor}");')
        tables.extend([f'static const port_symbol_t t_{m}[] = {{',f'\t{{ "{api}", &{alias} }},','\t{ 0, 0 },','};'])
        code=0x1800+i*4;symbol(decor,code,m+':fixture_api.obj')
        sp=rdata(struct.pack('<4I',string(api),va(code),0,0))
        ptrs=[];manifest[m]=[]
        for j in range(17 if i<6 else 16):
            code=0x1020+4*slot;name2=f'fixture_ctor_{slot}';own=m+':fixture_ctor.obj'
            symbol(name2,code,own);manifest[m].append([name2,own]);slot+=1;ptrs.append(va(code))
        if i==0:ptrs.extend((0,0xffffffff))
        begin=rdata(struct.pack('<'+'I'*(len(ptrs)+2),0,*ptrs,0))
        first=begin+4;last=first+len(ptrs)*4
        dep=NEEDS.get(m);dp=string(dep) if dep is not None else 0
        np=string(name)
        struct.pack_into('<5IB3x',buf,0x3400+24*i,np,sp,first,last,dp,0)
        depstr='0' if dep is None else '"'+dep+'"'
        moduledata.append(f'\t{{ "{name}", t_{m}, FIRST({m}), LAST({m}), {depstr}, false }},')
        if i==0:loc.update(first_ctor=off(first),start_sentinel=off(begin),api_ptr=off(sp+4))
        if m=='duke_base':loc['dep_ptr']=0x3400+24*i+16
    assert slot==198
    loc.update(rdata_flags=sh+40+36,rdata_raw_ptr=sh+40+20,terminal=0x3400+12*24,receipt_va=va(0x4400))
    source='\n'.join(decl+tables+['port_module_t port_modules[] = {']+moduledata+['\t{ 0, 0, 0, 0, 0, false },','};',''])
    return buf,'\n'.join(rows),source,loc,manifest


class AuditTest(unittest.TestCase):
    def setUp(self):
        self.a,self.am,self.src,_,self.manifest=fixture();self.b,self.bm,bs,self.loc,bmanifest=fixture(0x20000,False)
        self.assertEqual(bs,self.src);self.assertEqual(bmanifest,self.manifest)
    def run_audit(self):return compare(PE(self.a),Map(self.am),PE(self.b),Map(self.bm),self.src,TABLE)
    def rejects(self):
        with self.assertRaises(ValueError):self.run_audit()
    def patch(self,key,val):struct.pack_into('<I',self.b,self.loc[key],val)
    def test_relocated_same_identities_and_footprint(self):
        proof=self.run_audit();m=byte_metrics(PE(self.a).metrics(),PE(self.b).metrics())['candidate_minus_baseline']
        self.assertEqual((proof['module_count'],proof['constructor_count']),(12,198))
        self.assertEqual(proof['receipt_roots'],{RECEIPT:'fixture_receipt.obj'})
        self.assertEqual((m['image_bytes'],m['total_raw_bytes'],m['mapped_page_estimate']),(-4096,-4096,-1))
    def test_missing_receipt(self):self.bm='\n'.join(x for x in self.bm.splitlines() if RECEIPT not in x);self.rejects()
    def test_ambiguous_receipt(self):self.bm+='\n 0003:00004404 '+RECEIPT+' 00024404 f different.obj';self.rejects()
    def test_ctor_reorder(self):
        at=self.loc['first_ctor'];a,b=struct.unpack_from('<2I',self.b,at);struct.pack_into('<2I',self.b,at,b,a);self.rejects()
    def test_ctor_count(self):self.patch('first_ctor',0);self.rejects()
    def test_ctor_unmapped(self):self.patch('first_ctor',0x7fffffff);self.rejects()
    def test_constructor_sentinel(self):self.patch('start_sentinel',1);self.rejects()
    def test_ctor_writable(self):self.patch('rdata_flags',R|W);self.rejects()
    def test_dynamic_api_pointer(self):self.patch('api_ptr',0x21804);self.rejects()
    def test_changed_map_owner(self):self.bm=self.bm.replace('client:fixture_ctor.obj','client:wrong.obj');self.rejects()
    def test_missing_exact_ctor_symbol(self):self.bm='\n'.join(x for x in self.bm.splitlines() if ' fixture_ctor_0 ' not in x);self.rejects()
    def test_dependency(self):self.patch('dep_ptr',0);self.rejects()
    def test_terminal(self):self.patch('terminal',1);self.rejects()
    def test_generated_alias(self):self.src=self.src.replace('_FixtureApi.client','_Other.client');self.rejects()
    def test_raw_overlap(self):self.patch('rdata_raw_ptr',0x400);self.rejects()
    def test_receipt_not_writable(self):self.bm=self.bm.replace('00024400 f fixture_receipt.obj','00021000 f fixture_receipt.obj');self.rejects()
    def test_independent_fixture_relocation_manifest(self):verify_ctor_manifest(self.run_audit(),self.manifest)
    def test_manifest_mismatch(self):
        self.manifest['client'][0][0]='wrong_fixture_ctor'
        with self.assertRaises(ValueError):verify_ctor_manifest(self.run_audit(),self.manifest)


if __name__=='__main__':unittest.main()
