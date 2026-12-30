import copy, hashlib, json, tempfile, unittest
from pathlib import Path
from xbox_campaign_plan import build
from xbox_campaign_validate import validate, PLAN_SHA

class CampaignValidatorTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        self.plan=(json.dumps(build(Path(__file__).with_name('play.py')),sort_keys=True,indent=2)+'\n').encode()
        self.assertEqual(hashlib.sha256(self.plan).hexdigest(),PLAN_SHA)
        self.rows=json.loads(self.plan)['checkpoints']
        self.records=[];self.seq=0;self.run='fixture-segment-1';self.oid=0
        self.source=self.file('fixture-source.json',b'{"fixture":true}')
        self.frame=self.file('fixture-frame.bin',b'synthetic placeholder, NOT a guest image')
        self.saved=self.file('fixture-save.bin',b'synthetic placeholder, NOT a game save')
        self.build={'mode':'normal_campaign','launch_args':[],'commit':'1'*40,'xbe_sha256':'2'*64,'iso_sha256':'3'*64}
        self.header('new_game','fresh_test')
        for ordinal,row in enumerate(self.rows,1):
            k=row['exit_kind'];a=self.input()
            c={'type':'checkpoint','run_id':self.run,'ordinal':ordinal,'map':row['map'],'status':'pass','observed_next_map':row['next_map'],'input_seq_range':[a,a],'objective_observations':[]}
            if ordinal==1:c['new_game_observation']=self.obs(ordinal,'new_game',{'action':'new_game','difficulty':1},menu=True)
            c['entered_observation']=self.obs(ordinal,'entered',{'loaded':True})
            if k!='intro':c['playable_observation']=self.obs(ordinal,'playable',{'player_alive':True,'hud_visible':True,'controls_ready':True})
            for kind,count in row['objective_type_counts'].items():c['objective_observations'].append(self.obs(ordinal,'objective',{'objective_kind':kind,'objective_result':'completed','objective_count':count}))
            s={'transition_kind':k,'next_map':row['next_map']}
            if k=='credits':
                s['credits_finished']=True;c['exit_observation']=self.obs(ordinal,'credits',s);c['menu_observation']=self.obs(ordinal,'menu',{'mode':6,'visible':True},menu=True)
            else:c['exit_observation']=self.obs(ordinal,'exit',s)
            self.records.append(c)
            if ordinal==1:
                i=self.input();o=self.obs(1,'save',{'save_ok':True})
                self.records.append({'type':'save','run_id':self.run,'id':'s1','ordinal':1,'observation':o,'input_seq':i,'save_artifact':self.saved})
                self.run='fixture-segment-2';self.header('load_from_previous','verified_save','s1')
                i=self.input();o=self.obs(1,'resume',{'load_ok':True})
                self.records.append({'type':'load','run_id':self.run,'save_id':'s1','observation':o,'input_seq':i,'save_sha256':self.saved['sha256']})
    def file(self,name,data):
        (self.root/name).write_bytes(data);return {'path':name,'sha256':hashlib.sha256(data).hexdigest()}
    def header(self,start,storage,previous=None):
        r={'type':'run','schema':'dukemp-xbox-campaign-run-v1','plan_sha256':PLAN_SHA,'fixture':True,'run_id':self.run,'build':copy.deepcopy(self.build),'transport':'xemu_usb_hid','difficulty':1,'start':start,'storage':storage}
        if previous:r['previous_save_id']=previous
        self.records.append(r)
    def input(self):
        self.seq+=1;self.records.append({'type':'input','run_id':self.run,'seq':self.seq,'monotonic_ms':self.seq,'control':'key','action':'down','code':28,'transport_ack':True,'guest_observed':True,'input_receipt':self.source});return self.seq
    def obs(self,ordinal,phase,source,menu=False):
        self.oid+=1;i='fixture-obs-'+str(self.oid);self.records.append({'type':'observation','run_id':self.run,'id':i,'ordinal':ordinal,'phase':phase,'map':None if menu else self.rows[ordinal-1]['map'],'source':source,'native':{'pool_valid':True,'available_pages':1,'frame_count':1},'source_receipt':self.source,'frame':self.frame,'input_seq_end':self.seq});return i
    def verify(self,r=None,fixture=True):return validate(self.plan,self.records if r is None else r,self.root,fixture=fixture)
    def cp(self,r,n):return next(x for x in r if x['type']=='checkpoint' and x['ordinal']==n)
    def rejects(self,mutate):
        r=copy.deepcopy(self.records);mutate(r)
        with self.assertRaises((ValueError,KeyError,TypeError,OSError)):self.verify(r)
    def test_complete_fixture_is_never_accepted(self):
        v=self.verify();self.assertEqual((v['passed'],v['required'],v['verified_resumes']),(80,80,1));self.assertTrue(v['complete_shape']);self.assertFalse(v['accepted'])
        with self.assertRaises(ValueError):self.verify(fixture=False)
    def test_incomplete(self):
        v=self.verify(self.records[:self.records.index(self.cp(self.records,80))]);self.assertEqual(v['passed'],79);self.assertFalse(v['complete_shape']);self.assertFalse(v['accepted'])
    def test_diagnostic_mode(self):self.rejects(lambda r:r[0]['build'].update(mode='direct_map'))
    def test_diagnostic_args(self):self.rejects(lambda r:r[0]['build'].update(launch_args=['-map','e01p01_a01']))
    def test_skip(self):self.rejects(lambda r:r.remove(self.cp(r,2)))
    def test_missing_observation(self):self.rejects(lambda r:self.cp(r,2).update(entered_observation='missing'))
    def test_no_guest_observed_input(self):self.rejects(lambda r:[x.update(guest_observed=False) for x in r if x['type']=='input'])
    def test_missing_menu(self):self.rejects(lambda r:self.cp(r,80).pop('menu_observation'))
    def test_wrong_saved_digest(self):self.rejects(lambda r:next(x for x in r if x['type']=='load').update(save_sha256='f'*64))
    def test_bad_artifact(self):
        (self.root/'fixture-source.json').write_bytes(b'changed');self.assertRaises(ValueError,self.verify)
    def test_objective_missing(self):
        n=next(i for i,row in enumerate(self.rows,1) if row['objective_type_counts']);self.rejects(lambda r:self.cp(r,n).update(objective_observations=[]))
    def test_final_map_playable_required(self):self.rejects(lambda r:self.cp(r,80).pop('playable_observation'))
    def test_final_controls_required(self):self.rejects(lambda r:self.cp(r,80).pop('input_seq_range'))
    def test_input_artifact_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='input').pop('input_receipt'))
    def test_new_game_before_entry(self):
        def reverse(r):
            c=self.cp(r,1);a=next(i for i,x in enumerate(r) if x.get('id')==c['new_game_observation']);b=next(i for i,x in enumerate(r) if x.get('id')==c['entered_observation']);r[a],r[b]=r[b],r[a]
        self.rejects(reverse)

    def test_future_observation_early(self):
        def move(r):
            c=self.cp(r,2);x=next(x for x in r if x.get('id')==c['entered_observation']);r.remove(x);r.insert(r.index(self.cp(r,1)),x)
        self.rejects(move)
    def test_control_before_previous_exit(self):
        def borrow(r):
            c=self.cp(r,2);previous=self.cp(r,1);exit_record=next(x for x in r if x.get('id')==previous['exit_observation']);exit_record['input_seq_end']=c['input_seq_range'][0]
        self.rejects(borrow)

if __name__=='__main__':unittest.main()
