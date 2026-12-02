/* okplay_game.h - okplay's game API, version 1 (okplay.dll).
 *
 * For a game that loads okplay itself (rr95, the Road Rash 95 source port) instead of getting okplay's wsock32.dll
 * dropped beside it. okplay decides everything about the network - the room server (okplay.ini server=), transport,
 * relay, timeouts, room names, password hashing, build checks, update notices - exactly as in its wsock32.dll and
 * DirectPlay builds, from the same source and the same okplay.ini (next to okplay.dll). The game only:
 *   - sends its network calls through okplay's (okplay_winsock),
 *   - says which connection the player picked in its menu (okplay_set_mode),
 *   - passes on what the player typed (passwords) and answers okplay's notices in its own UI (okplay_ui_take/answer).
 * With okplay_set_ui_ingame(1) okplay never opens a window of its own.
 *
 * Load: LoadLibrary("okplay.dll"), check okplay_api_version() >= 1, call okplay_winsock(). All functions are __cdecl,
 * exported by these names. Addresses are IPv4 in network byte order (as in struct sockaddr_in). Strings are ANSI. */
#ifndef OKPLAY_GAME_H
#define OKPLAY_GAME_H

#include <winsock2.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OKPLAY_GAME_API_VERSION 1

/* the connections the game's menu offers (okplay_set_mode) */
#define OKPLAY_MODE_ORIGINAL 1   /* the game's own TCP/IP: okplay passes every call straight to Windows */
#define OKPLAY_MODE_ONLINE   2   /* Oldkid.net Online: internet games, listed on the room server */
#define OKPLAY_MODE_LAN      3   /* Oldkid.net LAN: same-network games, no internet needed */

/* what okplay_ui_take hands the game to show (a and b: texts as noted) */
#define OKPLAY_UI_NONE            0
#define OKPLAY_UI_WRONG_PASSWORD  3   /* the host turned the password away: ask again (okplay_join_password) or give up */
#define OKPLAY_UI_UPDATE          4   /* a newer okplay is out: a = its version. Answer 1 = the player wants it */
#define OKPLAY_UI_SERVER_DOWN     5   /* the room server can't be reached: a = server, b = why */
#define OKPLAY_UI_NO_NETWORK      6   /* TCP/IP networking isn't working on this PC */
#define OKPLAY_UI_CRASH_REPORT    7   /* question: send the report of okplay's last crash? answer 1 = yes, 0 = no */
#define OKPLAY_UI_CONN_REPORTS    8   /* question: send connection reports from now on? answer 1 = yes, 0 = no */
#define OKPLAY_UI_NO_ANSWER       11  /* the host never answered */
#define OKPLAY_UI_GAME_FULL       12  /* that game is full */
#define OKPLAY_UI_PASSWORD_NEEDED 13  /* the game joined a locked room without a password: a = address "a.b.c.d",
                                       * b = room name. Answer with okplay_join_password (or NULL to give up) */

typedef struct okplay_winsock_table {
    int size;   /* sizeof(okplay_winsock_table), set by the caller */
    SOCKET (WINAPI *socket)(int, int, int);
    int (WINAPI *bind)(SOCKET, const struct sockaddr *, int);
    int (WINAPI *closesocket)(SOCKET);
    int (WINAPI *connect)(SOCKET, const struct sockaddr *, int);
    int (WINAPI *sendto)(SOCKET, const char *, int, int, const struct sockaddr *, int);
    int (WINAPI *recvfrom)(SOCKET, char *, int, int, struct sockaddr *, int *);
    int (WINAPI *send)(SOCKET, const char *, int, int);
    int (WINAPI *recv)(SOCKET, char *, int, int);
    int (WINAPI *select)(int, fd_set *, fd_set *, fd_set *, const struct timeval *);
    int (WINAPI *ioctlsocket)(SOCKET, long, u_long *);
    int (WINAPI *setsockopt)(SOCKET, int, int, const char *, int);
    int (WINAPI *getsockopt)(SOCKET, int, int, char *, int *);
    int (WINAPI *getsockname)(SOCKET, struct sockaddr *, int *);
    int (WINAPI *getpeername)(SOCKET, struct sockaddr *, int *);
    int (WINAPI *listen)(SOCKET, int);
    SOCKET (WINAPI *accept)(SOCKET, struct sockaddr *, int *);
    int (WINAPI *shutdown)(SOCKET, int);
    int (WINAPI *gethostname)(char *, int);
    struct hostent *(WINAPI *gethostbyname)(const char *);
    int (WINAPI *WSAStartup)(WORD, LPWSADATA);
    int (WINAPI *WSACleanup)(void);
    int (WINAPI *WSAGetLastError)(void);
    void (WINAPI *WSASetLastError)(int);
    int (WINAPI *__WSAFDIsSet)(SOCKET, fd_set *);
} okplay_winsock_table;

