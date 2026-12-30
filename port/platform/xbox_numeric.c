#include "xbox_numeric.h"
#include <errno.h>
#include <float.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <limits.h>
/* Pinned external ffc.h v26.12.01 (MIT). C11, target ordinary scalar fallback. */
#define FFC_IMPL
#include "ffc.h"

static int space(char c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';}
static ffc_parse_options opts(void){ffc_parse_options o=ffc_parse_options_default();o.format|=FFC_FORMAT_FLAG_ALLOW_LEADING_PLUS|FFC_FORMAT_FLAG_SKIP_WHITE_SPACE;return o;}
static int hexadecimal(const char *s){while(space(*s))++s;if(*s=='+'||*s=='-')++s;return *s=='0'&&(s[1]=='x'||s[1]=='X');}
static int tiny64(double x){uint64_t u;memcpy(&u,&x,8);return (u&UINT64_C(0x7ff0000000000000))==0&&(u&UINT64_C(0x000fffffffffffff))!=0;}
static int tiny32(float x){uint32_t u;memcpy(&u,&x,4);return (u&UINT32_C(0x7f800000))==0&&(u&UINT32_C(0x007fffff))!=0;}
/* C-locale decimal + inf/nan only; hex remains explicit no-conversion, not successful zero. */
double port_xbox_strtod(const char *s,char **tail){double x=0;if(tail)*tail=(char *)s;if(!s||hexadecimal(s)){errno=EINVAL;return 0;}ffc_result r=ffc_from_chars_double_options(s,s+strlen(s),&x,opts());if(r.outcome==FFC_OUTCOME_INVALID_INPUT)return 0;if(tail)*tail=(char *)r.ptr;if(r.outcome==FFC_OUTCOME_OUT_OF_RANGE||tiny64(x))errno=ERANGE;return x;}
float port_xbox_strtof(const char *s,char **tail){float x=0;if(tail)*tail=(char *)s;if(!s||hexadecimal(s)){errno=EINVAL;return 0;}ffc_result r=ffc_from_chars_float_options(s,s+strlen(s),&x,opts());if(r.outcome==FFC_OUTCOME_INVALID_INPUT)return 0;if(tail)*tail=(char *)r.ptr;if(r.outcome==FFC_OUTCOME_OUT_OF_RANGE||tiny32(x))errno=ERANGE;return x;}
double port_xbox_atof(const char *s){return port_xbox_strtod(s,0);}

/* Engine's observed scanf grammar. Validate entire format before any assignment.
   Non-floating recognized formats retain native vsscanf; other formats hold. */
enum scan_token { SC_BAD, SC_PERCENT, SC_C, SC_F, SC_D, SC_U, SC_LU, SC_LINE31 };
static enum scan_token scan_token(const char **p){const char *f=*p;enum scan_token k=SC_BAD;if(*f=='%')k=SC_PERCENT;else if(*f=='c')k=SC_C;else if(*f=='f')k=SC_F;else if(*f=='d')k=SC_D;else if(*f=='u')k=SC_U;else if(strncmp(f,"lu",2)==0){*p=f+2;return SC_LU;}else if(strncmp(f,"31[^\n]",6)==0){*p=f+6;return SC_LINE31;}if(k!=SC_BAD)*p=f+1;return k;}
static int scan_mode(const char *fmt){int has_float=0, unsigned_count=0;for(const char *f=fmt;*f;){if(*f++!='%')continue;enum scan_token k=scan_token(&f);if(k==SC_BAD)return -1;if(k==SC_F)has_float=1;if(k==SC_U||k==SC_LU)unsigned_count++;}return has_float&&unsigned_count?-1:has_float;}
static int scan_float_formats(const char *s,const char *f,va_list a){int n=0;while(*f){if(space(*f)){while(space(*f))++f;while(space(*s))++s;continue;}if(*f!='%'){if(!*s)return n?n:EOF;if(*s!=*f)return n;++s;++f;continue;}++f;enum scan_token k=scan_token(&f);if(k!=SC_C&&k!=SC_LINE31&&k!=SC_PERCENT)while(space(*s))++s;if(!*s)return n?n:EOF;char *end;if(k==SC_PERCENT){if(*s!='%')return n;++s;}else if(k==SC_C){*va_arg(a,char *)=*s++;++n;}else if(k==SC_F){float v=port_xbox_strtof(s,&end);if(end==s)return n;*va_arg(a,float *)=v;s=end;++n;}else if(k==SC_D){int old=errno;errno=0;long v=strtol(s,&end,10);int error=errno;if(!error)errno=old;if(end==s||error==ERANGE||v<INT_MIN||v>INT_MAX)return n;*va_arg(a,int *)=(int)v;s=end;++n;}else if(k==SC_LINE31){size_t count=0;while(count<31&&s[count]&&s[count]!='\n')++count;if(!count)return n;char *d=va_arg(a,char *);memcpy(d,s,count);d[count]=0;s+=count;++n;}else {errno=EINVAL;return n?n:EOF;}}return n;}
int port_xbox_sscanf(const char *s,const char *f,...){if(!s||!f){errno=EINVAL;return EOF;}int mode=scan_mode(f);if(mode<0){errno=EINVAL;return EOF;}va_list a;va_start(a,f);int n=mode?scan_float_formats(s,f,a):vsscanf(s,f,a);va_end(a);return n;}
