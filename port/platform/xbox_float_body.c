#include <stddef.h>
#include <stdint.h>
#include <string.h>
extern size_t ffc_format_double_fixed(char *,size_t,double,int);
enum { PORT_FLOAT_CAP=1400, PORT_FLOAT_PREC_MAX=1074 };
int port_xbox_float_body(char *out,double value,char spec,int precision,int alt,int *negative,int *special)
{
 char raw[PORT_FLOAT_CAP],digits[PORT_FLOAT_CAP];
 int upper=spec=='F'||spec=='E'||spec=='G';
 char kind=upper?(char)(spec-'A'+'a'):spec;
 if(kind!='f'&&kind!='e'&&kind!='g')return -1;
 int p=precision<0?6:precision;
 if(p>PORT_FLOAT_PREC_MAX)return -1;
 if(kind=='g'&&p==0)p=1;
 int places=p;
 if(kind!='f'){
  uint64_t bits;memcpy(&bits,&value,8);
  unsigned exponent=(unsigned)((bits>>52)&0x7ffu);
  places=exponent==0x7ffu?0:exponent?(exponent<1075u?(int)(1075u-exponent):0):1074;
 }
 size_t rawlen=ffc_format_double_fixed(raw,sizeof(raw),value,places);
 if(!rawlen||rawlen>sizeof(raw))return -1;
 size_t start=raw[0]=='-'?1u:0u,n=0;
 *negative=start!=0;
 if(start>=rawlen)return -1;
 *special=raw[start]=='i'||raw[start]=='n';
 if(*special||kind=='f'){
  for(size_t i=start;i<rawlen;++i){char c=raw[i];out[n++]=upper&&c>='a'&&c<='z'?(char)(c-'a'+'A'):c;}
  if(!*special&&alt&&p==0)out[n++]='.';
  return (int)n;
 }
 size_t dot=start;while(dot<rawlen&&raw[dot]!='.')++dot;
 int integer=(int)(dot-start),position=0,first=-1,nd=0;
 for(size_t i=start;i<rawlen;++i){
  char c=raw[i];if(c=='.')continue;
  if(c<'0'||c>'9')return -1;
  if(first<0&&c!='0')first=position;
  if(first>=0)digits[nd++]=c;
  ++position;
 }
 int exp10=0;
 if(first<0){digits[0]='0';nd=1;}else exp10=integer-1-first;
 int keep=kind=='e'?p+1:p;
 if(nd>keep){
  int round=digits[keep]>'5';
  if(digits[keep]=='5'){round=(digits[keep-1]-'0')&1;for(int i=keep+1;i<nd&&!round;++i)if(digits[i]!='0')round=1;}
  if(round){int i=keep-1;while(i>=0&&digits[i]=='9'){digits[i]='0';--i;}if(i>=0)++digits[i];else{digits[0]='1';++exp10;}}
  nd=keep;
 }else while(nd<keep)digits[nd++]='0';
 if(kind=='g'&&!alt)while(nd>1&&digits[nd-1]=='0')--nd;
 if(kind=='e'||(kind=='g'&&(exp10<-4||exp10>=p))){
  out[n++]=digits[0];
  if(nd>1||alt){out[n++]='.';for(int i=1;i<nd;++i)out[n++]=digits[i];}
  out[n++]=upper?'E':'e';out[n++]=exp10<0?'-':'+';
  unsigned e=(unsigned)(exp10<0?-exp10:exp10);
  if(e>=100u)out[n++]=(char)('0'+e/100u);
  out[n++]=(char)('0'+(e/10u)%10u);out[n++]=(char)('0'+e%10u);
 }else if(exp10>=0){
  int count=exp10+1;
  for(int i=0;i<count;++i)out[n++]=i<nd?digits[i]:'0';
  if(nd>count||alt){out[n++]='.';for(int i=count;i<nd;++i)out[n++]=digits[i];}
 }else{
  out[n++]='0';out[n++]='.';
  for(int i=-1;i>exp10;--i)out[n++]='0';
  for(int i=0;i<nd;++i)out[n++]=digits[i];
 }
 return n<(size_t)PORT_FLOAT_CAP?(int)n:-1;
}
