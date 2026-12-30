#include "xbox_calendar.h"
#include <stdint.h>
#include <errno.h>
#include <timezoneapi.h>
static struct tm calendar_result;
static char calendar_text[26];
static int leap(int y) { return y%4==0 && (y%100!=0 || y%400==0); }
static int days(int y,int m) {
    static const unsigned char n[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    return n[m]+(m==1 && leap(y));
}
static struct tm *calendar(int64_t seconds,int dst) {
    FILETIME ft; SYSTEMTIME st; uint64_t ticks; struct tm r={0}; int i;
    if(seconds < -11644473600LL || seconds > 253402300799LL) { errno=EOVERFLOW; return 0; }
    ticks=(uint64_t)(seconds+11644473600LL)*10000000ULL;
    ft.dwLowDateTime=(DWORD)ticks; ft.dwHighDateTime=(DWORD)(ticks>>32);
    if(!FileTimeToSystemTime(&ft,&st)) { errno=EOVERFLOW; return 0; }
    if(st.wYear<1601 || st.wYear>9999 || st.wMonth<1 || st.wMonth>12 || st.wDay<1 || st.wDay>days(st.wYear,st.wMonth-1) || st.wDayOfWeek>6 || st.wHour>23 || st.wMinute>59 || st.wSecond>59) { errno=EOVERFLOW; return 0; }
    r.tm_year=st.wYear-1900; r.tm_mon=st.wMonth-1; r.tm_mday=st.wDay; r.tm_wday=st.wDayOfWeek;
    r.tm_hour=st.wHour; r.tm_min=st.wMinute; r.tm_sec=st.wSecond; r.tm_isdst=dst;
    r.tm_yday=r.tm_mday-1; for(i=0;i<r.tm_mon;++i) r.tm_yday+=days(st.wYear,i);
    calendar_result=r; return &calendar_result;
}
struct tm *port_xbox_gmtime(const time_t *t) {
    if(!t) { errno=EINVAL; return 0; } return calendar((int64_t)*t,0);
}
struct tm *port_xbox_localtime(const time_t *t) {
    TIME_ZONE_INFORMATION z; DWORD mode; int64_t bias; int dst=0;
    if(!t) { errno=EINVAL; return 0; }
    mode=GetTimeZoneInformation(&z); bias=0;
    switch(mode) {
    case TIME_ZONE_ID_UNKNOWN: bias=z.Bias; break;
    case TIME_ZONE_ID_STANDARD: bias=(int64_t)z.Bias+z.StandardBias; break;
    case TIME_ZONE_ID_DAYLIGHT: bias=(int64_t)z.Bias+z.DaylightBias; dst=1; break;
    default: errno=EIO; return 0;
    }
    return calendar((int64_t)*t-bias*60,dst);
}
static void two(char *p,int n) { p[0]=(char)('0'+n/10); p[1]=(char)('0'+n%10); }
char *port_xbox_asctime(const struct tm *t) {
    static const char w[7][4]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    static const char m[12][4]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    int y,i;
    if(!t || t->tm_year < -1900 || t->tm_year > 8099 || t->tm_mon<0 || t->tm_mon>11 || t->tm_wday<0 || t->tm_wday>6 || t->tm_hour<0 || t->tm_hour>23 || t->tm_min<0 || t->tm_min>59 || t->tm_sec<0 || t->tm_sec>60) { errno=EINVAL; return 0; }
    y=t->tm_year+1900;
    if(t->tm_mday<1 || t->tm_mday>days(y,t->tm_mon)) { errno=EINVAL; return 0; }
    for(i=0;i<3;++i) { calendar_text[i]=w[t->tm_wday][i]; calendar_text[4+i]=m[t->tm_mon][i]; }
    calendar_text[3]=calendar_text[7]=calendar_text[10]=calendar_text[19]=' ';
    two(calendar_text+8,t->tm_mday); if(t->tm_mday<10) calendar_text[8]=' ';
    two(calendar_text+11,t->tm_hour); calendar_text[13]=':'; two(calendar_text+14,t->tm_min); calendar_text[16]=':'; two(calendar_text+17,t->tm_sec);
    two(calendar_text+20,y/100); two(calendar_text+22,y%100); calendar_text[24]='\n'; calendar_text[25]=0; return calendar_text;
}
char *port_xbox_ctime(const time_t *t) { struct tm *p=port_xbox_localtime(t); return p?port_xbox_asctime(p):0; }
