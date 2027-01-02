# WinMerge 2011 with Microsoft C (../../common/ms.sh), run by ../build.sh in /src/winmerge
S := /src/winmerge/out/src
O := /src/winmerge/out/$(PORT)
OPT := -nologo -c -MT -O2 -Gy -GS- -GF -GR- -W1 -wd4996 -Zc:threadSafeInit- -Zc:strictStrings- -DNDEBUG -DWIN32 -D_WINDOWS -D_WIN32_WINNT=0x0502
DEF := -D_CRT_SECURE_NO_WARNINGS=1 -D_CRT_SECURE_NO_DEPRECATE -D_CRT_NONSTDC_NO_WARNINGS -DHAVE_STDLIB_H -DSTDC_HEADERS -DHAVE_STRING_H=1 "-DPR_FILE_NAME=\"pr\"" "-DDIFF_PROGRAM=\"diff\"" -DREGEX_MALLOC -D__MSC__ -D__NT__ -DUSG=1 -DPCRE_STATIC -DUSE_EASTL -DUNICODE -D_UNICODE
I := $(foreach d,Src Src/CompareEngines Src/Common Src/EASTL/include Src/jsoncpp/include Src/editlib Src/diffutils Src/diffutils/lib Src/diffutils/src Externals/editorconfig-core-c/include Externals/pcre/Win32,-I$(S)/$(d))
# (the sources name the output of the interface compiler as ../BuildTmp/Merge/..., found from $(O)/gen/x)
TLB := $(if $(filter arm64,$(PORT)),x64,Win32)
GEN := $(O)/gen/BuildTmp/Merge
IDL := $(GEN)/midl/WinMerge_h.h
F := $(OPT) $(DEF) -I/src/winmerge/src -I$(O)/gen/x $(I) -EHsc -FI/src/winmerge/src/wm.h
NOPCH := convert_utf/% jsoncpp/% libxdiff/% StdAfx.cpp WildcardDropList.cpp editlib/wcwidth.c diffutils/% EASTL/% system32/%
PCH := $(O)/obj/wm.pch
SRC := $(filter-out system32/%,$(shell cat /src/winmerge/out/sources.txt))
PC := $(shell cat /src/winmerge/out/pcre.txt)
EC := $(shell cat /src/winmerge/out/ec.txt)
obj = $(O)/obj/$(subst /,_,$(basename $(1))).obj
OBJ := $(foreach s,$(SRC),$(call obj,Src/$(s))) $(foreach s,$(PC) $(EC),$(call obj,$(s))) $(O)/obj/compat.obj $(O)/obj/pch.obj
all: $(O)/WinMerge/WinMergeU.exe $(O)/WinMerge/MergeLang.dll
define rule
$(call obj,$(1)): $(S)/$(1) /src/winmerge/src/wm.h
	@ccx $$@ $$< $(2)
endef
$(foreach s,$(filter $(NOPCH),$(SRC)),$(eval $(call rule,Src/$(s),$$(F) $(if $(filter convert_utf/% editlib/wcwidth.c,$(s)),,-TP))))
$(foreach s,$(filter-out $(NOPCH),$(SRC)),$(eval $(call rule,Src/$(s),$$(F) -YuStdAfx.h -Fp$(PCH))))
$(foreach s,$(filter-out $(NOPCH),$(SRC)),$(eval $(call obj,Src/$(s)): $(PCH)))
$(PCH): $(IDL) /src/winmerge/src/pch.cpp /src/winmerge/src/wm.h /src/winmerge/src/MetaHost.h
	@ccx $(O)/obj/pch.obj /src/winmerge/src/pch.cpp $(F) -YcStdAfx.h -Fp$@
$(foreach s,$(PC),$(eval $(call rule,$(s),$$(OPT) -DHAVE_CONFIG_H -DPCRE_STATIC -I$$(S)/Externals/pcre/Win32 -I$$(S)/Externals/pcre)))
$(foreach s,$(EC),$(eval $(call rule,$(s),$$(OPT) $$(DEF) -TP -I$$(S)/Externals/editorconfig-core-c/include -I$$(S)/Externals/pcre/Win32)))
$(O)/obj/compat.obj: /src/winmerge/src/compat.cpp
	@ccx $@ $< $(OPT) -EHsc
$(IDL): $(S)/Src/WinMerge.idl
	@mkdir -p $(GEN)/midl $(GEN)/$(TLB)/midl $(O)/gen/x; cd $(GEN)/midl && midl -nologo -env $(if $(filter arm64,$(PORT)),arm64,arm32) -char signed -h WinMerge_h.h -iid WinMerge_i.c -tlb ../$(TLB)/midl/WinMerge.tlb -out $(GEN)/midl $< > $(O)/obj/midl.log 2>&1 || { echo "MIDL FAIL"; tr -d '\r' < $(O)/obj/midl.log | tail -8; exit 1; }
# (this one includes the others, and the manifest)
$(O)/obj/Merge.res: $(S)/Src/res/Merge.rc $(S)/Src/Merge.rc $(IDL)
	@cd $(S)/Src/res && rc -nologo $(if $(filter arm64,$(PORT)),-D_WIN64 -D_AMD64_) -DNDEBUG -DUNICODE -D_UNICODE -I$(S)/Src -I$(S)/Src/res -I$(O)/gen/x -fo$@ Merge.rc > $@.log 2>&1 || { echo "RC FAIL"; tr -d '\r' < $@.log | head; exit 1; }
$(O)/WinMerge/WinMergeU.exe: $(OBJ) $(O)/obj/Merge.res
	@mkdir -p $(O)/WinMerge; printf 'Z:%s\n' $(OBJ) > $(O)/obj/wm.rsp; xplink -subsystem:windows -entry:wWinMainCRTStartup -out:$@ @$(O)/obj/wm.rsp $(O)/obj/Merge.res version.lib shlwapi.lib urlmon.lib imm32.lib hhctrl.lib comctl32.lib comdlg32.lib oleacc.lib winspool.lib $(XL)
# (the texts the .po files translate: resources alone)
$(O)/obj/MergeLang.res: $(S)/Translations/WinMerge/MergeLang.rc
	@cd $(S)/Translations/WinMerge && rc -nologo -I$(S)/Src -fo$@ MergeLang.rc > $@.log 2>&1 || { echo "RC FAIL MergeLang"; tr -d '\r' < $@.log | head; exit 1; }
$(O)/WinMerge/MergeLang.dll: $(O)/obj/MergeLang.res
	@mkdir -p $(O)/WinMerge; xplink -dll -noentry -out:$@ $<
