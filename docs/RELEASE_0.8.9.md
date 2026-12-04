# Oldkid.net Online Play v0.8.9 - release notes

Released 2026-12-04. DirectPlay drop-in 0.8.9, Winsock edition (`wsock32.dll`) 0.3.17, new: `okplay.dll` 0.3.17.
Nothing changed on the wire: players on 0.8.3 to 0.8.8 keep playing with 0.8.9 players.

## New

- **rr95, the Road Rash 95 source port, online.** [rr95-online](https://github.com/Patrick-Working/rr95-online)
  loads `okplay.dll` (in the download's `rr95` folder) when its Options > Online Play is Enhanced: Oldkid.net
  Online and Oldkid.net LAN in its Mano-a-Mano menu, player names, passwords and okplay's notices drawn by the game
  (keyboard or controller), okplay's Road Rash netcode fixes called from rr95's own prediction code. rr95 races the
  Steam/GOG and CD editions of Road Rash that use `wsock32.dll`.
- **The game API** (`okplay.dll`, `okplay/include/okplay_game.h`, `docs/GAME_API.md`): any game or port can load
  okplay itself and show its lists and questions in its own menus. v1 never changes; a game builds once and gets
  every newer okplay by replacing the DLL.
- **Separate files on GitHub.** Each release file is also on the GitHub release (tag v0.8.9), so a project can
  fetch just `okplay.dll` (`releases/download/v0.8.9/okplay.dll`); `SHA256SUMS.txt` lists their checksums.
- Road Rash netcode settings for rr95 (`rr_lat`, `rr_slide_across`, `rr_snap_across`; `docs/GAME_ROADRASH.md`).
  The Steam/GOG and CD exes keep their 0.8.5 behaviour (a replay of recorded races gives the same result).

## Unchanged

- Age of Empires II and the other DirectPlay games, Road Rash (Steam/GOG/CD), Need for Speed III: same behaviour as
  0.8.8. The DirectPlay files are rebuilt and report 0.8.9.
- Carmageddon through dethrace stays in work (on main, not in this download).

## Tested

- rr95 on two machines over Oldkid.net Online (PC host with a password, a Windows 10 VM joining): name prompt, the
  locked game marked in the list, a wrong password refused, the right one let in.
- Steam Road Rash with `wsock32.dll` 0.3.17 joined an rr95 host on LAN Play and raced; build check passed, the
  race clocks agreed from both ends.
- The API test game (Road Rash's network pattern through `okplay.dll`): host password, wrong then right join
  password, link up - also with the packaged (stripped) `okplay.dll`.
- Not tested: rr95 between two homes; a real controller in rr95.
- Release gate: see the end of this file.

## Release gate (2026-12-04)

A short gate, as the DirectPlay drop-in's code is the same as 0.8.8's (one new helper used only by the Winsock
edition): everything up to `apidiff` from the full gate, then `run_local_quick`, `tcp_shim` and `nat_matrix`.
- Passed: all builds, site_upload_test, test_names, test_compat, fuzz, rdv_conformance, dp_hostile, gamefix_test,
  dp1switch_test, askagain_test, report_test, dp_askold, apidiff (875 the same, 29 deliberate, 0 unexpected),
  run_local_quick (12 of 12), tcp_shim (60 of 60), nat_matrix (22 of 25 router pairs, as theory says: the other 3
  are strict-NAT pairs hole punching can't cross).
- Failed: `enumfilter_test` - Windows' own DirectPlay TCP/IP provider would not start on the test PC (as at 0.8.7
  and 0.8.8; before any of our code is reached).
- Skipped: the PHP server tests (no PHP on the test PC); not run this time: run_local_full, run_local_extra,
  tcp_php, s1, s3, s4_full.
