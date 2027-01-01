
enum {N=1536};
struct record {texture*t;unsigned req,usable;};
static record rows[N];
struct oracle {
 uint32_t created,defaults,destroyed,unloads,created_buffers,unloaded_buffers,destroyed_buffers,
 objects,peak_objects,buffers,peak_buffers,req,use,peak_req,peak_use,created_req,created_use,
 unload_req,unload_use,dtor_req,dtor_use,max_req,max_use;
};
static oracle o;
static void m(uint32_t&v,uint32_t n){if(v<n)v=n;}
static void receipt(){
#if DUKEMP_XBOX_GRANNY_TEXTURE_PIXELS_MEASURE
 const volatile granny_texture_pixels_receipt_t&r=duke_granny_texture_pixels_receipt;
 ck(!r.invalid&&r.status==1&&r.thread==28&&r.size==136&&r.sequence==2*r.events&&r.events==o.created+o.destroyed+o.unloads);
 const uint32_t expected[]={o.created,o.defaults,o.destroyed,o.unloads,o.created_buffers,o.unloaded_buffers,o.destroyed_buffers,
 o.objects,o.peak_objects,o.buffers,o.peak_buffers,o.req,o.use,o.peak_req,o.peak_use,o.created_req,o.created_use,
 o.unload_req,o.unload_use,o.dtor_req,o.dtor_use,o.max_req,o.max_use};
 for(unsigned i=0;i<sizeof(expected)/sizeof(expected[0]);++i)ck(r.counts[i]==expected[i]);
 ck(queries==o.created_buffers+o.unloaded_buffers+o.destroyed_buffers);
#else
 ck(queries==0);
#endif
 ck(allocs==o.created_buffers&&frees==o.unloaded_buffers+o.destroyed_buffers);
}
static void make(unsigned k){
 record&z=rows[k];++o.created;++o.objects;m(o.peak_objects,o.objects);
 if(k%5==0){++o.defaults;z.t=new texture;ck(z.t->IsNull&&!z.t->Pixels.GetPointer());}
 else {
   unsigned n=(k%7)?(1+(k*79)%4093):0;
   string t;image_layout l={{8,8,8,k&1?8u:0u}};texture_data d={n};
   owned_pointer<uint8> p;
   if(n) {
      uint8*a=new uint8[n];++allocs;
      z.req=n;z.usable=(unsigned)malloc_usable_size(a);
      p.Exchange(a,true);++o.created_buffers;++o.buffers;o.req+=z.req;o.use+=z.usable;
      o.created_req+=z.req;o.created_use+=z.usable;
      m(o.peak_buffers,o.buffers);m(o.peak_req,o.req);m(o.peak_use,o.use);m(o.max_req,z.req);m(o.max_use,z.usable);
   }
   z.t=new texture(t,t,t,l,d,p);
   ck(!z.t->IsNull&&z.t->HasAlpha()==(bool)(k&1)&&!z.t->has_texture_cookie);
   ck(!p.IsOwned()&&p.GetPointer()==z.t->Pixels.GetPointer());
 }
 receipt();
}
static void release(unsigned k,bool destroy){
 record&z=rows[k];ck(z.t!=0);
 if(z.req){--o.buffers;o.req-=z.req;o.use-=z.usable;
   if(destroy){++o.destroyed_buffers;o.dtor_req+=z.req;o.dtor_use+=z.usable;}
   else {++o.unloaded_buffers;o.unload_req+=z.req;o.unload_use+=z.usable;}
   z.req=z.usable=0;
 }
 if(destroy){++o.destroyed;--o.objects;delete z.t;z.t=0;}
 else {++o.unloads;z.t->Unload();ck(!z.t->Pixels.GetPointer());}
 receipt();
}
int main(){
 for(unsigned k=0;k<N;++k)make(k);
 for(unsigned k=0;k<N;k+=3){release(k,false);release(k,false);}
 for(unsigned k=0;k<N;k+=2)release(k,true);
 for(unsigned k=1;k<N;k+=4)release(k,false);
 for(unsigned k=1;k<N;k+=2)release(k,true);
 ck(!o.objects&&!o.buffers&&!o.req&&!o.use&&allocs==frees);
 printf("PASS %llu checks objects=%u default=%u unload=%u buffers=%u/%u/%u queries=%u peak_req=%u peak_use=%u\n",
 checks,o.created,o.defaults,o.unloads,o.created_buffers,o.unloaded_buffers,o.destroyed_buffers,queries,o.peak_req,o.peak_use);
}
