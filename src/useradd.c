// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "session.h"
int main(int argc,char **argv) {
    OsAccount a={0};
    if (argc!=4 || strcmp(argv[1],"-u") || strlen(argv[3])>=sizeof a.name) {
        puts("usage: useradd -u UID NAME"); return 2;
    }
    char *end;
    unsigned long uid=strtoul(argv[2],&end,10);
    if (!uid || uid>=65535 || *end) return 2;
    a.uid=a.gid=uid;
    strcpy(a.name,argv[3]);
    if (request(ACCOUNT_ADD_LOCKED,&a)) { perror("useradd"); return 1; }
    puts("Account created. Set a password with passwd.");
    return 0;
}
