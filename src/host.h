// The host's terminal: the line to the player, in place of the FOSSIL
// driver.  It is standard input and output (a terminal, a pipe or a
// file), or a door's socket (DOOR32.SYS, comm type 2).  host_posix.cpp
// and host_win32.cpp implement it.
#ifndef SRE_HOST_H
#define SRE_HOST_H

#include <stdint.h>

// Use the socket (a descriptor, or a Windows SOCKET handle) a BBS passed
// in DOOR32.SYS for the player's line.  Called before HostTermInit.
void HostUseSocket(intptr_t handle);
// 1 when the line is a socket, which carries Telnet.
int HostIsSocket();

// Raw input (no echo, no line editing) on a terminal; restored by
// HostTermRestore.
void HostTermInit();
void HostTermRestore();

// Write n bytes; the number written, or -1 when the line is gone.
int HostTermWrite(const char *s, int n);
// 1 if a byte, or the end of input, is waiting.
int HostTermReady();
// The next byte (waiting for one), or -1 at the end of input.
int HostTermRead();
// 1 once the line has hung up.
int HostHungUp();
// 1 if output goes to a terminal (for choosing UTF-8 output).
int HostOutputIsTerminal();

#endif
