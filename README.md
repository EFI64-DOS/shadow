# Shadow for EFI64-DOS

This is a scoped port of [shadow](https://github.com/shadow-maint/shadow).
The combined build checks out the pinned revision in `upstream/`, copies
the selected files into the build tree and applies `edos.patch` there.
The kernel uses shadow's passwd and shadow parsers, account name validation
and expiry checks. The password change and non-interactive conversations
come from shadow's PAM helpers. CHPASSWD.EXE builds the PAM path of
upstream chpasswd. The interactive login, su and passwd programs use native EDOS front ends.

## Account administration

The installer also ships upstream Shadow 4.18.0 useradd, userdel, usermod,
groupadd, groupdel, groupmod, chage, gpasswd, grpck, pwck, pwconv and
grpconv as dynamically linked x86-64 ELF programs. The shadow-tools target
downloads a pinned release archive with generated configure scripts, checks
its SHA-256 and builds against the guest SysV musl loader. It uses Shadow's
hard-link locks on EFS. The upstream command parsers and help are retained.
Mail spool creation is disabled and the default shell is /bin/sh.exe.
Use the native passwd utility for EFI64-DOS password verifiers.

Run administration commands as root. For example, on a disposable system
use the following commands to create, rename and remove a test account.

```sh
useradd -m -s /bin/sh.exe demo
usermod -l example demo
userdel -r example
```

The last command deletes the account's home and its contents. The mail
spool warning is expected when there is no local mailbox. A rename alone
leaves the home directory name unchanged.

## Installed systems

Setup creates the first administrator and locks direct root password login.
Use `sudo -i` with your own password. Use `su NAME` or `su NAME -c command`
to switch to another account. Non-root callers authenticate as the target.

## Provisioning an unconfigured development image

Use a writable EFS installation, a CPU with RDRAND (QEMU `-cpu max`),
and the matching kernel and utilities. The unconfigured system boots as
root. Provision root before creating other users. Enter passwords at the
non-echoing prompts.

```sh
passwd root 0
useradd -u 1001 alice
passwd alice
passwd -S alice
login alice
```

* `passwd NAME UID [GID]` creates an account with a password.
  `useradd -u UID NAME` creates a locked account. The supplied login.defs
  enables private user groups and creates a home by default. Set a password to enable the account.
* `passwd [NAME]` changes a password. Non-root users must supply their
  current password and can change only their own account.
* `passwd -l NAME` and `passwd -u NAME` lock and unlock a password.
  `passwd -S NAME` prints the lock state and maximum age in days.
* `chage -M DAYS NAME` sets the maximum password age.
  `chage -E DAY NAME` sets an absolute expiry in days since 1970-01-01.
  A root password reset or age adjustment is needed to recover an expired
  login. Check the system clock before setting expiration dates.
* `chpasswd` accepts newline-terminated `name:password` records on stdin
  as foreground root. Use a private pipe. Each input record commits
  individually. Avoid writing plaintext passwords in shell history.

The root-owned `/etc/passwd` (0644) contains identity and shell data.
The root-only `/etc/shadow` (0600) uses nine fields. EDOS stores an
EDOS-specific PBKDF2-HMAC-SHA256 verifier with 600,000 iterations and
16 random salt bytes. External crypt(3) tools cannot verify this format.
A legacy database migrates on a successful password login with entropy
or a database update. Remaining legacy verifiers upgrade individually.
The kernel serializes changes and replaces each file by rename, writing
shadow first. The two renames are not a single power-fail transaction.
Back up the volume before migration.

## PAM subset

Link `EFI64DOS::pam` and include `<security/pam_appl.h>`. Start a
transaction with `pam_start` and a password conversation. For login or
su, `pam_authenticate` performs the mandatory password and account checks
in the kernel. On success `pam_open_session` sets the group and user,
changes to the home directory and executes the account shell with a fresh
environment. It returns only on failure. For passwd and chpasswd use
`pam_chauthtok`. End abandoned transactions with `pam_end`.

The kernel rejects disabled and expired logins, honors `/etc/nologin`
for non-root accounts and grants one credential transition. Optional
root-owned service files can require more checks. The directory and
files must not be group- or world-writable. Each file is limited to
2048 bytes. Use one rule per line with the exact spacing below.
Unknown rules fail closed.

| File | Example rule | Effect |
| --- | --- | --- |
| /etc/pam.d/passwd | `password required pam_minlen min=12` | Minimum new password length in bytes |
| /etc/pam.d/login | `auth required pam_securetty` | Restrict root login to physical virtual terminals |
| /etc/pam.d/su | `auth required pam_wheel gid=10` | Require primary GID 10 for non-root su to root |

These are built-in EDOS policies. The port does not load Linux PAM
modules. The group database records supplementary memberships, but
the kernel's file permission checks use the primary group. Linux-specific
security frameworks and the full Shadow suite are outside this port.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE), subject to the exceptions listed there.
