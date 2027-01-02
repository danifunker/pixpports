# PiXPMon

PiXPMon shows what the programs on your computer are doing behind the scenes: which files they open, which registry keys they read or change, and which programs start and end. Use it to find out, for example, where a program keeps its settings, or which file it is missing when it will not start.

It does the job of Filemon and Regmon from Sysinternals, and was written for PiXPSP1. Download it from [[Home]].

## Example: what does Notepad do when it starts?

The pictures below follow one example. Notepad is used only because every Windows has it; any other program works the same way.

### 1. Record

1. Start PiXPMon as an administrator. It begins recording at once, and shows every program.
2. Press Ctrl+X to clear the list.
3. Start Notepad, then close it.
4. Press Ctrl+E to stop recording.

Windows is always busy, so the list now has thousands of lines, and most are from other programs.

### 2. Show only Notepad

Press Ctrl+L to open the filter. Choose **Process** **is**, type `notepad.exe`, leave **Include**, then click **Add** and **OK**. The new rule is the last one in the list here. The rules above it are there from the start, and hide Windows' own housekeeping.

![The filter window, with a rule for notepad.exe added at the bottom](https://raw.githubusercontent.com/danifunker/pixpports/main/pixpmon/pictures/filter.png)

### 3. Read the list

Only Notepad's lines are left: 458 of 23,790. Each line is one thing Notepad did, in order, from its start at the top.

![The list, showing only what Notepad did](https://raw.githubusercontent.com/danifunker/pixpports/main/pixpmon/pictures/list.png)

- **Operation** is what it did: `Load Image` loads a program file or DLL, `CreateFile` opens or creates a file or folder, `RegOpenKey` opens a registry key.
- **Path** is the file or registry key.
- **Result** is how it went. `NAME NOT FOUND` means that it was not there. That is often normal: programs look for many things that are optional.

### 4. Look at one line

Double-click a line, or press Enter, to see all of it. In this one, Notepad read a registry value called `TSAppCompat`, and got the number 0.

![The details of one line: Notepad reading a registry value](https://raw.githubusercontent.com/danifunker/pixpports/main/pixpmon/pictures/event.png)

## Good to know

- PiXPMon remembers the filter. If the list stays empty the next time, press Ctrl+R to reset it.
- Ctrl+S saves the list as a CSV file, which a spreadsheet can open.
- The other keys, and how it works, are in [its README](https://github.com/danifunker/pixpports/blob/main/pixpmon/README.PIXP.md).
