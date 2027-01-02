# SQLite for PiXPSP1

SQLite 3.55.0 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64. An unofficial build, not from the SQLite project.

- `sqlite3.exe`: the shell. `sqlite3 file.db` opens a database; `.help` lists the commands.
- `sqldiff.exe`: the differences of two databases, as SQL.
- `sqlite3_rsync.exe`: copies a database that is in use; to another machine it needs an `ssh.exe`, which is not here.
- `sqlite3.dll` and the headers, for other programs.

Full-text search (FTS4, FTS5), R-Tree, GeoPoly, JSON, the mathematical functions, sessions and `dbstat` are in it. `sqlite3_analyzer` is not: it needs Tcl.
`sin`, `cos` and `tan` of numbers above 220 million give NULL, a fault of msvcrt.dll of PiXPSP1.
SQLite is in the public domain.

## Building

    ./build.sh                  # both ports: out/<port>/SQLite; ../curl/build.sh first (zlib's source)

It needs [ruststdwinnt4](https://github.com/danifunker/ruststdwinnt4) beside this repository, and clang 18. `../nsis/make-installers.sh` makes the installer.

## Runs

In QEMU on both ports (2027-01-02), not on a real board, with the same results on each: a script with FTS5, R-Tree, JSON, mathematics, SHA-3, a write-ahead
log, backup and dump, and `sqldiff` and `sqlite3_rsync` between two files of one machine. Not tried: `sqlite3_rsync` to another machine.
