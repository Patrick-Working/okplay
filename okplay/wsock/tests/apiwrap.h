/* apiwrap.h - builds tests/rrsim.c as a game that loads okplay.dll through the game API (okplay_game.h), like rr95:
 *   gcc -include tests/apiwrap.h tests/rrsim.c -o bin/apitest/rr95.exe   (build_okplay_dll.sh)
 * Its Winsock calls go through okplay_winsock(); a helper thread plays the game's own UI part, from the environment:
 *   APISIM_MODE=2|3       the connection picked in the "menu" (Online / LAN)
 *   APISIM_HOSTPW=...     the host's password (empty: an open game)
 *   APISIM_JOINPW=...     the password given when okplay says one is needed; APISIM_JOINPW2: after "wrong password"
 * and prints "API ..." lines for what okplay asked. okplay opens no window (okplay_set_ui_ingame(1)). */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "okplay_game.h"

static okplay_winsock_table OKW;
static int (*api_host_pending)(void);
static void (*api_host_pw)(const char *);
static int (*api_take)(char *, int, char *, int);
static void (*api_answer)(int, int);
static void (*api_join_pw)(uint32_t, const char *);

static DWORD WINAPI apisim_ui(LPVOID arg)
{
    int wrong = 0;
    (void)arg;
    for (;;) {
        char a[64], b[64];
        if (api_host_pending()) {
            const char *pw = getenv("APISIM_HOSTPW");
            printf("API host password asked - answering %s\n", pw && *pw ? "with one" : "none (open game)");
            fflush(stdout);
            api_host_pw(pw);
        }
        int k = api_take(a, sizeof(a), b, sizeof(b));
        if (k == OKPLAY_UI_PASSWORD_NEEDED || k == OKPLAY_UI_WRONG_PASSWORD) {
            const char *pw = getenv(k == OKPLAY_UI_WRONG_PASSWORD ? "APISIM_JOINPW2" : "APISIM_JOINPW");
            printf("API %s for %s - answering\n", k == OKPLAY_UI_WRONG_PASSWORD ? "wrong password" : "password needed", a);
            fflush(stdout);
            api_answer(k, 1);
            if (k == OKPLAY_UI_WRONG_PASSWORD && ++wrong > 3) pw = NULL;   /* (give up after a few) */
            api_join_pw(inet_addr(a), pw);
        } else if (k) {
            printf("API notice %d (%s %s)\n", k, a, b);
            fflush(stdout);
            api_answer(k, 0);
        }
        Sleep(50);
    }
    return 0;
}

__attribute__((constructor)) static void apisim_load(void)
{
    HMODULE m = LoadLibraryA("okplay.dll");
    if (!m) { printf("API okplay.dll not found\n"); exit(3); }
    int (*ver)(void) = (int (*)(void))(void *)GetProcAddress(m, "okplay_api_version");
    int (*table)(okplay_winsock_table *) = (int (*)(okplay_winsock_table *))(void *)GetProcAddress(m, "okplay_winsock");
    void (*ingame)(int) = (void (*)(int))(void *)GetProcAddress(m, "okplay_set_ui_ingame");
    void (*mode)(int) = (void (*)(int))(void *)GetProcAddress(m, "okplay_set_mode");
    api_host_pending = (int (*)(void))(void *)GetProcAddress(m, "okplay_host_password_pending");
    api_host_pw = (void (*)(const char *))(void *)GetProcAddress(m, "okplay_host_password");
    api_take = (int (*)(char *, int, char *, int))(void *)GetProcAddress(m, "okplay_ui_take");
    api_answer = (void (*)(int, int))(void *)GetProcAddress(m, "okplay_ui_answer");
    api_join_pw = (void (*)(uint32_t, const char *))(void *)GetProcAddress(m, "okplay_join_password");
    OKW.size = sizeof(OKW);
    if (!ver || ver() < 1 || !table || !table(&OKW) || !ingame || !mode || !api_host_pending || !api_take || !api_join_pw) {
        printf("API okplay.dll has no game API v1\n");
        exit(3);
    }
    ingame(1);
    const char *md = getenv("APISIM_MODE");
    mode(md ? atoi(md) : OKPLAY_MODE_LAN);
    CloseHandle(CreateThread(NULL, 0, apisim_ui, NULL, 0, NULL));
    printf("API okplay.dll game API v%d loaded, mode %s\n", ver(), md ? md : "3");
}

#define socket(a, b, c) OKW.socket(a, b, c)
#define bind(a, b, c) OKW.bind(a, b, c)
#define closesocket(a) OKW.closesocket(a)
#define connect(a, b, c) OKW.connect(a, b, c)
#define sendto(a, b, c, d, e, f) OKW.sendto(a, b, c, d, e, f)
#define recvfrom(a, b, c, d, e, f) OKW.recvfrom(a, b, c, d, e, f)
#define send(a, b, c, d) OKW.send(a, b, c, d)
#define recv(a, b, c, d) OKW.recv(a, b, c, d)
#define ioctlsocket(a, b, c) OKW.ioctlsocket(a, b, c)
#define setsockopt(a, b, c, d, e) OKW.setsockopt(a, b, c, d, e)
#define getsockname(a, b, c) OKW.getsockname(a, b, c)
#define gethostname(a, b) OKW.gethostname(a, b)
#define gethostbyname(a) OKW.gethostbyname(a)
#define WSAStartup(a, b) OKW.WSAStartup(a, b)
#define WSAGetLastError() OKW.WSAGetLastError()
