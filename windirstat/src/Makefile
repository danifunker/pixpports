# WinDirStat with Microsoft C and the apps kit of PiXPSP1 (tools/apps64), by ../build.sh in the container
W := $(S)/windirstat
C := -nologo -c -W1 -O1 -EHsc -GR -Zc:forScope- -Zc:wchar_t- -Zc:twoPhase- -wd4430 -DWIN32 -D_WINDOWS -DNDEBUG -D_AFXDLL -D_AFX_NOFORCE_LIBS -DUNICODE -D_UNICODE -FI$(H)/src/wds.h -I$(W) -I$(H)/src -I$(KIT)/inc/mfc42 $(CX)
M := $(if $(filter arm64,$(A64_CPU)),arm64,arm)
SRC := $(wildcard $(W)/*.cpp) $(S)/common/commonhelpers.cpp $(S)/common/platform.cpp $(wildcard $(H)/src/*.cpp)
OBJ := $(patsubst %.cpp,$(O)/%.obj,$(notdir $(SRC)))
VPATH := $(W):$(S)/common:$(H)/src
LANGS := $(patsubst $(S)/%/windirstat.rc,%,$(wildcard $(S)/wdsr0*/windirstat.rc))
all: $(O)/windirstat.exe $(LANGS:%=$(O)/%.dll)
$(O)/%.obj: %.cpp $(H)/src/wds.h
	@cl $(C) -Fo$@ $< > $@.log 2>&1 || { echo "CC FAIL $<"; grep -m$(ERRS) -aE "error|fatal" $@.log; rm -f $@; exit 1; }
$(O)/windirstat.exe: $(OBJ) $(O)/windirstat.res
	@link -nologo -release -opt:ref -subsystem:windows -entry:wWinMainCRTStartup -out:$@ $^ mfcs42u.lib mfc42u.lib msvcrt.lib kernel32.lib user32.lib gdi32.lib comdlg32.lib comctl32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib version.lib hhctrl.lib > $@.log 2>&1 || { grep -aE "error|unresolved" $@.log | cut -c1-200 | head -40; exit 1; }
$(O)/windirstat.res: $(W)/windirstat.rc
	@cd $(W) && rc -nologo -dNDEBUG -d_AFXDLL -dUNICODE -d_UNICODE -i$(KIT)/inc/mfc42 -fo$@ windirstat.rc > $@.log 2>&1 || { echo "RC FAIL"; grep -a error $@.log | head; exit 1; }
# (the languages: libraries with resources only)
$(O)/wdsr%.dll:
	@cd $(S)/wdsr$* && rc -nologo -dNDEBUG -d_AFXDLL -dUNICODE -d_UNICODE -i$(KIT)/inc/mfc42 -fo$(O)/wdsr$*.res windirstat.rc > $@.log 2>&1 && link -nologo -dll -noentry -release -machine:$(M) -out:$@ $(O)/wdsr$*.res >> $@.log 2>&1 || { echo "RC FAIL wdsr$*"; grep -a error $@.log | head -4; exit 1; }
