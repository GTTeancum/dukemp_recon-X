#ifndef DUKEMP_XBOX_CALENDAR_H
#define DUKEMP_XBOX_CALENDAR_H
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
struct tm *port_xbox_gmtime(const time_t *);
struct tm *port_xbox_localtime(const time_t *);
char *port_xbox_asctime(const struct tm *);
char *port_xbox_ctime(const time_t *);
#ifdef __cplusplus
}
#endif
#endif
