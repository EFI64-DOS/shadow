// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "security/pam_appl.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define USE_PAM 1
#define _(s) (s)
static inline char *strzero(char *s) {
    volatile char *p=s;
    while (*p) *p++=0;
    return s;
}
static inline char *stpsep(char *s,const char *sep) {
    char *p=strpbrk(s,sep);
    if (p) *p++=0;
    return p;
}
void do_pam_passwd(const char *,bool,bool);
int do_pam_passwd_non_interactive(const char *,const char *,const char *);
