import pathlib,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2]
import sys
def one(s,a,b):
 assert s.count(a)==1,(a,s.count(a));return s.replace(a,b,1)
def fixture(s,helper):
 s=one(s,b'// Genuine SDK-admitted 480/720 color-owner qualification; synthetic numeric geometry.\n',b'// Genuine SDK-admitted dual480/720 depth-profile qualification; synthetic numeric geometry.\n')
 a=b'#include "xbox_pbgl_display.h"\n';s=one(s,a,a+b'#if defined(DUKEMP_XBOX_DX8_D16_DEPTH) && DUKEMP_XBOX_DX8_D16_DEPTH\n#if !defined(DUKEMP_XBOX_DUAL_COLOR_720P) || !DUKEMP_XBOX_DUAL_COLOR_720P\n#error "D16 requires the exact dual720 owner profile"\n#endif\nstatic bool fixture_d16(unsigned w){return w==1280u;}\n#else\nstatic bool fixture_d16(unsigned){return false;}\n#endif\n')
 s=one(s,b'prior_reads,close_vbl,close_dma;int32_t init_result;',b'prior_reads,close_vbl,close_dma,depth_bits,stencil_bits,depth_checks,quant_checks,stencil_checks;int32_t init_result;')
 s=one(s,b'static_assert(sizeof(receipt_t)==680,"mode receipt");',b'static_assert(sizeof(receipt_t)==800,"depth receipt");')
 s=s.replace(b'duke_hd_dual_fixture',b'duke_hd_depth_fixture')
 s=one(s,b'0x454b5544,0x4c444448,0x314c4758,0x54504352},1,sizeof(receipt_t)',b'0x454b5544,0x50363144,0x314c4758,0x54504352},2,sizeof(receipt_t)')
 a=b'[[maybe_unused]] static bool cycle(';assert s.count(a)==1;s=s.replace(a,helper+a,1)
 a=b' const unsigned surface=w*h*4u;\n';s=one(s,a,a+b' const bool d16=fixture_d16(w);\n')
 s=one(s,b'c.depth_bytes==surface&&',b'c.depth_bytes==(d16?1851392u:surface)&&')
 a=b' c.vbl_delta=pb_get_vbl_counter()-vb;c.time_us=(uint32_t)(port_us()-t);\n'
 s=one(s,a,a+b' if(!depth_probe(w,h,d16,tex,native,c))return false;\n')
 s=one(s,b'r.neg_depth==3686400u&&',b'r.neg_depth==(fixture_d16(1280)?1851392u:3686400u)&&')
 a=b' if(ok)ok=cycle(0,640,480,2)&&cycle(1,1280,720,3)&&cycle(2,1280,720,3)&&cycle(3,1280,720,2)&&cycle(4,1280,720,3)&&cycle(5,640,480,2);\n'
 b=b' if(ok)ok=cycle(0,640,480,2)&&cycle(1,1280,720,2)&&cycle(2,1280,720,2)&&cycle(3,640,480,2)&&cycle(4,1280,720,2)&&cycle(5,640,480,2);\n'
 s=one(s,a,b)
 st=s.index(b' if(ok)ok=ck(r.cycles==6&&');en=s.index(b'#endif\n',st)
 s=s[:st]+b''' if(ok)ok=ck(r.cycles==6&&near((int32_t)r.row[2].closed,(int32_t)r.row[2].before)&&
    near(cost(r.row[1])-cost(r.row[2]),600)&&near(cost(r.row[4])-cost(r.row[2]),600)&&
    near((int32_t)r.row[3].closed-(int32_t)r.row[3].before,600)&&
    near((int32_t)r.row[5].closed-(int32_t)r.row[5].before,600));
 for(unsigned i=0;i<6&&ok;++i){const volatile row_t&c=r.row[i];const bool d16=fixture_d16(c.width);
    ok=ck(c.colors==2&&c.presents==12&&c.readbacks==108&&c.prior_reads==11&&
       c.depth_bits==(d16?16u:24u)&&c.stencil_bits==(d16?0u:8u)&&c.depth_checks==10&&c.quant_checks==3&&
       c.stencil_checks==(d16?6u:0u)&&c.close_vbl==1&&c.close_dma==1);
 }
'''+s[en:]
 return s
s=(root/'port/tests/xbox_dual720/main.cpp').read_bytes();assert hashlib.sha256(s).hexdigest()=='b0dba22025e268f65735302e277e0d2812057d7eccd86f3da0babc85197ae5a0'
out=fixture(s,(p/'depth-probe.inc').read_bytes());h=hashlib.sha256(out).hexdigest();assert h=='5dd47e58a880bceebff9f71ffdf90bb1ce72533d4cd5bd118a8a313e8733cc7e';dest=pathlib.Path(sys.argv[1]);assert not dest.exists();dest.write_bytes(out)
