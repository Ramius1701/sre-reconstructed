// Portability between POSIX systems and Windows (MSVC).  POSIX names the
// rest of the source uses are mapped to the Windows C runtime here; the
// terminal itself is in host.h.
#ifndef SRE_PORT_H
#define SRE_PORT_H

#include <time.h>

#ifdef _WIN32

#include <io.h>
#include <direct.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdint.h>

typedef intptr_t ssize_t;
typedef unsigned int useconds_t;

// Files the game opens with open() hold binary records: no text-mode
// translation of line ends.
#define SRE_O_BINARY O_BINARY

// open, read, write, close, lseek, chdir and fileno are in the C runtime
// under their POSIX names.
#define mkdir(path, mode) _mkdir(path)
#define ftruncate(fd, len) _chsize_s((fd), (len))

#if !defined(_WINSOCK2API_) && !defined(_WINSOCKAPI_)
struct timeval {                // as Winsock defines it
    long tv_sec;
    long tv_usec;
};
#endif
int gettimeofday(struct timeval *tv, void *tz);
void usleep(useconds_t us);

inline struct tm *gmtime_r(const time_t *t, struct tm *out)
{
    return gmtime_s(out, t) == 0 ? out : 0;
}

inline struct tm *localtime_r(const time_t *t, struct tm *out)
{
    return localtime_s(out, t) == 0 ? out : 0;
}

#else

#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>

#define SRE_O_BINARY 0

#endif

#endif
