// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "session.h"
int main(int argc,char **argv) {
    OsAccount a={0};
    if (argc!=4 || (strcmp(argv[1],"-M") && strcmp(argv[1],"-E")) ||
        strlen(argv[2])>=sizeof a.replacement || strlen(argv[3])>=sizeof a.name) {
        puts("usage: chage -M MAX_DAYS NAME | chage -E EPOCH_DAY NAME");
        return 2;
    }
    strcpy(a.name,argv[3]);
    strcpy(a.replacement,argv[2]);
    if (request(argv[1][1]=='M'?ACCOUNT_MAX_DAYS:ACCOUNT_EXPIRE,&a)) { perror("chage"); return 1; }
    return 0;
}
