#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
set -eu
out=$1
mkdir -p "$out"
cd "$out"
archive=shadow-4.18.0.tar.xz
if [ ! -f "$archive" ]; then
    if [ "${EDOS_OFFLINE:-}" = ON ]; then
        echo "Missing offline archive $archive" >&2
        exit 1
    fi
    curl -fLsS --retry 3 "https://github.com/shadow-maint/shadow/releases/download/4.18.0/$archive" -o "$archive.part"
    mv "$archive.part" "$archive"
fi
echo "add4604d3bc410344433122a819ee4154b79dd8316a56298c60417e637c07608  $archive" | shasum -a 256 -c -
# Autoconf and libtool need a build path without whitespace.
tmp=$(mktemp -d /tmp/edos-shadow.XXXXXXXX)
trap 'unlink "$tmp/work"; rmdir "$tmp"' EXIT
ln -s "$PWD" "$tmp/work"
cd "$tmp/work"
tar xf "$archive"
# Use the installed shell and omit mailbox creation until a mail system is installed.
python3 - <<'PY'
from pathlib import Path
p=Path('shadow-4.18.0/src/useradd.c')
p.write_text(p.read_text().replace('def_shell = "/bin/bash"', 'def_shell = "/bin/sh.exe"')
    .replace('def_create_mail_spool = "yes"', 'def_create_mail_spool = "no"'))
PY
mkdir -p obj bin
cd obj
cat >cc <<'CC'
#!/bin/sh
root=$(dirname "$0")/../linuxmusl/installed
case " $* " in
    *" -c "*|*" -E "*|*" -S "*) ;;
    *" -shared "*) set -- "$@" -L"$root/lib" -lc ;;
    *) set -- "$@" -pie "$root/lib/crt1.o" -L"$root/lib" -lc -Wl,--dynamic-linker=/lib/ld-musl-x86_64.so.1 ;;
esac
exec clang --target=x86_64-linux-musl -fuse-ld=lld -Wno-unused-command-line-argument --sysroot="$root" -nostdlibinc -nostdlib -fPIC -I"$root/include" "$@"
CC
chmod +x cc
# musl's lckpwdf is a no-op. Use shadow's own EFS hard-link lock protocol.
if [ "$#" -gt 0 ]; then shift; fi
ac_cv_func_lckpwdf=no CC="$PWD/cc" AR=llvm-ar RANLIB=llvm-ranlib STRIP=llvm-strip CFLAGS="-O2" \
    ../shadow-4.18.0/configure --host=x86_64-linux-musl --prefix=/usr --sysconfdir=/etc \
    --disable-nls --without-libpam --without-libbsd --without-selinux --without-audit \
    --without-attr --without-acl --without-nscd --without-sssd --with-sha-crypt --without-yescrypt "$@"
make -j4 -C lib
tools="useradd userdel usermod groupadd groupdel groupmod chage gpasswd grpck pwck pwconv grpconv"
make -j4 -C src $tools
for tool in $tools; do
    cp "src/$tool" "../bin/$(echo "$tool" | tr '[:lower:]' '[:upper:]').EXE"
done
cp ../shadow-4.18.0/COPYING ../bin/SHADOW-LICENSE.txt
