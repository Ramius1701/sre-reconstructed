// The host terminal on Windows (see host.h): a console, a pipe or file
// as standard input and output, or a door's socket from DOOR32.SYS.
#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <stdlib.h>
#include "host.h"
#include "port.h"

#pragma comment(lib, "ws2_32.lib")

static SOCKET g_sock = INVALID_SOCKET;
static HANDLE g_in = INVALID_HANDLE_VALUE;
static HANDLE g_out = INVALID_HANDLE_VALUE;
static DWORD g_intype = FILE_TYPE_UNKNOWN;
static int g_conin = 0, g_conout = 0;
static DWORD g_savedin, g_savedout;
static UINT g_savedcp, g_savedincp;
static int g_inited = 0;
static volatile LONG g_hangup = 0;
static int g_eof = 0;

void HostUseSocket(intptr_t handle)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    g_sock = (SOCKET)handle;
    // The game writes a character at a time and flushes when it waits for
    // a key; don't hold small writes back.
    BOOL on = TRUE;
    setsockopt(g_sock, IPPROTO_TCP, TCP_NODELAY, (const char *)&on, sizeof(on));
}

int HostIsSocket()
{
    return g_sock != INVALID_SOCKET;
}

// Closing the console window is a hangup: the game saves and exits.
static BOOL WINAPI OnConsoleEvent(DWORD type)
{
    if (type == CTRL_CLOSE_EVENT || type == CTRL_LOGOFF_EVENT || type == CTRL_SHUTDOWN_EVENT) {
        InterlockedExchange(&g_hangup, 1);
        return TRUE;
    }
    return type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT;   // keys, not signals
}

void HostTermInit()
{
    g_inited = 1;
    SetConsoleCtrlHandler(OnConsoleEvent, TRUE);
    if (g_sock != INVALID_SOCKET)
        return;
    _setmode(0, _O_BINARY);
    _setmode(1, _O_BINARY);
    g_in = GetStdHandle(STD_INPUT_HANDLE);
    g_out = GetStdHandle(STD_OUTPUT_HANDLE);
    g_intype = GetFileType(g_in);
    DWORD mode;
    if (g_intype == FILE_TYPE_CHAR && GetConsoleMode(g_in, &mode)) {
        g_conin = 1;
        g_savedin = mode;
        g_savedincp = GetConsoleCP();
        SetConsoleCP(437);
        // Raw keys: no line editing, no echo, Ctrl+C as a key; arrows and
        // the like as ANSI sequences, as a terminal sends them.
        SetConsoleMode(g_in, ENABLE_VIRTUAL_TERMINAL_INPUT);
    }
    if (GetFileType(g_out) == FILE_TYPE_CHAR && GetConsoleMode(g_out, &mode)) {
        g_conout = 1;
        g_savedout = mode;
        g_savedcp = GetConsoleOutputCP();
        // The game's text is code page 437 with ANSI colours.
        SetConsoleOutputCP(437);
        SetConsoleMode(g_out, ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                                  DISABLE_NEWLINE_AUTO_RETURN);
    }
}

void HostTermRestore()
{
    if (g_conin) {
        SetConsoleMode(g_in, g_savedin);
        SetConsoleCP(g_savedincp);
        g_conin = 0;
    }
    if (g_conout) {
        SetConsoleMode(g_out, g_savedout);
        SetConsoleOutputCP(g_savedcp);
        g_conout = 0;
    }
}

int HostTermWrite(const char *s, int n)
{
    if (g_sock != INVALID_SOCKET) {
        int r = send(g_sock, s, n, 0);
        return r == SOCKET_ERROR ? -1 : r;
    }
    DWORD w = 0;
    if (!WriteFile(g_out, s, (DWORD)n, &w, 0))
        return -1;
    return (int)w;
}

// A console has key presses waiting; other events (key releases, focus,
// mouse, window size) are dropped.
static int ConsoleReady()
{
    for (;;) {
        INPUT_RECORD r;
        DWORD n = 0;
        if (!PeekConsoleInputA(g_in, &r, 1, &n) || n == 0)
            return 0;
        if (r.EventType == KEY_EVENT && r.Event.KeyEvent.bKeyDown && r.Event.KeyEvent.uChar.AsciiChar)
            return 1;
        ReadConsoleInputA(g_in, &r, 1, &n);
    }
}

int HostTermReady()
{
    if (g_hangup || g_eof)
        return 1;
    if (g_sock != INVALID_SOCKET) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(g_sock, &fds);
        timeval tv = { 0, 0 };
        return select(0, &fds, 0, 0, &tv) > 0;
    }
    if (g_conin)
        return ConsoleReady();
    if (g_intype == FILE_TYPE_PIPE) {
        DWORD avail = 0;
        if (!PeekNamedPipe(g_in, 0, 0, 0, &avail, 0))
            return 1;               // the pipe is closed: end of input
        return avail > 0;
    }
    return 1;                       // a file: a byte or its end
}

int HostTermRead()
{
    if (g_hangup || g_eof)
        return -1;
    unsigned char c;
    if (g_sock != INVALID_SOCKET) {
        int r = recv(g_sock, (char *)&c, 1, 0);
        if (r == 1)
            return c;
        g_eof = 1;
        return -1;
    }
    if (g_conin) {
        // Keys arrive as console events; wait for a key press.
        for (;;) {
            if (g_hangup)
                return -1;
            if (ConsoleReady())
                break;
            WaitForSingleObject(g_in, 100);
        }
    }
    DWORD n = 0;
    if (ReadFile(g_in, &c, 1, &n, 0) && n == 1)
        return c;
    g_eof = 1;
    return -1;
}

int HostHungUp()
{
    return g_hangup != 0;
}

int HostOutputIsTerminal()
{
    if (!g_inited)
        return _isatty(1);
    return g_conout;
}

// ---------------------------------------------------------------------
// POSIX functions port.h maps.

int gettimeofday(struct timeval *tv, void *)
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned long long t = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    t -= 116444736000000000ULL;     // 1601 to 1970, in 100 ns units
    tv->tv_sec = (long)(t / 10000000ULL);
    tv->tv_usec = (long)((t % 10000000ULL) / 10);
    return 0;
}

void usleep(useconds_t us)
{
    Sleep((us + 999) / 1000);
}

#endif
