# okplay game API (okplay.dll)

Version: notes 2, 2026-12-04 - game API v1 (`okplay/include/okplay_game.h`), okplay wsock 0.3.17.

For a game that loads okplay itself instead of getting okplay's `wsock32.dll` dropped beside it - a source port such
as rr95 (Road Rash 95), or any game whose network DLL Windows won't let a drop-in replace (`ws2_32.dll` is a Windows
"known DLL"). The first user is rr95; the API is not tied to it.

## The rule: okplay decides, the game shows

`okplay.dll` is the same okplay as the `wsock32.dll` drop-in and the DirectPlay drop-in: same source, same `okplay.ini`
beside it. The room server (`server=`), transport, relay, redundancy, timeouts, room names, password hashing, build
checks, update notices and stats all stay in okplay and change for every game at once. The game only

1. sends its network calls through okplay's (`okplay_winsock` fills a table of okplay's Winsock functions - the
   same ones the drop-in exports),
2. says which connection the player picked in its own menu (`okplay_set_mode`: Original, Online, LAN),
3. passes on what the player typed (`okplay_host_password`, `okplay_join_password`) and shows okplay's notices and
   questions in its own UI (`okplay_ui_take` / `okplay_ui_answer`).

With `okplay_set_ui_ingame(1)` okplay never opens a window: nothing pops out of a full-screen game, and a port can
draw everything in its own style.

## The promise: a game builds once, okplay updates on its own

A game loads `okplay.dll` at run time (`LoadLibrary` + `GetProcAddress`); it never links okplay. So a new
`okplay.dll` - a new room server, transport fixes, better netcode fixes, new notices - reaches the players by
replacing the DLL beside the game, with no new build of the game. For that:

- **v1 never changes.** No v1 function is removed, renamed or given other arguments or meaning, and
  `okplay_api_version()` stays >= 1. Structures passed in carry their size first (`okplay_winsock_table.size`), so
  they can grow at the end.
- **Something new is v2, beside v1.** A game that wants it checks `okplay_api_version() >= 2` (or that
  `GetProcAddress` finds the new function) and otherwise keeps using v1. Only a game that wants a new feature
  needs a new build; older builds keep working with every newer okplay.
- **The game falls back.** No `okplay.dll`, or one without the functions it needs: the game's original
  networking, never an error the player has to deal with.
- Settings stay in `okplay.ini` beside `okplay.dll`; okplay decides (server, timeouts, the `rr_*` fixes).

## A typical game

```c
HMODULE ok = LoadLibraryA("okplay.dll");          /* only when the player turned okplay on */
okplay_winsock_table W = { sizeof(W) };
if (ok && okplay_api_version() >= 1 && okplay_winsock(&W)) {
    okplay_set_ui_ingame(1);
    /* every socket call goes through W.socket, W.sendto, W.recvfrom, ... from now on */
}
/* the connection menu: "Oldkid.net Online" -> okplay_set_mode(OKPLAY_MODE_ONLINE), "Oldkid.net LAN" ->
 * OKPLAY_MODE_LAN, the game's own TCP/IP -> OKPLAY_MODE_ORIGINAL (okplay passes everything to Windows) */
```

