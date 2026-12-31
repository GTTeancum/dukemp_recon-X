/* Appended only to the exact pinned port-owned PBGL texture translation unit.
 * Uses the existing texture table, real allocation/deletion and GPU state.
 * NV2A S3TC data is consecutive row-major blocks, including 1x1 mip tails. */
static unsigned duke_dxt_bytes(unsigned fmt){return fmt==DUKE_PBGL_DXT1?8u:fmt==DUKE_PBGL_DXT3||fmt==DUKE_PBGL_DXT5?16u:0u;}
static texture_t *duke_dxt_bound(void){
 texture_t*t=pbgl.tex[pbgl.active_tex_sv].tex;unsigned id=0;
 return !pbgl.imm.active&&t&&small_id(t,&id)&&id&&t->used&&t->target==GL_TEXTURE_2D?t:NULL;
}
static void duke_dxt_dirty(void){texture_t*t=pbgl.tex[pbgl.active_tex_sv].tex;for(unsigned i=0;i<TEXUNIT_COUNT;++i)if(pbgl.tex[i].tex==t)pbgl.tex[i].dirty=GL_TRUE;pbgl.state_dirty=pbgl.tex_any_dirty=pbgl.texenv_dirty=GL_TRUE;}
unsigned duke_pbgl_dxt_begin(unsigned fmt,unsigned w,unsigned h,unsigned levels){
 texture_t*t=duke_dxt_bound();unsigned block=duke_dxt_bytes(fmt);
 if(!t||t->allocated||t->data||t->palette.width||t->palette.source||t->shared_palette||t->gl.gen_mipmap)return GL_INVALID_OPERATION;
 if(!block||!w||!h||w>2048u||h>2048u||(w&(w-1u))||(h&(h-1u))||!levels||levels>TEX_MAX_MIPS)return GL_INVALID_VALUE;
 unsigned possible=1,large=w>h?w:h;while(large>1u){large>>=1;++possible;}
 if(levels!=1u&&levels!=possible)return GL_INVALID_VALUE;
 if(t->mipmap_expected!=(levels>1u))return GL_INVALID_OPERATION;
 tex_init(t,2,w,h,1,0);t->gl.basetarget=GL_TEXTURE_2D;t->gl.format=fmt;
 t->gl.baseformat=fmt==DUKE_PBGL_DXT1?GL_RGB:GL_RGBA;t->gl.type=GL_UNSIGNED_BYTE;
 t->mipmap=levels>1u;t->mipmax=levels;t->mipcount=0;t->size=0;
 unsigned offset[TEX_MAX_MIPS];
 for(unsigned i=0;i<levels;++i){mipmap_t*m=t->mips+i;m->width=w;m->height=h;m->pitch=((w+3u)/4u)*block;m->size=m->pitch*((h+3u)/4u);offset[i]=t->size;t->size+=m->size;w=w>1u?w/2u:1u;h=h>1u?h/2u:1u;}
 t->pitch=t->mips[0].pitch;t->zpitch=t->mips[0].size;t->total=t->size;
 t->data=tex_storage_alloc(t);if(!t->data)return GL_OUT_OF_MEMORY;
 for(unsigned i=0;i<levels;++i)t->mips[i].data=t->data+offset[i];
 t->allocated=GL_TRUE;census_texture_state(1);duke_dxt_dirty();return GL_NO_ERROR;
}
unsigned duke_pbgl_dxt_upload(unsigned level,unsigned w,unsigned h,duke_pbgl_dxt_block_fn encode,void *context){
 texture_t*t=duke_dxt_bound();unsigned block=t?duke_dxt_bytes(t->gl.format):0;
 if(!t||!block||!t->allocated||level>=t->mipmax||level>t->mipcount||!encode)return GL_INVALID_OPERATION;
 mipmap_t*m=t->mips+level;if(w!=m->width||h!=m->height)return GL_INVALID_VALUE;
 unsigned nx=(w+3u)/4u,ny=(h+3u)/4u;if(m->size!=nx*ny*block||m->pitch!=nx*block)return GL_INVALID_OPERATION;
 /* All previous hardware readers finish before overwriting any existing mip. */
 if(level<t->mipcount)glFinish();
 for(unsigned y=0;y<ny;++y)for(unsigned x=0;x<nx;++x){unsigned char v[16];if(!encode(context,x,y,NULL,block,v)){_mm_sfence();return GL_INVALID_VALUE;}memcpy(m->data+y*m->pitch+x*block,v,block);}
 _mm_sfence();
 if(level==t->mipcount)++t->mipcount;
 if(!tex_gl_to_nv(t))return GL_INVALID_OPERATION;
 duke_dxt_dirty();return GL_NO_ERROR;
}
unsigned duke_pbgl_dxt_update(unsigned level,unsigned x,unsigned y,unsigned w,unsigned h,duke_pbgl_dxt_block_fn encode,void *context){
 texture_t*t=duke_dxt_bound();unsigned block=t?duke_dxt_bytes(t->gl.format):0;
 if(!t||!block||!t->allocated||level>=t->mipcount||!encode)return GL_INVALID_OPERATION;
 mipmap_t*m=t->mips+level;if(!w||!h||x>m->width||y>m->height||w>m->width-x||h>m->height-y)return GL_INVALID_VALUE;
 unsigned nx=(m->width+3u)/4u,ny=(m->height+3u)/4u;if(m->size!=nx*ny*block||m->pitch!=nx*block)return GL_INVALID_OPERATION;
 glFinish();
 for(unsigned by=y/4u;by<(y+h+3u)/4u;++by)for(unsigned bx=x/4u;bx<(x+w+3u)/4u;++bx){
   unsigned char old[16],v[16];unsigned char*dest=m->data+by*m->pitch+bx*block;memcpy(old,dest,block);
   if(!encode(context,bx,by,old,block,v)){_mm_sfence();return GL_INVALID_VALUE;}memcpy(dest,v,block);
 }
 _mm_sfence();duke_dxt_dirty();return GL_NO_ERROR;
}
unsigned duke_pbgl_dxt_info(unsigned level,unsigned out[6]){
 texture_t*t=duke_dxt_bound();unsigned block=t?duke_dxt_bytes(t->gl.format):0;
 if(!t||!block||!t->allocated||level>=t->mipmax||!out)return 0;
 mipmap_t*m=t->mips+level;out[0]=t->gl.format;out[1]=m->width;out[2]=m->height;out[3]=m->size;out[4]=t->mipcount;out[5]=t->total;return 1;
}
