# Process Hacker with Microsoft C (../../common/ms.sh), run by ../build.sh in /src/prochacker
S := /src/prochacker/out/src
O := /src/prochacker/out/$(PORT)
D := $(O)/ProcessHacker
F := -nologo -c -MT -O2 -Gy -GS- -GF -W1 -wd4996 -wd5105 -wd4819 -DNDEBUG -D_WINDOWS -D_PHLIB_ -D_CRT_SECURE_NO_WARNINGS -DUNICODE -D_UNICODE $(if $(filter arm64,$(PORT)),-DWIN64,-DWIN32) -FI/src/prochacker/src/pixp.h -I/src/prochacker/src -I$(S)/phnt/include -I$(S)/phlib/include
PHL := $(shell cat /src/prochacker/out/phlib.txt)
APP := $(shell cat /src/prochacker/out/app.txt)
OBJ := $(patsubst %.c,$(O)/obj/%.obj,$(PHL) $(APP)) $(O)/obj/compat.obj
all: $(D)/ProcessHacker.exe
$(O)/obj/phlib/%.obj: $(S)/phlib/%.c /src/prochacker/src/pixp.h
	@mkdir -p $(dir $@); ccx $@ $< $(F)
# (pcre2 and mxml have their settings in their folders)
$(O)/obj/ProcessHacker/%.obj: $(S)/ProcessHacker/%.c /src/prochacker/src/pixp.h
	@mkdir -p $(dir $@); ccx $@ $< $(F) -D_PHAPP_ -I$(S)/ProcessHacker/include $(if $(findstring /pcre/,$@),-DHAVE_CONFIG_H -DPCRE2_CODE_UNIT_WIDTH=16 -DPCRE2_STATIC)
$(O)/obj/compat.obj: /src/prochacker/src/compat.c /src/prochacker/src/pixp.h
	@ccx $@ $< $(F)
$(O)/obj/%.res: $(S)/ProcessHacker/%.rc
	@cd $(S)/ProcessHacker && rc -nologo -I/src/prochacker/src -DNDEBUG -DUNICODE -D_UNICODE -fo$@ $*.rc > $@.log 2>&1 || { echo "RC FAIL $*"; tr -d '\r' < $@.log | head; exit 1; }
$(D)/ProcessHacker.exe: $(OBJ) $(O)/obj/ProcessHacker.res $(O)/obj/version.res
	@mkdir -p $(D); printf 'Z:%s\n' $(OBJ) > $(O)/obj/ph.rsp; xplink -subsystem:windows -entry:wWinMainCRTStartup -def:$(S)/ProcessHacker/ProcessHacker.def -implib:$(O)/obj/ProcessHacker.lib -out:$@ @$(O)/obj/ph.rsp $(O)/obj/ProcessHacker.res $(O)/obj/version.res libcpmt.lib xpcrt.lib msvcrt.lib ntdll.lib winsta.lib comctl32.lib comdlg32.lib version.lib uxtheme.lib shlwapi.lib userenv.lib iphlpapi.lib ws2_32.lib winspool.lib msimg32.lib
