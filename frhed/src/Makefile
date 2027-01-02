# frhed with Microsoft C (../../common/ms.sh), run by ../build.sh in /src/frhed
S := /src/frhed/out/src/FRHED
O := /src/frhed/out/$(PORT)
D := $(O)/frhed
F := -nologo -c -MT -O2 -Gy -GS- -GF -W1 -wd4996 -Zc:threadSafeInit- -Zc:strictStrings- -DNDEBUG -DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_DEPRECATE -D_CRT_NONSTDC_NO_WARNINGS -DUNICODE -D_UNICODE -DWINVER=0x0502 -I$(S) -I/src/frhed/src -EHsc -FI/src/frhed/src/fr.h
DLL := AboutDlg AddBmkDlg AnsiConvert AppendDlg BinaryModeDlg BinTrans BitManipDlg CharacterSetDlg ChooseDiffDlg clipboard CopyDlg CopyHexdumpDlg CutDlg DeleteDlg dllmain DllProxies DragDropDlg EncoderLib EnterDecimalValueDlg FastPasteDlg FillWithDlg FindCtxt FindDlg FindUtil gktools GoToDlg gtools HexDump hexwdlg hexwnd hgstream ido ids idt InvokeHtmlHelp LangArray LangTools LoadHexFile MAUtil/RefCounted MAUtil/String MoveCopyDlg offset OpenPartiallyDlg OSTools PasteDlg PDrive95 PDriveNT PhysicalDrive PMemoryBlock precomp Registry RemoveBmkDlg ReplaceDlg ReverseDlg SelectBlockDlg ShortcutsDlg shtools StringTable Template ViewSettingsDlg
EXE := main toolbar precomp
LIBS := version.lib comctl32.lib comdlg32.lib shlwapi.lib wininet.lib hhctrl.lib
all: $(D)/hekseditU.dll $(D)/frhed.exe
$(O)/obj/%.obj: $(S)/%.cpp /src/frhed/src/fr.h
	@mkdir -p $(dir $@); ccx $@ $< $(F)
# (the program itself is not a Unicode one; its window is the DLL's)
$(O)/obj/exe/%.obj: $(S)/%.cpp /src/frhed/src/fr.h
	@mkdir -p $(dir $@); ccx $@ $< $(filter-out -DUNICODE -D_UNICODE,$(F))
$(O)/obj/compat.obj: /src/frhed/src/compat.cpp
	@ccx $@ $< $(F)
$(O)/obj/%.res: $(S)/%.rc
	@cd $(S) && rc -nologo -DNDEBUG -DUNICODE -D_UNICODE -I$(S) -I$(S)/.. -fo$@ $*.rc > $@.log 2>&1 || { echo "RC FAIL $*"; tr -d '\r' < $@.log | head; exit 1; }
$(D)/hekseditU.dll: $(DLL:%=$(O)/obj/%.obj) $(O)/obj/compat.obj $(O)/obj/heksedit.res
	@mkdir -p $(D); xplink -dll -entry:_DllMainCRTStartup -def:$(S)/heksedit.def -implib:$(O)/obj/heksedit.lib -out:$@ $^ $(LIBS)
$(D)/frhed.exe: $(EXE:%=$(O)/obj/exe/%.obj) $(O)/obj/Frhed.res
	@mkdir -p $(D); xplink -subsystem:windows -entry:wWinMainCRTStartup -out:$@ $^ $(LIBS)
