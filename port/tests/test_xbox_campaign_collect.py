import copy,hashlib,json,struct,tempfile,unittest
from pathlib import Path
from xbox_campaign_plan import build
from xbox_campaign_collect import CaptureLog,collect,source_log,pair,KEY,LOG,PC
from xbox_campaign_validate import PLAN_SHA,validate

MENU='00:00:00 : script ui/scripts/scr_mmenu.sc read OK'
HUD='00:00:01 : script ui/scripts/scr_hud.sc read OK'
AVATAR='00:00:01 : <game_base_proc> avatar spawned. spawning camera and attaching client view...'
def load(m):return f"00:00:01 : <game_base_proc> server_load('{m}', 0x0) : loaded. [n: '{m}' w: '{m}']"
def alloc(m):return f"00:00:01 : <game_base_proc> world_alloc('{m}') : allocated. [n:'{m}' w:'{m}']"

def log_payload(messages):
    total=len(messages);h=list(LOG)+[2*total,total,(total-1)%16 if total else 0,16]
    data=bytearray(4136);struct.pack_into('<10I',data,0,*h)
    for i,text in enumerate(messages,1):
        if i<max(1,total-15):continue
        if isinstance(text,tuple):text,tr=text
        else:tr=0
        raw=text.encode('ascii');assert len(raw)<=243 and tr in (0,1)
        o=40+256*((i-1)%16);struct.pack_into('<III',data,o,i,len(raw),tr);data[o+12:o+12+len(raw)]=raw
    return {'before':h,'words':list(struct.unpack('<1034I',data)),'after':list(h)}

def keyboard(seq=4,reports=2,down=0,up=0,pc=0,last_type=0,uid=1,attached=1,dropped=0):
    return list(KEY)+[seq,2,uid,2,3,attached,reports,down,up,dropped,0,pc,last_type,0]
def same(w):return {'before':list(w),'after':list(w)}

class CollectorFixtureTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        self.plan=(json.dumps(build(Path(__file__).with_name('play.py')),sort_keys=True,indent=2)+'\n').encode()
        self.assertEqual(hashlib.sha256(self.plan).hexdigest(),PLAN_SHA)
        self.header={'type':'run','schema':'dukemp-xbox-campaign-run-v1','fixture':True,'plan_sha256':PLAN_SHA,'run_id':'fixture-no-game',
            'build':{'mode':'normal_campaign','launch_args':[],'commit':'1'*40,'xbe_sha256':'2'*64,'iso_sha256':'3'*64},
            'transport':'xemu_usb_hid','difficulty':1,'start':'new_game','storage':'fresh_test'}
        self.writer=CaptureLog(self.root,self.header);self.addCleanup(self.writer.close)
    def add(self,k,p):return self.writer.record(k,p)
    def read(self):
        self.writer.log.flush();return [json.loads(x) for x in (self.root/'capture.jsonl').read_text().splitlines()]
    def result(self,r=None):return collect(self.plan,self.read() if r is None else r,self.root,fixture=True)
    def assert_held(self,out):
        r=validate(self.plan,out,self.root,fixture=True);self.assertEqual(r['passed'],0);self.assertFalse(r['accepted']);self.assertEqual(out[-1]['status'],'held')
        self.assertFalse(any(x.get('phase') in {'playable','objective','exit','credits'} for x in out))
    def tap(self,after=None,code='ret'):
        self.add('keyboard',same(keyboard()))
        self.add('qmp_key',{'qcode':code,'hold_time':160,'response':{'return':{},'id':'fixture'}})
        self.add('keyboard',same(after if after is not None else keyboard(8,4,1,1,PC[code],1)))
    def loaded(self,m='e01_intro'):
        self.add('source_log',log_payload([MENU,load(m),alloc(m),AVATAR,HUD]))
    def test_proper_stable_raw_log_and_key_still_held(self):
        self.tap();self.loaded();out=self.result();self.assert_held(out)
        inp=[x for x in out if x['type']=='input'];obs=[x for x in out if x['type']=='observation']
        self.assertEqual(len(inp),1);self.assertEqual((inp[0]['action'],inp[0]['code'],inp[0]['actual_counter_delta']),('up',28,[1,1]))
        self.assertEqual(len(obs),1);self.assertEqual(obs[0]['ordinal'],1);self.assertTrue(obs[0]['source']['loaded']);self.assertTrue(obs[0]['source']['new_game_origin_unproven'])
        self.assertEqual(obs[0]['input_seq_end'],1);self.assertEqual(out[-1]['raw_facts']['hud_script_read']['serial'],5)
        with self.assertRaises(ValueError):collect(self.plan,self.read(),self.root)
    def test_original_modifier_and_function_key_receipts(self):
        # Isolated segments avoid reusing a previous key's cumulative counters.
        expected={'ctrl':0x1d,'alt':0x38,'ctrl_r':0x9d,'f1':0x3b,
                  'f5':0x3f,'f9':0x43,'f10':0x44,'backspace':0x0e,
                  'kp_1':0x4f,'kp_0':0x52}
        for qcode,pc in expected.items():
            with self.subTest(qcode=qcode):
                self.assertEqual(PC[qcode],pc)
                for observed,accepted in ((pc,True),(28,False)):
                    with tempfile.TemporaryDirectory() as d:
                        root=Path(d)
                        writer=CaptureLog(root,self.header)
                        try:
                            writer.record('keyboard',same(keyboard()))
                            writer.record('qmp_key',{'qcode':qcode,'hold_time':160,'response':{'return':{},'id':'fixture'}})
                            writer.record('keyboard',same(keyboard(8,4,1,1,observed,1)))
                        finally:writer.close()
                        out=collect(self.plan,[json.loads(x) for x in (root/'capture.jsonl').read_text().splitlines()],root,fixture=True)
                        result=validate(self.plan,out,root,fixture=True)
                        self.assertEqual(result['passed'],0);self.assertFalse(result['accepted'])
                        inputs=[x for x in out if x['type']=='input']
                        self.assertEqual(len(inputs),int(accepted))
                        if accepted:self.assertEqual((inputs[0]['code'],inputs[0]['actual_counter_delta']),(pc,[1,1]))
                        else:self.assertTrue(out[-1]['raw_facts']['input_issues'])
    def test_wrong_route_no_advance(self):
        self.tap();self.loaded('e01p01_a01');out=self.result();self.assert_held(out);self.assertFalse(any(x['type']=='observation' for x in out))
    def test_ambiguous_guest_key(self):
        self.tap(keyboard(12,6,2,2,28,1));out=self.result();self.assert_held(out)
        self.assertFalse(any(x['type']=='input' for x in out));self.assertIn('unmatched/ambiguous',out[-1]['raw_facts']['input_issues'][0])
    def test_wrong_key_release(self):
        self.tap(keyboard(8,4,1,1,PC['up'],1));out=self.result();self.assert_held(out);self.assertFalse(any(x['type']=='input' for x in out))
    def test_reset_stops_segment(self):
        self.tap();self.loaded();self.add('keyboard',same(keyboard(0,0,0,0,uid=0,attached=0)))
        self.add('source_log',log_payload([MENU]));self.add('qmp_key',{'qcode':'up','hold_time':160,'response':{'return':{}}})
        out=self.result();self.assert_held(out);self.assertIn('reset',out[-1]['blocker']);self.assertEqual(out[-1]['raw_facts']['guest_confirmed_key_releases'],1)
        self.assertEqual(out[-1]['raw_facts']['source_log_serial'],5)
    def test_log_reset_stops_segment(self):
        self.loaded();self.add('source_log',log_payload([MENU]));self.add('source_log',log_payload([MENU,load('e01_intro'),alloc('e01_intro')]))
        out=self.result();self.assert_held(out);self.assertIn('log serial reset',out[-1]['blocker']);self.assertEqual(sum(x['type']=='observation' for x in out),1)
    def test_bad_artifact_digest(self):
        ref=self.add('source_log',log_payload([MENU]));(self.root/ref['path']).write_text('{}')
        with self.assertRaises(ValueError):self.result()
    def test_unstable_log(self):
        p=log_payload([MENU]);p['after'][6]+=2;self.add('source_log',p)
        with self.assertRaises(ValueError):self.result()
    def test_ring_overwrite_gap_explicit(self):
        p=log_payload(['fixture line %d'%i for i in range(20)]);total,rows=source_log(p)
        self.assertEqual((total,len(rows),min(rows),max(rows)),(20,16,5,20));self.add('source_log',p)
        out=self.result();self.assert_held(out);self.assertEqual(out[-1]['raw_facts']['source_log_gaps'],4)
    def test_changed_serial_rejected(self):
        self.add('source_log',log_payload([MENU]));self.add('source_log',log_payload(['different fixture text']))
        with self.assertRaises(ValueError):self.result()
    def test_transport_failure_no_guest_claim(self):
        self.add('keyboard',same(keyboard()));self.add('qmp_key',{'qcode':'ret','hold_time':160,'response':{'error':{'class':'Fixture'}}})
        out=self.result();self.assert_held(out);self.assertFalse(any(x['type']=='input' for x in out))
    def test_diagnostic_header_rejected(self):
        r=self.read();r[0]['run']['build']['launch_args']=['-map','e01_intro']
        with self.assertRaises(ValueError):self.result(r)
    def test_capture_serial_gap_rejected(self):
        self.add('source_log',log_payload([MENU]));r=self.read();r[1]['serial']=2
        with self.assertRaises(ValueError):self.result(r)

if __name__=='__main__':unittest.main()
