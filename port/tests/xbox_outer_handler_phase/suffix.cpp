
}
static void check_receipt(const volatile source_phase_progress_t&r,unsigned events,unsigned samples,unsigned first){
 ck(r.size==296&&!r.invalid&&!r.depth&&r.status==2&&r.thread==28&&r.events==events&&r.samples==samples&&r.sequence==2u*(events+samples));
 ck(r.entered==r.returned&&r.entered+r.returned==events&&r.enter[1]==first);
 for(unsigned i=0;i<16;++i)ck(!r.path[i]&&r.enter[i]==r.leave[i]);
}
int main(){
 unsigned nonambient=0,init_count=0,damage_count=0,remove_count=0;
 for(unsigned k=0;k<192;++k){
  exploder_fixture::actor_exploder_e e;
  e.ambient=k%4==0;e.break_sound=k%3;e.break_sound_path=0;e.contents_spawner=k%2?&e:0;e.break_health=1;e.explode.changed=k%5==0;
  if(!e.ambient){++nonambient;init_count+=!e.contents_spawner;damage_count+=e.explode.changed;remove_count+=e.break_sound==1;}
  e.c_handler();
 }
 for(unsigned k=0;k<128;++k){
  player_fixture::actor_player_e p;player_fixture::live_t live={};p.server=&player_fixture::server_owner;p.live_stats=&live;
  p.state_id=3;p.states[3]=&player_fixture::state;p.track_enabled=false;p.can_be_seen=0;p.in_funk_area=true;
  p.event_sound_channels[0]=p.event_sound_channels[1]=0;p.friction=0.5;p.is_suspended=false;p.field_ecc=2;
  p.voice_countdown=0;p.voice_is_path=p.force_pending_voice=false;p.pain_weight=0;p.berserk_sound=0;p.popup_height_offset=0;
  p.auto_weapon_index=-1;p.auto_switch_countdown=0;p.input_bits=p.old_input_bits=0;p.held_weapon=p.pending_weapon=0;p.main_anim_state=0;p.draw_enabled=true;
  p.c_handler();ck(p.can_be_seen==1&&!p.in_funk_area&&p.field_ecc==1&&live.time==0.01);
 }
 for(unsigned i=0;i<4;++i)ck(common::called[i]==nonambient+128);
 ck(exploder_fixture::init_calls==init_count&&exploder_fixture::damage_calls==damage_count&&exploder_fixture::reset_calls==damage_count&&exploder_fixture::sound_remove==remove_count);
 ck(player_fixture::calls[3]==640&&player_fixture::calls[4]==128&&player_fixture::calls[5]==256&&player_fixture::calls[6]==128&&player_fixture::calls[7]==128&&player_fixture::calls[8]==384&&player_fixture::calls[9]==768);
 unsigned exp=0;
#if DUKEMP_XBOX_EXPLODER_HANDLER_PHASE_MEASURE
 check_receipt(exploder_fixture::duke_exploder_handler_phase_receipt,2*(192+2*nonambient+init_count+damage_count),2*(init_count+damage_count),192);exp+=2*(init_count+damage_count);
#endif
#if DUKEMP_XBOX_FIELDER_HANDLER_PHASE_MEASURE
 check_receipt(common::duke_fielder_handler_phase_receipt,10*(nonambient+128),0,nonambient+128);
#endif
#if DUKEMP_XBOX_PLAYER_HANDLER_PHASE_MEASURE
 check_receipt(player_fixture::duke_player_handler_phase_receipt,18*128,18*128,128);exp+=18*128;
#endif
 ck(queries==exp);
 printf("PASS %llu checks fielder=%u exploder=%u/init%u/damage%u/remove%u player=128 query=%u\n",checks,nonambient+128,192u,init_count,damage_count,remove_count,queries);
}
