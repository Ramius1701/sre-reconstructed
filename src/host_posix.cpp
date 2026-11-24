// The host terminal on POSIX systems (see host.h).
#ifndef _WIN32

#include "host.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <poll.h>
#include <errno.h>
#include <signal.h>

static struct termios g_saved;
static int g_rawmode = 0;
static int g_socket = 0;

// A hangup (SIGHUP, as when a server closes the terminal) is the end of
// the input, as a dropped carrier was: the game saves and exits.
static volatile sig_atomic_t g_hangup = 0;

static void OnHangup(int)
{
    g_hangup = 1;
}

// The socket becomes standard input and output, so the rest is the same.
void HostUseSocket(intptr_t handle)
{
    int fd = (int)handle;
    if (fd != 0)
        dup2(fd, 0);
    if (fd != 1)
        dup2(fd, 1);
    if (fd > 1)
        close(fd);
    g_socket = 1;
}

int HostIsSocket()
{
    return g_socket;
}

void HostTermInit()
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = OnHangup;      // no SA_RESTART: a waiting read returns
    sigaction(SIGHUP, &sa, 0);
    signal(SIGPIPE, SIG_IGN);      // a closed socket is an error, not a signal
    if (isatty(0) && tcgetattr(0, &g_saved) == 0) {
        struct termios t = g_saved;
        t.c_iflag &= ~(ICRNL | INLCR | IXON | ISTRIP);
        t.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);
        t.c_cc[VMIN] = 1;
        t.c_cc[VTIME] = 0;
        tcsetattr(0, TCSANOW, &t);
        g_rawmode = 1;
    }
}

void HostTermRestore()
{
    if (g_rawmode) {
        tcsetattr(0, TCSANOW, &g_saved);
        g_rawmode = 0;
    }
}

int HostTermWrite(const char *s, int n)
{
    for (;;) {
        ssize_t r = write(1, s, n);
        if (r < 0 && errno == EINTR)
            continue;
        return (int)r;
    }
}

int HostTermReady()
{
    if (g_hangup)
        return 1;
    struct pollfd p;
    p.fd = 0;
    p.events = POLLIN;
    p.revents = 0;
    return poll(&p, 1, 0) > 0;
}

int HostTermRead()
{
    unsigned char c;
    for (;;) {
        if (g_hangup)
            return -1;
        ssize_t r = read(0, &c, 1);
        if (r == 1)
            return c;
        if (r < 0 && errno == EINTR)
            continue;
        return -1;
    }
}

int HostHungUp()
{
    return g_hangup;
}

int HostOutputIsTerminal()
{
    return isatty(1);
}

#endif
