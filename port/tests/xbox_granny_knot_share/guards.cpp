
static void clear_check(){
 ck(!cas::kss_active&&!cas::kss_busy&&!cas::kss_token&&!cas::kss_group_count&&!cas::kss_dup_count);
 for(unsigned j=0;j<cas::KSS_GROUP_CAP;++j)ck(!cas::kss_groups[j].row&&!cas::kss_groups[j].count);
 for(unsigned j=0;j<cas::KSS_DUP_CAP;++j)ck(!cas::kss_duplicates[j].row&&!cas::kss_duplicates[j].next);
}
static void populate(cas::owned_knot_row *k,unsigned seed){
 for(unsigned y=0;y<3;++y){float*p=k[y].Allocate(4);for(unsigned j=0;j<4;++j)p[j]=float(seed*3+y+j);}
}
int main(){
 const uint32_t tok=cas::duke_granny_knot_share_begin(28);ck(tok);
 {
#if CASE_KIND==4
 cas::owned_knot_row a[cas::KSS_GROUP_CAP*3+3];
 for(unsigned j=0;j<cas::KSS_GROUP_CAP+1;++j){populate(a+j*3,j*3);cas::kss_note(a+j*3,28);}
 ck(cas::duke_granny_knot_share_receipt.invalid&4u);
 for(unsigned j=0;j<cas::KSS_GROUP_CAP*3+3;++j)ck(a[j].Owned()&&!a[j].Shared());
#else
 cas::owned_knot_row a[3];populate(a,1);cas::kss_note(a,28);
#if CASE_KIND==1
 ck(!cas::duke_granny_knot_share_begin(28));ck(cas::duke_granny_knot_share_receipt.invalid&2u);
#elif CASE_KIND==2
 ck(!cas::duke_granny_knot_share_begin(29));ck(cas::duke_granny_knot_share_receipt.invalid&2u);
#elif CASE_KIND==3
 cas::kss_before_destruct();ck(cas::duke_granny_knot_share_receipt.invalid&16u);
#endif
 for(unsigned j=0;j<3;++j)ck(a[j].Owned()&&!a[j].Shared());
#endif
 clear_check();cas::duke_granny_knot_share_end(tok,1,28);ck(!cas::duke_granny_knot_share_receipt.rows_shared);
 }
 ck(!live&&arr_alloc==arr_free&&scalar_alloc==scalar_free);
 printf("PASS %llu checks optional guard case %u allocations %u/%u\n",(unsigned long long)checks,CASE_KIND,arr_alloc,arr_free);
}
