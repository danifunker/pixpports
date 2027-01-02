# Process Hacker for PiXPSP1

Process Hacker 2.39 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: processes, services and network
connections of this computer, and what is inside a process. An unofficial build, not from the Process Hacker project (now
[System Informer](https://github.com/winsiderss/systeminformer)). Licence: GNU GPL 3 or later, with an exception.

It is the main program. Not here: the plug-ins (graphs of disks and network, .NET, online checks), and its kernel driver, without which a few
things of protected processes stay hidden.

## Building

    ./build.sh                  # both ports: out/<port>/ProcessHacker

It needs the SDK in PiXPSP1's build trees and a container with Microsoft C; see `../common/ms.sh`. `../nsis/make-installers.sh` makes the installer.

## Changes

| What | Why |
|---|---|
| stacks of threads (`src/compat.c`) | dbghelp.dll of PiXPSP1 cannot walk the stacks of ARM programs: unwinding of our own, for both processors |
| names of functions in them | the same library knows none without symbol files on ARM64: taken from what each module exports. So a name is the nearest exported function before the address, and may be another than the real one when the offset is large |
| the Network page | XP SP1 has no `GetExtendedTcpTable`: asked as its own `netstat -o` does. IPv4 only |
| the name of the processor | read from the registry: ARM has no `cpuid` |

## Runs

In QEMU on both ports (2027-01-02), not on a real board: the three pages, system information, and of a process the pages General, Threads with
stacks, Modules and Handles. Not tried: ending and suspending, running as another user, changing services, memory search.
