Solar Realms Elite for Windows
==============================

Solar Realms Elite (SRE) is Amit Patel's BBS door game from 1995: players
build empires in one shared galaxy, a few turns a day.  This is Joe Shaw's
C++ reconstruction of version 0.994b (github.com/joeshaw/sre-reconstructed),
built for Windows, with DOOR32.SYS support for 32-bit BBSes.  Windows build:
github.com/Ramius1701/sre-reconstructed (branch "windows").

This folder is a new game, ready to set up.  sre.exe needs nothing else
installed.

Setting up
----------
1. Put this folder where your doors live, for example C:\doors\SRE.
2. Optionally, put your name in place of "Sysop" on the first and last
   lines of DOORFILE.SR (it is used only when you play locally).
3. In a console, in this folder, run:   sre.exe RESET
   Enter your name and your BBS's name, choose 2 (Reset the Game), name
   the galaxy, press Enter for each setting, then Q.

Running it as a door
--------------------
Add it to your BBS as a DOOR32 door, started in this folder:

    sre.exe /Door32=<path to the node's DOOR32.SYS>

For example, in RedialBBS:

    redial door add SRE --title "Solar Realms Elite" --door32 "C:\doors\SRE\sre.exe /Door32={dropfile}" --dir "C:\doors\SRE"

The player's name is the alias in DOOR32.SYS (or the real name), and the
time limit is the minutes left.  With comm type 2 the game uses the socket
in the file; otherwise it uses standard input and output, so it also runs
as a door that pipes them.  One player plays at a time, as in the original;
the day's maintenance runs when the first player of the day comes in.

The original only accepts dates up to 1999, so the game moves today's date
back 44 years (SRE_DATE_SHIFT); this works until December 11, 2043.

Sysop functions: sre.exe SYSOP, sre.exe EDIT, sre.exe USERLIST,
sre.exe MAINTENANCE.  The original's documentation is in DOCS.

Licence
-------
The original game (the data files here) is Copyright 1992-1995 Amit J
Patel, distributed as shareware.  The reconstructed source is a derivative
work of the original, distributed with Amit Patel's permission; to the
extent it is copyrightable it is Copyright 2026 Joe Shaw and licensed under
the MIT licence, as are the Windows changes.  See README.md in the source.
