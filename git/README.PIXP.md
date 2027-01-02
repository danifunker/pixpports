# Git Bash for PiXPSP1

Git 2.98.0 with a shell, for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64. An unofficial build, not from the Git
or the Git for Windows project. Licence: GNU GPL 2.

Start `git-bash.cmd`, or with the installer "Git Bash" in the Start menu, or "Git Bash Here" on a folder. In a command prompt `bin\git.exe` works too.

| | |
|---|---|
| Git | 2.98.0, with curl 8.24.0 and Mbed TLS: https with TLS 1.3, certificates checked against Mozilla's list |
| The shell | the one of BusyBox, with its 170 tools (`ls`, `grep`, `sed`, `awk`, `less`, `vi`, `tar` ...). The prompt shows the branch |
| SSH | plink of PuTTY 0.83, behind a small `ssh` |

## What differs from Git Bash on a PC

- **The shell is not the real bash**: that one needs MSYS2, which needs a newer Windows. Most scripts run; arrays do not, nor `[[ x == a* ]]` as bash has it.
- **SSH keys are PuTTY's** (`.ppk`). Make one, or turn one of OpenSSH into it, with `bin\puttygen.exe`; `bin\pageant.exe key.ppk` holds it, and Git then uses it.
- `git log` and others show no colours, for the `less` of BusyBox takes them out; `git --no-pager log` has them. `git commit` opens `vi`; for another editor:
  `git config --global core.editor notepad`.
- No Perl, Python or Tcl: `git add -p` works, `git send-email`, `git svn`, `gitk` and `git gui` are not here. No Git LFS, no credential manager: for https a token is asked for.
- `git help` opens the pages at git-scm.com.

## Building

    ../curl/build.sh; ../busybox/build.sh
    ./build.sh                  # both ports: out/<port>/Git

It needs clang and ruststdwinnt4; see `../common/nt4cc.sh`. `../nsis/make-installers.sh` makes the installer.

## Changes

`patches/01-git-xp.diff`:

| File | Why |
|---|---|
| `compat/mingw.c` | functions XP has not got; and on FAT, where files have no owner, the repositories of fixed disks count as one's own (those on USB sticks do not: Git says what to do) |
| `compat/nonblock.c` | pipes that do not wait, by the call XP has |
| `http.c` | waits half a second at most at a time: else a refused connection took five minutes |
| `config.mak.uname` | no threads and consoles of newer versions |

## Runs

In QEMU on both ports (2027-01-02), not on a real board: clone and push over https, a certificate that is not trusted refused, a clone from GitHub, clone and push
over SSH with a key, hooks, a merge with a conflict, stash, rebase, a submodule; in the window the prompt, `git log`, and `git commit` with `vi`; on ARM64 the question
about an unknown SSH server. Not tried: large repositories, `git add -p` at length, `git daemon`.