- **Hosting**: the game hosts as usual (its LAN adverts become okplay's room). When `okplay_host_password_pending()`
  says so, ask the player for an optional password and answer `okplay_host_password(typed or NULL)`; the room is
  listed after the answer.
- **The game list** is the game's own: okplay delivers each room's advert from the host's okplay address
  (`okplay_my_address()` is this PC's, the one to advertise). `okplay_room_info(address)` tells a list entry's
  lock, players and whether the host runs a build okplay doesn't know races with ours (`other_build`: ask, then
  `okplay_join_anyway`).
- **Joining a locked room**: ask before joining and call `okplay_join_password(address, typed)`. If the game joins
  without one, okplay holds what it sends and queues `OKPLAY_UI_PASSWORD_NEEDED` (address and name in the texts);
  a refused password comes back as `OKPLAY_UI_WRONG_PASSWORD` while the game's join still waits - ask again, or
  `okplay_join_password(address, NULL)` to give up.
- **Notices** (`okplay_ui_take`, answer each with `okplay_ui_answer`): wrong password, password needed, game full,
  no answer from the host, a newer okplay, room server unreachable, no network, and two yes/no questions (send a
  crash report, send connection reports).
- **A game whose join gives up quickly** (Road Rash: about 5 s): after `okplay_join_password`, poll
  `okplay_join_status(address)` (0 waiting, 1 let in, -1 turned away) and only then let the game join.
- **Road Rash's netcode fixes** (a source port: rr95). The same fixes okplay applies to the 1996 and Steam/GOG exes
  (`games/roadrash/rr_fix.c`, okplay.ini `rr_*` keys), called by the game at its own hook points instead of patched
  in. `okplay_rr_fixes()` switches them on and says which two the game's own source applies (`OKPLAY_RR_HISTORY`:
  the report-history count per rider; `OKPLAY_RR_OWNERS`: the host's AI-owner resend on the steps it runs on).
  `okplay_rr_report` after each filed rider report, `okplay_rr_pre` for the step to guess a remote rider for (the
  clock correction, agreed with the other okplay through its 'R' messages - rr95 and the exes with okplay alike),
  `okplay_rr_post` on the guess before it is drawn (glide, gravity, upward limit). Clock exchange and the AI-echo
  filter ride okplay's transport (Oldkid.net Online/LAN), as for the exes.

## Build and test

- `okplay/wsock/build_okplay_dll.sh` builds `bin/okplay/okplay.dll` (32-bit) and the API test game
  `bin/apitest/rr95.exe`: `tests/rrsim.c` (Road Rash's network pattern) built with `tests/apiwrap.h`, so its calls
  go through the API and a helper thread plays the game's UI part (`APISIM_MODE`, `APISIM_HOSTPW`, `APISIM_JOINPW`,
  `APISIM_JOINPW2`).
- Tested 2026-12-01, one PC, LAN Play: the host's password through the API, the joiner's list showing the lock,
  "password needed" -> a wrong password -> "wrong password" -> the right one -> joined, both sides `RESULT ok`, no
  window opened.
- The Road Rash profile knows `rr95.exe`; any rr95 build counts as racing the 1996 CD and Steam/GOG builds (same
  protocol).
- Tested 2026-12-04 (before merging into main): the release gate's Winsock steps (60 of 60 network scenarios); the
  API test game, wrong-then-right password, 3 of 3; rr95 on two machines over Online Play (name, lock marker,
  wrong password refused, right one let in); Steam Road Rash with this build's `wsock32.dll` racing an rr95 host
  (build check passed, clock offset agreed both ways).

## Getting okplay.dll

- **Players**: from [oldkid.net](https://oldkid.net/aoe2net/) (since v0.8.9: the download's `rr95` folder), or the
  file alone from the [GitHub release](https://github.com/Patrick-Working/okplay/releases/latest) -
  `https://github.com/Patrick-Working/okplay/releases/latest/download/okplay.dll` is always the newest, and
  `.../releases/download/v0.8.9/okplay.dll` a fixed one. Put `okplay.dll` (and `okplay.ini`, optional) beside the
  game's exe.
- **Building it**: on Windows with MSYS2's 32-bit compiler (`pacman -S mingw-w64-i686-gcc`), from this repository:

  ```
  bash env.sh                              # shows what it found
  bash okplay/wsock/build_okplay_dll.sh    # okplay/wsock/bin/okplay/okplay.dll (+ the API test game)
  ```

  Copy `okplay/wsock/bin/okplay/okplay.dll` and `winedplay/package/okplay.ini` (replace `{{BRAND}}` and
  `{{VERSION}}`, or start from an empty `okplay.ini` - every setting has a default) beside the game.
  `okplay.dll` is 32-bit, for 32-bit games.
