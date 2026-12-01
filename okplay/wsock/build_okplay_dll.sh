#!/usr/bin/env bash
# Builds okplay wsock as okplay.dll with the game API (okplay/include/okplay_game.h): for a game that loads okplay
# itself instead of getting the wsock32.dll drop-in - rr95, the Road Rash 95 source port. Same source and okplay.ini
# as wsock32.dll; the game calls okplay's Winsock through okplay_winsock(). Output: bin/okplay/okplay.dll (32-bit).
set -e
here=$(cd "$(dirname "$0")" && pwd)
OK=$(cd "$here/.." && pwd)
source "$OK/../env.sh"
need_mingw32
OUT="$here/bin/okplay"
mkdir -p "$OUT"
CPU="-march=pentium-mmx -mtune=generic -D__USE_MINGW_ANSI_STDIO=0"
FLAGS="$CPU -DOKP_WSOCK -O2 -g -fno-omit-frame-pointer -Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type -Wno-format-truncation -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -include $OK/src/okp_stdio.h -I$OK/include -I$OK/src -I$here -I$here/games/nfs3 -I$here/games/roadrash"
windres -DOKP_WSOCK -I"$OK/src" -O coff -o "$OUT/okplay_res.o" "$here/wsock32.rc"   # the version, as Properties shows it
gcc $FLAGS -shared -o "$OUT/okplay.dll" "$OUT/okplay_res.o" "$here/wsock.c" "$here/games/roadrash/rr_fix.c" "$here/games/nfs3/nfs3_fix.c" "$here/games/nfs3/nfs3_menu.c" "$here/games/nfs3/nfs3_find.c" "$here/ddshow.c" "$here/nettrace.c" "$here/okplay.def" \
    $OK/src/net.c $OK/src/testchan.c $OK/src/rdv.c $OK/src/lan.c $OK/src/util.c $OK/src/compat.c $OK/src/crash.c $OK/src/report.c $OK/src/upnp.c $OK/src/okp_printf.c $OK/src/okbox.c $OK/src/ovl.c \
    -Wl,--enable-stdcall-fixup -Wl,--kill-at -static-libgcc -lws2_32 -liphlpapi -lwinhttp -lbcrypt -lversion -lgdi32
bash "$OK/../winedplay/check9x.sh" "$(cygpath -aw "$OUT/okplay.dll")" || true
echo "built $OUT/okplay.dll"
# the API test game: tests/rrsim.c (Road Rash's network pattern) loading okplay.dll through the game API, named like rr95
mkdir -p "$here/bin/apitest"
gcc $CPU -O2 -Wall -I$OK/include -include "$here/tests/apiwrap.h" -o "$here/bin/apitest/rr95.exe" "$here/tests/rrsim.c" -lws2_32
cp "$OUT/okplay.dll" "$here/bin/apitest/"
echo "built $here/bin/apitest/rr95.exe"
