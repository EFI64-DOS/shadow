// SPDX-License-Identifier: MIT
#include "port_pam.h"
#include "session.h"

struct pam_handle {
    struct pam_conv conversation;
    OsAccount account;
    int operation,authenticated;
};

static int converse(int n,const struct pam_message **messages,struct pam_response **out,void *arg) {
    if (n!=1 || messages[0]->msg_style!=PAM_PROMPT_ECHO_OFF) return PAM_CONV_ERR;
    char text[128]={0};
    int failed=input(messages[0]->msg,text,sizeof text,1);
    struct pam_response *r=failed?NULL:calloc(1,sizeof *r);
    if (r) r->resp=strdup(text);
    strzero(text);
    if (!r || !r->resp) { free(r); return PAM_CONV_ERR; }
    *out=r;
    return PAM_SUCCESS;
}
const struct pam_conv conv={converse,NULL};

static int prompt(pam_handle_t *h,const char *text,char *buffer) {
    struct pam_message message={PAM_PROMPT_ECHO_OFF,text};
    const struct pam_message *m=&message;
    struct pam_response *r=NULL;
    if (h->conversation.conv(1,&m,&r,h->conversation.appdata_ptr) || !r) return PAM_CONV_ERR;
    int rc=EINVAL;
    if (r->resp && *r->resp && strlen(r->resp)<128) { strcpy(buffer,r->resp); rc=0; }
    if (r->resp) free(strzero(r->resp));
    free(r);
    return rc;
}

int pam_start(const char *service,const char *name,const struct pam_conv *c,pam_handle_t **out) {
    if (!service || !name || !*name || strlen(name)>=32 || !c || !c->conv || !out) return EINVAL;
    int op=!strcmp(service,"login")?ACCOUNT_LOGIN:!strcmp(service,"su")?ACCOUNT_SU:
           !strcmp(service,"passwd") || !strcmp(service,"chpasswd")?ACCOUNT_CHANGE:-1;
    if (op<0) return EINVAL;
    pam_handle_t *h=calloc(1,sizeof *h);
    if (!h) return ENOMEM;
    h->operation=op;
    h->conversation=*c;
    strcpy(h->account.name,name);
    *out=h;
    return 0;
}

int pam_end(pam_handle_t *h,int status) {
    if (!h) return EINVAL;
    if (h->authenticated) efi64dos_syscall(SYS_ACCOUNT,ACCOUNT_CANCEL,0,0);
    strzero(h->account.password);
    strzero(h->account.replacement);
    free(h);
    return 0;
}

const char *pam_strerror(pam_handle_t *h,int status) {
    if (status==ENODEV) return "No hardware random source. Enable RDRAND (QEMU -cpu max).";
    return status==PAM_CONV_ERR?"Password conversation failed":strerror(status);
}

int pam_chauthtok(pam_handle_t *h,int flags) {
    if (!h || h->operation!=ACCOUNT_CHANGE || flags&~(PAM_CHANGE_EXPIRED_AUTHTOK|PAM_SILENT)) return EINVAL;
    OsAccount *a=&h->account;
    char confirm[128]={0};
    int rc=getuid()?prompt(h,"Current password: ",a->password):0;
    if (!rc) rc=prompt(h,"New password: ",a->replacement);
    if (!rc) rc=prompt(h,"Repeat password: ",confirm);
    if (!rc && strcmp(a->replacement,confirm)) rc=EINVAL;
    strzero(confirm);
    unsigned op=flags&PAM_CHANGE_EXPIRED_AUTHTOK?ACCOUNT_CHANGE_EXPIRED:ACCOUNT_CHANGE;
    if (!rc && request(op,a)) rc=errno;
    strzero(a->password);
    strzero(a->replacement);
    return rc;
}

int pam_authenticate(pam_handle_t *h,int flags) {
    if (!h || h->operation==ACCOUNT_CHANGE || flags) return EINVAL;
    h->authenticated=0;
    if ((h->operation==ACCOUNT_LOGIN || getuid()) && prompt(h,"Password: ",h->account.password))
        return PAM_CONV_ERR;
    if (request(h->operation,&h->account)) return errno;
    h->authenticated=1;
    return 0;
}

int pam_open_session(pam_handle_t *h,int flags) {
    if (flags) return EINVAL;
    return edos_pam_session(h,NULL);
}

int edos_pam_session(pam_handle_t *h,const char *command) {
    if (!h || !h->authenticated || (command && h->operation!=ACCOUNT_SU)) return EACCES;
    OsAccount *a=&h->account;
    if (setgid(a->gid) || setuid(a->uid) || efi64dos_syscall(SYS_CHDIR,(uintptr_t)a->home,0,0)) {
        perror("session");
        return 1;
    }
    char user[48],home[144],shell[144];
    snprintf(user,sizeof user,"USER=%s",a->name);
    snprintf(home,sizeof home,"HOME=%s",a->home);
    snprintf(shell,sizeof shell,"SHELL=%s",a->shell);
    char *env[]={user,home,shell,"PATH=C:/usr/bin;C:/bin",
                 "TERM=edos-256color","COLORTERM=truecolor",NULL};
    char *args[]={a->shell,command?"-c":NULL,(char *)command,NULL};
    execve(a->shell,args,env);
    perror("shell");
    return 1;
}
