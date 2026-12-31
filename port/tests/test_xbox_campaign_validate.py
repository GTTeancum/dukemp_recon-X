import copy, hashlib, json, tempfile, unittest
from pathlib import Path
from xbox_campaign_plan import build
from xbox_campaign_validate import validate, PLAN_SHA, valid_save_path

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
        self.build={'mode':'normal_campaign','launch_args':[],'commit':'1'*40,'xbe_sha256':'2'*64,'iso_sha256':'3'*64}
        self.hdd='fixture-private-test-hdd';self.late=False
        self.header('new_game','fresh_test')
        for ordinal,row in enumerate(self.rows,1):
            k=row['exit_kind'];a=self.input()
            c={'type':'checkpoint','run_id':self.run,'ordinal':ordinal,'map':row['map'],'status':'pass','observed_next_map':row['next_map'],'input_seq_range':[a,a],'objective_observations':[]}
            if ordinal==1:c['new_game_observation']=self.obs(ordinal,'new_game',{'action':'new_game','difficulty':1},menu=True)
            c['entered_observation']=self.obs(ordinal,'entered',{'loaded':True})
            if k!='intro':c['playable_observation']=self.obs(ordinal,'playable',{'player_alive':True,'hud_visible':True,'controls_ready':True})
            if ordinal==2 or (row['map'].startswith('e08') and not self.late):
                if row['map'].startswith('e08'):self.late=True
                c['playable_observation'],a=self.cold_roundtrip(ordinal)
                c.update(run_id=self.run,input_seq_range=[a,a])
            for kind,count in row['objective_type_counts'].items():c['objective_observations'].append(self.obs(ordinal,'objective',{'objective_kind':kind,'objective_result':'completed','objective_count':count}))
            state={'transition_kind':k,'next_map':row['next_map']}
            if k=='credits':
                state['credits_finished']=True;c['exit_observation']=self.obs(ordinal,'credits',state);c['menu_observation']=self.obs(ordinal,'menu',{'mode':6,'visible':True},menu=True)
            else:c['exit_observation']=self.obs(ordinal,'exit',state)
            self.records.append(c)
    def file(self,name,data):
        (self.root/name).write_bytes(data);return {'path':name,'sha256':hashlib.sha256(data).hexdigest()}
    def jfile(self,name,data):return self.file(name,(json.dumps(data,sort_keys=True)+'\n').encode())
    def header(self,start,storage,previous=None,cold=None):
        att=self.jfile(self.run+'-attach.json',{'kind':'hdd-attachment','run_id':self.run,'hdd_id':self.hdd})
        r={'type':'run','schema':'dukemp-xbox-campaign-run-v1','plan_sha256':PLAN_SHA,'fixture':True,'run_id':self.run,'build':copy.deepcopy(self.build),'transport':'xemu_usb_hid','difficulty':1,'start':start,'storage':storage,'hdd_id':self.hdd,'hdd_attachment_receipt':att}
        if previous:r.update(previous_save_id=previous,cold_start=cold)
        self.records.append(r)
    def input(self):
        self.seq+=1;self.records.append({'type':'input','run_id':self.run,'seq':self.seq,'monotonic_ms':self.seq,'control':'key','action':'down','code':28,'transport_ack':True,'guest_observed':True,'input_receipt':self.source});return self.seq
    def obs(self,ordinal,phase,source,menu=False,state=None,frame=None):
        self.oid+=1;i='fixture-obs-'+str(self.oid)
        r={'type':'observation','run_id':self.run,'id':i,'ordinal':ordinal,'phase':phase,'map':None if menu else self.rows[ordinal-1]['map'],'source':dict(source),'native':{'pool_valid':True,'available_pages':1,'frame_count':1},'source_receipt':self.source,'frame':self.frame if frame is None else frame,'input_seq_end':self.seq}
        if state is not None:
            r['source'].update(storage_state=copy.deepcopy(state),storage_state_complete=True)
            r['state_receipt']=self.jfile(i+'-state.json',{'fixture':True,'state':state})
        self.records.append(r);return i
    def cold_roundtrip(self,n):
        p={'player_alive':True,'hud_visible':True,'controls_ready':True}
        state={'checkpoint':'fixture-point-'+str(n),'health':73,'ammo':{'fixture-slot':42},'objectives':{'fixture-objective':1}}
        sid,qid='s'+str(n),'quit'+str(n);path='save/my game.sav' if n==2 else 'save/fixture_'+str(n)+'.sav'
        data=('synthetic fixture, NOT a game save '+str(n)).encode();save=self.file(sid+'-before.bin',data);sha=save['sha256'];size=len(data)
        def meta(label):return self.jfile(sid+'-'+label+'.json',{'kind':'save-file','run_id':self.run,'hdd_id':self.hdd,'save_path':path,'size':size,'sha256':sha,'stable':True,'last_write':'fixture opaque metadata'})
        prior=self.obs(n,'playable',p,state=state);i=self.input();o=self.obs(n,'save',dict(p,save_ok=True),state=state)
        self.records.append({'type':'save','run_id':self.run,'id':sid,'ordinal':n,'state_before':prior,'observation':o,'input_seq':i,'save_path':path,'save_size':size,'save_artifact':save,'save_metadata_receipt':meta('saved')})
        q=self.input();hsha=hashlib.sha256(('fixture-disk-'+str(n)).encode()).hexdigest()
        disk=self.jfile(sid+'-stopped-disk.json',{'kind':'hdd-quiescent','run_id':self.run,'hdd_id':self.hdd,'sha256':hsha,'quiescent':True})
        lc=self.jfile(sid+'-quit.json',{'fixture':True,'kind':'clean-quit','run_id':self.run,'hdd_id':self.hdd,'quit_id':qid,'clean_stop':True})
        self.records.append({'type':'clean_quit','run_id':self.run,'id':qid,'save_id':sid,'input_seq':q,'original_quit':True,'clean_stop':True,'source_receipt':self.source,'lifecycle_receipt':lc,'hdd_sha256':hsha,'disk_receipt':disk})
        self.run='fixture-segment-after-'+str(n)
        disk2=self.jfile(sid+'-prelaunch-disk.json',{'kind':'hdd-prelaunch','run_id':self.run,'hdd_id':self.hdd,'sha256':hsha,'quiescent':True})
        lc2=self.jfile(sid+'-entry.json',{'fixture':True,'kind':'cold-entry','run_id':self.run,'hdd_id':self.hdd,'prior_quit_id':qid,'fresh_lifecycle':True,'original_entry':True})
        self.header('load_from_previous','verified_save',sid,{'prior_quit_id':qid,'fresh_lifecycle':True,'original_entry':True,'hdd_sha256':hsha,'lifecycle_receipt':lc2,'disk_receipt':disk2})
        i=self.input();o=self.obs(n,'resume',dict(p,load_ok=True),state=state)
        j=self.input();changed=self.file(sid+'-control-frame.bin',('synthetic changed frame '+str(n)).encode())
        control=self.obs(n,'playable',dict(p,control_response=True),frame=changed)
        self.records.append({'type':'load','run_id':self.run,'save_id':sid,'observation':o,'input_seq':i,'control_observation':control,'control_input_seq':j,'save_sha256':sha,'save_path':path,'save_size':size,'loaded_save_artifact':self.file(sid+'-after.bin',data),'load_metadata_receipt':meta('reopened')})
        return control,self.input()
    def verify(self,r=None,fixture=True):return validate(self.plan,self.records if r is None else r,self.root,fixture=fixture)
    def cp(self,r,n):return next(x for x in r if x['type']=='checkpoint' and x['ordinal']==n)
    def rejects(self,mutate):
        r=copy.deepcopy(self.records);mutate(r)
        with self.assertRaises((ValueError,KeyError,TypeError,OSError)):self.verify(r)
    def test_complete_fixture_is_never_accepted(self):
        v=self.verify();self.assertEqual((v['passed'],v['required'],v['verified_resumes']),(80,80,2));self.assertTrue(v['complete_shape']);self.assertFalse(v['accepted'])
        with self.assertRaises(ValueError):self.verify(fixture=False)
    def test_incomplete(self):
        v=self.verify(self.records[:self.records.index(self.cp(self.records,80))]);self.assertEqual(v['passed'],79);self.assertFalse(v['complete_shape']);self.assertFalse(v['accepted'])
    def test_diagnostic_mode(self):self.rejects(lambda r:r[0]['build'].update(mode='direct_map'))
    def test_diagnostic_args(self):self.rejects(lambda r:r[0]['build'].update(launch_args=['-map','e01p01_a01']))
    def test_skip(self):self.rejects(lambda r:r.remove(self.cp(r,2)))
    def test_missing_observation(self):self.rejects(lambda r:self.cp(r,2).update(entered_observation='missing'))
    def test_no_guest_observed_input(self):self.rejects(lambda r:[x.update(guest_observed=False) for x in r if x['type']=='input'])
    def test_missing_menu(self):self.rejects(lambda r:self.cp(r,80).pop('menu_observation'))
    def test_named_save_internal_spaces(self):
        s=next(x for x in self.records if x['type']=='save')
        l=next(x for x in self.records if x['type']=='load')
        self.assertEqual(s['save_path'],'save/my game.sav')
        self.assertEqual(l['save_path'],s['save_path'])
        v=self.verify();self.assertTrue(v['complete_shape']);self.assertFalse(v['accepted'])
    def test_save_path_bounds(self):
        for stem in ('x','A-B_9','my game','two  spaces','a'*48,'a'+' '*46+'z'):
            with self.subTest(stem=stem):self.assertTrue(valid_save_path('save/'+stem+'.sav'))
        for path in (None,1,[],{},'save/.sav','save/ my game.sav','save/my game .sav',
                     'save/../my game.sav','save/my/game.sav','save/my\\game.sav',
                     'save/my\tgame.sav','save/my\ngame.sav','save/my\0game.sav',
                     'save/my game.sav\n','save/my:game.sav','save/mý game.sav',
                     'save/'+('a'*49)+'.sav','/save/my game.sav','SAVE/my game.sav','save/my game.SAV'):
            with self.subTest(path=path):self.assertFalse(valid_save_path(path))
    def test_spaced_path_reopen_mismatch(self):
        self.rejects(lambda r:next(x for x in r if x['type']=='load').update(save_path='save/my  game.sav'))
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

    def test_quit_required(self):self.rejects(lambda r:r.remove(next(x for x in r if x['type']=='clean_quit')))
    def test_original_clean_quit_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='clean_quit').update(original_quit=False))
    def test_cold_start_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='run' and x.get('previous_save_id')).pop('cold_start'))
    def test_same_hdd_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='run' and x.get('previous_save_id')).update(hdd_id='other-fixture-disk'))
    def test_hdd_digest_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='run' and x.get('previous_save_id'))['cold_start'].update(hdd_sha256='f'*64))
    def test_active_save_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='save').update(ordinal=1))
    def test_save_metadata_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='save').pop('save_metadata_receipt'))
    def test_save_nonempty_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='save').update(save_size=0))
    def test_resume_state_required(self):self.rejects(lambda r:next(x for x in r if x.get('phase')=='resume')['source'].pop('storage_state'))
    def test_resume_state_mismatch(self):
        for field,value in [('checkpoint','other'),('health',72),('ammo',{'fixture-slot':41}),('objectives',{'fixture-objective':0})]:
            with self.subTest(field=field):
                self.rejects(lambda r:next(x for x in r if x.get('phase')=='resume')['source']['storage_state'].update({field:value}))
    def test_independent_reopen_required(self):
        def reuse(r):
            s=next(x for x in r if x['type']=='save');next(x for x in r if x['type']=='load').update(loaded_save_artifact=s['save_artifact'])
        self.rejects(reuse)
    def test_post_resume_control_required(self):self.rejects(lambda r:next(x for x in r if x['type']=='load').pop('control_observation'))
    def test_quit_input_must_follow_save(self):
        self.rejects(lambda r:next(x for x in r if x['type']=='clean_quit').update(input_seq=next(x for x in r if x['type']=='save')['input_seq']))
    def test_no_storage_as_route_input(self):
        def reuse(r):
            l=next(x for x in r if x['type']=='load');c=self.cp(r,2);c.update(input_seq_range=[l['control_input_seq']]*2)
        self.rejects(reuse)
if __name__=='__main__':unittest.main()