typedef struct okplay_room {
    uint32_t address;        /* the host's okplay address (what the game's list shows the game at) */
    int locked;              /* 1 = it has a password: ask the player before joining (okplay_join_password) */
    int players, max_players;
    int other_build;         /* 1 = the host runs a build of the game okplay doesn't know races with ours: ask the
                              * player first (their_exe / our_exe), and okplay_join_anyway if they still want to */
    char name[64];           /* okplay's room name */
    char their_exe[64], our_exe[64];
} okplay_room;

int okplay_api_version(void);                       /* OKPLAY_GAME_API_VERSION of this okplay.dll */
int okplay_winsock(okplay_winsock_table *t);              /* fills t with okplay's Winsock functions; 1 = done */
void okplay_set_ui_ingame(int on);                  /* 1: okplay opens no window; everything goes to okplay_ui_take */
void okplay_set_mode(int mode);                     /* the player's pick in the game's connection menu */
uint32_t okplay_my_address(void);                   /* this PC's okplay address: the one the game should advertise */

int okplay_host_password_pending(void);             /* 1: the game started hosting and its room waits for the host's
                                                     * password (listed after okplay_host_password) */
void okplay_host_password(const char *typed);       /* NULL or "" = an open game */

int okplay_room_info(uint32_t address, okplay_room *out);    /* 1 = one of okplay's rooms is at that address */
void okplay_join_password(uint32_t address, const char *typed);   /* before (or when asked, while) joining a locked
                                                                   * room; NULL = give up joining it */
void okplay_join_anyway(uint32_t address);          /* the player wants to join a host with another build */
int okplay_join_status(uint32_t address);           /* after okplay_join_password: 0 = waiting for the host's answer,
                                                     * 1 = let in (the game's join goes straight through), -1 = turned
                                                     * away (ask again). A game whose join gives up quickly (Road Rash:
                                                     * about 5 s) checks the password this way before it joins */

int okplay_ui_take(char *a, int an, char *b, int bn);   /* the next OKPLAY_UI_* waiting (0: none) and its texts */
void okplay_ui_answer(int kind, int answer);         /* shown / answered: okplay drops it (questions: 1 yes, 0 no) */

/* [game: Road Rash] a source port (rr95) and okplay's Road Rash netcode fixes (rr_fix.c, okplay.ini rr_* keys). okplay
 * keeps the maths and the settings; the game calls these at its own hook points, on its game thread. Riders 0..15
 * (the game's rider slot); steps are the game's race steps (60 a second); pose: [0] across, [1] height, [2] along. */
#define OKPLAY_RR_HISTORY 1   /* the game keeps its report-history count per rider (its own is one for all riders) */
#define OKPLAY_RR_OWNERS  2   /* a host resends who runs which AI biker on the steps its resend runs on */
int okplay_rr_fixes(void);                          /* switches the fixes on; the OKPLAY_RR_* the game's own source applies */
void okplay_rr_report(int rider, int32_t step, int32_t across, int32_t height, uint32_t now);   /* a rider's
                                                     * report, just filed */
uint32_t okplay_rr_pre(int rider, uint32_t now);    /* the step to guess a remote rider for (the clock correction) */
void okplay_rr_post(int rider, int32_t *pose, uint32_t now, int ai);   /* the guess, before it is drawn (glide, gravity,
                                                     * upward limit: ai = 1 for an AI biker, 0 for a player) */

#ifdef __cplusplus
}
#endif
#endif
