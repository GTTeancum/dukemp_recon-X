
static void prepare(fixture_list &l){
 CK(!expected_owner);expected_owner=&l.mm;e_pos=0;e_count=0;
 vptrlist_t::node_t *prev=0;
 for(vptrlist_t::node_t*n=l.list.get_first();n;n=l.list.get_next(n)){
  CK(e_count<32&&l.list.get_prev(n)==prev);prev=n;expected_ids[e_count++]=static_cast<actor_proj_damage_e*>(l.list.get_ptr(n))->id;
 }
 CK(e_count==l.list.get_count()&&l.list.get_last()==prev);
}
static void done(fixture_list &l){CK(e_pos==e_count&&l.list.get_count()==0&&!l.list.get_first()&&!l.list.get_last()&&!l.pos);expected_owner=0;}
static void one(unsigned n,unsigned pattern,bool weapon_first){
 CK(!live);actor_base_e a,b;actor_weapon_e w,z;actor_proj_damage_e p[16];
 for(unsigned i=0;i<n;++i){p[i].id=i+1;p[i].set_shooter((pattern&(1u<<(i%4)))?&a:&b);((pattern&(1u<<((i+1)%4)))?&w:&z)->track_projectile(&p[i]);}
 CK(live==2*n);
 if(weapon_first){
  prepare(w.projectiles);w.unlink_projectiles();done(w.projectiles);
  for(unsigned i=0;i<n;++i){CK(p[i].weapon==((pattern&(1u<<((i+1)%4)))?0:&z));CK(p[i].shooter==((pattern&(1u<<(i%4)))?&a:&b));}
  prepare(a.projectiles);a.clear_projectile_shooters();done(a.projectiles);
 }else{
  prepare(a.projectiles);a.clear_projectile_shooters();done(a.projectiles);
  for(unsigned i=0;i<n;++i){CK(p[i].shooter==((pattern&(1u<<(i%4)))?0:&b));CK(p[i].weapon==((pattern&(1u<<((i+1)%4)))?&w:&z));}
  prepare(w.projectiles);w.unlink_projectiles();done(w.projectiles);
 }
 prepare(b.projectiles);b.clear_projectile_shooters();done(b.projectiles);
 prepare(z.projectiles);z.unlink_projectiles();done(z.projectiles);
 for(unsigned i=0;i<n;++i)CK(!p[i].shooter&&!p[i].weapon);
 CK(!live);
 prepare(a.projectiles);a.clear_projectile_shooters();done(a.projectiles);
 prepare(w.projectiles);w.unlink_projectiles();done(w.projectiles);
 ++cases;
}
int main(){for(unsigned n=0;n<=16;++n)for(unsigned p=0;p<16;++p){one(n,p,false);one(n,p,true);}CK(cases==544&&events==8704&&!live);projectile_unlink_receipt[5]=checks;projectile_unlink_receipt[6]=cases;projectile_unlink_receipt[7]=events;projectile_unlink_receipt[4]=1;printf("projectile unlink safe fixture PASS %u checks %u cases %u unlink events\n",checks,cases,events);
#ifdef NXDK
for(;;)Sleep(1000);
#endif
return 0;}
