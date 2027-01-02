# PiXPMon for PiXPSP1

PiXPMon 1.0 shows what programs do with the registry and files, as they do it, and which programs start and end: for both ports of PiXPSP1 (Windows XP SP1
on the Raspberry Pi), 32-bit ARM and ARM64. It does here what Filemon and Regmon of Sysinternals did, whose licence does not allow passing them on.
Licence: MIT.

Written for this port. From [openprocmon](https://github.com/progmboy/openprocmon) (MIT) come the names of the operations and the way the filter works; its driver
needs a newer Windows.

In the pictures here, Notepad is only an example of a program to watch. This is the list with everything Notepad did as it started, and the other programs filtered out:

![The list, showing only what Notepad did](pictures/list.png)

Start `pixpmon.exe` as an administrator. Each line has the time, the program, the operation, the path, the result and more about it.

| | |
|---|---|
| Ctrl+E | stop and start watching |
| Ctrl+X | clear the list |
| Ctrl+L | the filter: by program, operation, path, result ... |
| Ctrl+F, F3 | find |
| Ctrl+J | open the key in Regedit, or the folder |
| Ctrl+S | save as CSV |

To see one program alone, add a rule to the filter (Ctrl+L), like the last one here, for `notepad.exe`. Ctrl+R takes your rules away again:

![The filter window, with a rule for notepad.exe added at the bottom](pictures/filter.png)

Double-click a line to see all of it. Here Notepad read a value of the registry:

![The details of one line](pictures/event.png)

The same step by step: [the wiki](https://github.com/danifunker/pixpports/wiki/PiXPMon).

Without its window: `pixpmon.exe /save FILE.csv /seconds 30` (`/all`: without the filter).

- On 2027-01-02 it was out for a short time as PixMon 1.0, the same program. If you have that: uninstall it and restart Windows before you start this one.
- The driver is loaded when PiXPMon starts and stays until Windows restarts; it notes nothing while PiXPMon is closed.
- What the memory manager reads and writes of a mapped file is not shown.

## Building

    ./build.sh                  # both ports: out/<port>/pixpmon

It needs PiXPSP1's kits of `tools/apps64`, with the DDK. `../nsis/make-installers.sh` makes the installer.

## How it works

`src/driver.c` puts itself before the system calls of the registry (the system has no other way to see them with results before Windows Vista), before the file systems
as a filter, and asks to be told of processes. `src/window.c` fetches the events and shows them.

## Runs

In QEMU on both ports (2027-01-02), not on a real board: the window with registry, file and process events, the filter,
`/save`, and on ARM64 finding, the window of one event, saving, jumping to a key, stopping and starting, and 142,000 events in a row. Failed opens are there with their whole paths.
Not tried: USB drives, network drives, days on end.
