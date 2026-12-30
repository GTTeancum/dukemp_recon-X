#ifndef DUKEMP_XBOX_NUMERIC_H
#define DUKEMP_XBOX_NUMERIC_H
#ifdef __cplusplus
extern "C" {
#endif
double port_xbox_strtod(const char *, char **);
float port_xbox_strtof(const char *, char **);
double port_xbox_atof(const char *);
int port_xbox_sscanf(const char *, const char *, ...);
#ifdef __cplusplus
}
#endif
#endif
