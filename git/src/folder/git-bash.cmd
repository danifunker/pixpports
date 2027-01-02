@echo off
rem Git Bash: the shell of BusyBox with Git, in the folder given (or the one of the user)
set "GITDIR=%~dp0"
if not defined HOME set "HOME=%USERPROFILE%"
set "PATH=%GITDIR%bin;%PATH%"
set "ENV=%GITDIR%etc\bashrc"
if not "%~1"=="" cd /d "%~1"
if "%~1"=="" cd /d "%HOME%"
title Git Bash
"%GITDIR%bin\sh.exe" -i
