// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include <stdint.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <pwd.h>
#include <time.h>

#define SHADOW_PASSWD_STRING "x"
#define SHADOW_SP_FLAG_UNSET ULONG_MAX
#define countof(a) (sizeof(a)/sizeof(*(a)))
struct spwd {
    char *sp_namp,*sp_pwdp;
    long sp_lstchg,sp_min,sp_max,sp_warn,sp_inact,sp_expire;
    unsigned long sp_flag;
};
struct spwd *sgetspent(char *);
struct passwd *sgetpwent(char *);
int isexpired(const struct passwd *,const struct spwd *);
bool is_valid_user_name(const char *,bool);
long shadowDay(void);
static inline bool streq(const char *a,const char *b) { return !strcmp(a,b); }
static inline bool strchriscntrl_c(const char *s) {
    for (;*s;s++) if ((unsigned char)*s<32 || *s==127) return true;
    return false;
}
static inline char *stpsep(char *s,const char *sep) {
    char *p=strpbrk(s,sep);
    if (p) *p++=0;
    return p;
}
static inline size_t strsep2arr(char *s,const char *sep,size_t n,char **out) {
    size_t i=0;
    while (s && i<n) { out[i++]=s; s=stpsep(s,sep); }
    return s?n+1:i;
}
static inline int parse_flag(unsigned long *out,const char *s) {
    if (!*s || strspn(s,"0123456789")!=strlen(s)) return -1;
    errno=0; *out=strtoul(s,NULL,10);
    return errno?-1:0;
}
static inline int parse_days(long *out,const char *s) {
    unsigned long x;
    if (parse_flag(&x,s) || x>LONG_MAX) return -1;
    *out=x;
    return 0;
}
static inline int get_uid(const char *s,uid_t *id) {
    unsigned long x;
    if (parse_flag(&x,s) || x>=UINT16_MAX) return -1;
    *id=x;
    return 0;
}
static inline int get_gid(const char *s,gid_t *id) {
    unsigned long x;
    if (parse_flag(&x,s) || x>=UINT16_MAX) return -1;
    *id=x;
    return 0;
}
static inline long daySum(const long *values,unsigned n) {
    long sum=0;
    for (unsigned i=0;i<n;i++) {
        if (values[i]>LONG_MAX-sum) return LONG_MAX;
        sum+=values[i];
    }
    return sum;
}
#define addsl(...) daySum((long[]){__VA_ARGS__},sizeof((long[]){__VA_ARGS__})/sizeof(long))
