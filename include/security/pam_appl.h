// SPDX-License-Identifier: MIT
#pragma once
#include "account.h"
typedef struct pam_handle pam_handle_t;
struct pam_message { int msg_style; const char *msg; };
struct pam_response { char *resp; int resp_retcode; };
struct pam_conv {
    int (*conv)(int,const struct pam_message **,struct pam_response **,void *);
    void *appdata_ptr;
};
enum { PAM_SUCCESS=0, PAM_CONV_ERR=19, PAM_PROMPT_ECHO_OFF=1, PAM_PROMPT_ECHO_ON,
       PAM_ERROR_MSG, PAM_TEXT_INFO, PAM_CHANGE_EXPIRED_AUTHTOK=32, PAM_SILENT=32768 };
int pam_start(const char *,const char *,const struct pam_conv *,pam_handle_t **);
int pam_end(pam_handle_t *,int);
int pam_authenticate(pam_handle_t *,int);
int pam_chauthtok(pam_handle_t *,int);
int edos_pam_session(pam_handle_t *,const char *command);
int pam_open_session(pam_handle_t *,int);
const char *pam_strerror(pam_handle_t *,int);
extern const struct pam_conv conv;
