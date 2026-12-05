# AberMUD IV (4.100.4) — Linux Revival

Modern 64-bit Linux / WSL2 revival of **AberMUD v4.100.4** (Phoenix / Mycroft), with the classic **port `6715`** Telnet daemon (`abermudd`), **33 zones**, **742 rooms**, **503 objects**, and **106 mobiles**.

## Quick Start (Linux / WSL2 Ubuntu)

### Prerequisites
- `gcc`, `make`, `awk`, and `libcrypt` (`libcrypt-dev` on Debian/Ubuntu)

### Build & Initialize
```bash
mkdir -p DATA/logs MSGS DESC SNOOP
make -f GNUmakefile all universe
```

### Start the Port 6715 Server
```bash
./start-server.sh
```
`start-server.sh` cleanly stops any previous sessions, refreshes `world_file` (preventing stale `"You're already on the system"` ghost slots), runs an initial world `reset` while preserving `DATA/player/user_file` and `DATA/player/uaf_rand`, and starts `abermudd` on TCP port `6715`.

To stop the server:
```bash
./stop-server.sh
```

### Connect
- **Telnet / MUD client** (Windows `telnet`, PuTTY, Mudlet, TinTin++, Linux `telnet`):
  ```bash
  telnet localhost 6715
  ```
- **Local play without the socket**:
  ```bash
  ./abermud
  ```
- Log in as `Root` on a fresh install to claim the built-in God account (level `10001`), or pick any name to start as a mortal.

## Key Modernization Fixes
- Replaced obsolete `<sgtty.h>` with POSIX `<termios.h>` in `key.c`.
- Added RFC 854 Telnet negotiation (`IAC WILL ECHO`, `IAC WILL SGA`), full `IAC` option/subnegotiation parsing, proper Backspace erase (`\b \b`), and automatic hidden password prompts on socket connections.
- Translated `\n` to `\r\n` automatically for socket output in `bprintf.c` (`kiputs`) so Windows `telnet` and strict Telnet clients render cleanly.
- Fixed `abermudd.c` for modern 64-bit Linux: `struct timeval` for `select()`, `setsid()` + `SIGHUP` ignore, `waitpid()`, and closing the listening socket in forked child processes so active sessions never block restarts.
- Fixed `generate.c` (`htonl()` byte order for `uaf_rand`, `shimge[4] = MAX_USERS` in `world_file`, and `static` buffer in `flags()`), `convertloc.c` string escaping, and GNU `awk` syntax across `*flag*.h.awk`.
- Replaced obsolete BSD APIs (`sys_errlist` → `strerror()`, `_doprnt` → `vfprintf()`, `errno.h`, standard `bsearch()`/`strcasecmp()`, and system `-lcrypt`).
