
static void verify_new_particle(const psys_particle_t &p) {
    check(p.uv0.x==0.0f&&p.uv0.y==0.0f&&p.uv1.x==1.0f&&p.uv1.y==1.0f);
    check(xyz(p.velocity,0,0,0)&&xyz(p.pos,0,0,0));
    check(p.color==0&&p.size==0.0f&&p.life==0.0f&&p.alpha==0.0f&&p.gravity==false);
    check(p.rotation==0.0f&&p.spin==0.0f&&p.shrink==0.0f&&p.trail==0&&p.stopped==false);
}
static void set_particle(psys_particle_t *p,float z,float vx,float vy) {
    p->pos.set(0.0f,0.0f,z);p->velocity.set(vx,vy,0.0f);
    p->life=1.0f;p->size=1.0f;p->alpha=0.25f;p->fade=0.0f;p->gravity=false;
    p->collision=PSYS_COLLIDE_NONE;p->additive=0;
}
static void verify_new_debris(const psys_debris_t &d,unsigned long color) {
    check(xyz(d.rotation,0,0,0)&&xyz(d.spin,0,0,0)&&xyz(d.velocity,0,0,0));
    check(d.mesh==0&&d.model==0&&d.stopped==false&&d.trail==0&&d.gravity==false);
    check(d.alpha==1.0f&&d.fade_state==1&&d.color==(color|0xff000000u));
    check(d.fade==0.2f&&d.fade_delay==4.0f&&d.life==0.0f);
}
static void set_debris(psys_debris_t *d,float z,float vx,float vy) {
    d->position.set(0.0f,0.0f,z);d->velocity.set(vx,vy,0.0f);
    d->life=1.0f;d->size=1.0f;d->gravity=false;d->collision=PSYS_COLLIDE_NONE;
}
template<class P> static void scenario(bool lazy) {
    const unsigned start=checks;
    allocs=frees=live_bytes=peak_bytes=scale_calls=draws=draw_nodes=shader_releases=sound_releases=0;
    for(unsigned i=0;i<32;++i)check(!owners[i].p);
    entity_proc_t clock={0.25,0.25};
    {
        P idle_particles,idle_debris,active,unsorted,zero;
        gm.scale=1.0f;
        idle_particles.alloc(500,0);
        idle_debris.alloc(0,100);idle_debris.debris_type=1;
        gm.scale=0.5f;
        active.sort=true;active.alloc(8,6);
        unsorted.alloc(12,8);unsorted.debris_type=1;
        zero.alloc(0,0);zero.alloc(0,0);
        check(scale_calls==12);
        check(idle_particles.max_particles==500&&idle_particles.max_debris==0);
        check(idle_debris.max_particles==0&&idle_debris.max_debris==100);
        check(active.max_particles==4&&active.max_debris==3);
        check(unsorted.max_particles==6&&unsorted.max_debris==4);
        check(zero.max_particles==0&&zero.max_debris==0);
        // Existing sorted scratch belongs to the original alloc path.
        check(active.sorted!=0);for(unsigned i=0;i<4;++i)check(active.sorted[i]==0);
        check(idle_particles.sorted==0&&idle_debris.sorted==0&&unsorted.sorted==0&&zero.sorted==0);
        check(allocs==(lazy?1u:7u));
        check(live_bytes==(lazy?16u:88336u));
        initial_allocs=allocs;initial_bytes=live_bytes;
        gm.scale=1.0f;active.alloc(20,20);check(scale_calls==12);
        check(active.max_particles==4&&active.max_debris==3);
        P *systems[]={&idle_particles,&idle_debris,&active,&unsorted,&zero};
        for(unsigned i=0;i<5;++i) {
            P &p=*systems[i];
            check(!p.active()&&!p.first&&!p.first_debris&&!p.unused&&!p.unused_debris&&!p.used&&!p.used_debris);
            p.center.set(7,8,9);p.debris_center.set(1,2,3);
            p.update(0);check(xyz(p.center,7,8,9)&&xyz(p.debris_center,1,2,3));
            p.update(&clock);
            check(p.max_particles>0?xyz(p.center,0,0,0):xyz(p.center,7,8,9));
            check(xyz(p.debris_center,0,0,0));check(p.frame_time==0.25f&&p.server==&clock);
            check(!p.active());
            check((p.particles!=0)==(!lazy&&p.max_particles>0));
            check((p.debris!=0)==(!lazy&&p.max_debris>0));
        }
        check(zero.add_particle()==0&&zero.add_debris()==0);check(!zero.active());
        for(unsigned si=0;si<2;++si) {
            P &p=si?unsorted:active;
            p.color=0x123456;p.origin.set(0,0,0);p.radius_squared=1.0f;
            p.shader=&test_shader;
            p.draw_particles();check(draws==si);
            psys_particle_t *p0=p.add_particle();check(p0!=0&&p0==p.particles);
            verify_new_particle(*p0);check(p0->next==0&&p0->next_sprite==0);
            set_particle(p0,16,4,0);
            psys_particle_t *p1=p.add_particle();check(p1==p0+1&&p.first==p1&&p1->next==p0&&p1->next_sprite==p0);
            verify_new_particle(*p1);set_particle(p1,4,0,4);
            check(p.used==2&&p.count==2&&p.active());
            psys_debris_t *d0=p.add_debris();check(d0==p.debris&&d0!=0);
            verify_new_debris(*d0,p.color);check(d0->next==0);set_debris(d0,4,4,0);
            psys_debris_t *d1=p.add_debris();check(d1==d0+1&&p.first_debris==d1&&d1->next==d0);
            verify_new_debris(*d1,p.color);set_debris(d1,12,0,4);
            check(p.used_debris==2&&p.debris_count==2);
            p.update(&clock);
            check(xyz(p0->pos,1,0,16)&&xyz(p1->pos,0,1,4));
            check(xyz(p.center,0.5f,0.5f,10));
            check(p0->life==0.75f&&p1->life==0.75f&&p0->color==0x3f123456u&&p1->color==0x3f123456u);
            check(xyz(d0->position,1,0,4)&&xyz(d1->position,0,1,12));
            check(xyz(p.debris_center,0.5f,0.5f,8));
            check(d0->life==0.75f&&d1->life==0.75f&&d0->fade_delay==3.75f&&d1->fade_delay==3.75f);
            check(p.radius_squared==257.0f);
            draw_expected_n=2;draw_expected[0]=si?p1:p0;draw_expected[1]=si?p0:p1;
            p.draw_particles();check(draws==si+1);check(p.first==p1&&p1->next==p0&&p0->next==0);
            if(!si){check(p.sorted[0]==p0&&p.sorted[1]==p1&&p0->depth==16.0f&&p1->depth==4.0f);}
            p0->life=p1->life=d0->life=d1->life=0.25f;
            p.update(&clock);
            check(!p.active()&&!p.first&&!p.first_debris&&!p.count&&!p.debris_count);
            check(xyz(p.center,0,0,0)&&xyz(p.debris_center,0,0,0));
            check(p.unused==p0&&p0->next==p1&&p1->next==0);
            check(p.unused_debris==d0&&d0->next==d1&&d1->next==0);
            const unsigned before=allocs;
            check(p.add_particle()==p0);check(p.add_particle()==p1);
            check(p.add_debris()==d0);check(p.add_debris()==d1);
            check(p.used==2&&p.used_debris==2&&allocs==before);
            p.remove_particle(p1);p.remove_particle(p0);
            p.remove_debris(d1);p.remove_debris(d0);
            check(!p.active()&&!p.first&&!p.first_debris);
            // Backing remains at original pointer until destructor, never reallocated.
            check(p.particles==p0&&p.debris==d0);
            p.release();check(p.shader==0);
        }
        check(draws==2&&draw_nodes==4&&shader_releases==2&&sound_releases==2);
        check(!idle_particles.active()&&!idle_debris.active());
        check(allocs==(lazy?5u:7u));
        check(live_bytes==(lazy?2336u:88336u));
        check(peak_bytes==live_bytes&&!frees);
    }
    check(allocs==frees&&!live_bytes);
    for(unsigned i=0;i<32;++i)check(!owners[i].p);
    volatile row_t &r=duke_xbox_lazy_particle_fixture.rows[arm];
    r.initial_allocs=initial_allocs;r.initial_bytes=initial_bytes;r.allocs=allocs;r.frees=frees;
    r.peak_bytes=peak_bytes;r.live_bytes=live_bytes;r.scale_calls=scale_calls;r.draws=draws;
    r.draw_nodes=draw_nodes;r.shader_releases=shader_releases;r.sound_releases=sound_releases;r.checks=checks-start;
    ++arm;duke_xbox_lazy_particle_fixture.arms=arm;
}
int main(){
    typedef char layout[(sizeof(void*)==4&&sizeof(psys_particle_t)==148&&sizeof(psys_debris_t)==120)?1:-1];
    __atomic_store_n(&duke_xbox_lazy_particle_fixture.seq,1u,__ATOMIC_SEQ_CST);
    duke_xbox_lazy_particle_fixture.status=3;
    duke_xbox_lazy_particle_fixture.pointers=sizeof(void*);
    duke_xbox_lazy_particle_fixture.particle_bytes=sizeof(psys_particle_t);
    duke_xbox_lazy_particle_fixture.debris_bytes=sizeof(psys_debris_t);
    scenario<baseline_particles>(false);scenario<lazy_particles>(true);finish(1,0);
}
