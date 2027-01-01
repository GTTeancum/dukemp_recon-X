
static unsigned calls[10];
static void expect(unsigned p){
#if DUKEMP_XBOX_PLAYER_HANDLER_PHASE_MEASURE
 ck(duke_player_handler_phase_receipt.depth==2&&duke_player_handler_phase_receipt.top==p);
#else
 (void)p;
#endif
 ++calls[p];
}
struct server_t {double loc_tdelta;};static server_t server_owner={0.01};
struct respawn_t {int respawn_state;};struct module_t {respawn_t*state;};
static respawn_t respawn={0};static module_t module={&respawn},*game_module=&module;
struct live_t {double time;float power[3];int ammo[3];};
struct voice_t {const char*get_text(){return "synthetic";}};
struct weapon_t {int weapon;bool draw_enabled;const char*get_classname(){return "synthetic";}};
struct actor_weap_pbomb_e:weapon_t {int next_weapon;};
static const char*classname_actor_weap_pbomb="synthetic unused";
struct actor_player_e;
struct st_t {void think(actor_player_e*){expect(4);}};static st_t state;
static void snd_position(int,const vec3_t&){expect(9);}
static void snd_play(int){expect(9);}static void snd_stop(int){expect(9);}
struct actor_player_e:actor_game_fielder_e {
 server_t*server;
 int state_id;bool track_enabled;st_t*states[18];int can_be_seen;bool in_funk_area;
 vec3_t old_physics_velocity;struct {vec3_t position_velocity;} mass;
 live_t*live_stats;int event_sound_channels[2];double friction;
 bool is_suspended;int field_ecc;float voice_countdown;voice_t pending_voice;bool voice_is_path,force_pending_voice;
 float pain_weight;int berserk_sound;float popup_height_offset;int auto_weapon_index;float auto_switch_countdown;
 unsigned input_bits,old_input_bits;weapon_t*held_weapon,*pending_weapon;int main_anim_state;bool draw_enabled;
 void c_handler();
 void update_player_cvars(){expect(3);}
 void update_powers(){expect(3);}
 void decay_excess_health(){expect(3);}
 void finish_weapon_change(){expect(3);}
 void update_damage_effects(){expect(3);}
 void update_move_velocity(){expect(5);}
 void update_spine_bend(){expect(5);}
 void update_animations(){expect(6);}
 void process_active_areas(int){expect(7);}
 void update_footsteps(){expect(8);}
 void update_hint_arrows(){expect(8);}
 void update_camera_input(){expect(8);}
 void clear_touched_movers(){expect(9);}
 vec3_t get_world_pos(){return vec3_t();}
 void check_attached_touches(){expect(9);}
 void update_popup_text(){expect(9);}
 void play_voice(const char*,float,bool=false,bool=false){expect(9);}
 float get_damage_effect_time_left(){return 0;}
 bool has_burn_effect(){return false;}
 bool is_event_sound_playing(int){return false;}
 void play_event_sound(int,int){expect(9);}
 void request_pain_anim(int){expect(9);}
 float get_player_cvar(int){return 0;}
 void set_state(int s){state_id=s;}
 void request_weapon(int){expect(9);}
 bool detonate_pipebombs(){return false;}
 void update_zoom(){expect(9);}
 void cycle_weapon(){expect(9);}
 void update_spawn_and_death_fades(){expect(9);}
};
