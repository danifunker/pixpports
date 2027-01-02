# FileZilla and wxWidgets with Microsoft C (../../common/ms.sh), run by ../build.sh in /src/filezilla
S := /src/filezilla/out/src
O := /src/filezilla/out/$(PORT)
M := /src/filezilla/src
W := $(S)/wxWidgets-3.0.5
Z := $(S)/filezilla/src
D := $(O)/FileZilla
OPT := -nologo -c -MT -O2 -Gy -GS- -GF -W1 -wd4996 -wd5105 -wd4819 -Zc:threadSafeInit- -Zc:strictStrings- -DNDEBUG -DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_WARNINGS -D_WIN32_WINNT=0x0502 -DWINVER=0x0502 -D_WIN32_IE=0x0600
WX := -D__WXMSW__ -D_UNICODE -DUNICODE -DwxDEBUG_LEVEL=0 -D_CRT_NON_CONFORMING_SWPRINTFS=1 -D_SCL_SECURE_NO_WARNINGS=1 -I$(O)/wxinc -I$(W)/include -EHsc -std:c++14 -FI$(M)/fz.h -DIDNAPI= -I$(S)/libidn-1.42/lib -I$(M)/idn
list = $(shell cat /src/filezilla/out/$(1).txt)
obj = $(O)/obj/$(1)/$(subst /,_,$(basename $(2))).obj
all: $(D)/filezilla.exe $(D)/fzsftp.exe $(D)/fzputtygen.exe
define one
$(call obj,$(1),$(2)): $(S)/$(2) $(if $(filter wx%,$(1)),$(O)/wxinc/wx/setup.h,$(filter-out $(if $(filter putty fzsftp fzputtygen idn,$(1)),%/fz.h,%/fzputty.h) %/fzsqlite.h,$(wildcard $(M)/*.h)))
	@mkdir -p $$(dir $$@); ccx $$@ $$< $(3)
endef
# NAME FLAGS: a library of the sources in out/NAME.txt (120 at a time: with more, the librarian runs out of open files at times)
define lib
$(foreach s,$(call list,$(1)),$(eval $(call one,$(1),$(s),$(2))))
$(O)/lib/$(1).lib: $(foreach s,$(call list,$(1)),$(call obj,$(1),$(s)))
	@printf 'Z:%s\n' $$^ > $(O)/obj/$(1).rsp; d=$$$$(mktemp -d); split -l 120 -d -a 2 $(O)/obj/$(1).rsp $$$$d/part; \
	for i in $$$$d/part??; do lib -nologo -out:Z:$$$$i.lib @$$$$i || exit 1; done > $(O)/obj/$(1).log 2>&1 && lib -nologo -out:Z:$$@ $$$$(ls $$$$d/part??.lib | sed 's/^/Z:/') >> $(O)/obj/$(1).log 2>&1 && echo "OK   $(1).lib" || { echo "LIB FAIL $(1)"; head -5 $(O)/obj/$(1).log; exit 1; }
endef
TH := -I$(W)/src/zlib -I$(W)/src/png -I$(W)/src/expat/lib -I$(W)/src/regex
# (each source of wxWidgets begins with wx/wxprec.h: compiled once)
WXF := $(OPT) $(WX) -DWXBUILDING $(TH)
$(eval $(call lib,wx,$$(WXF) $$(if $$(filter %.c,$$<),,-Yuwx/wxprec.h -Fp$(O)/obj/wx/wx.pch)))
$(foreach s,$(call list,wx),$(eval $(call obj,wx,$(s)): $(O)/obj/wx/wx.pch))
$(O)/obj/wx/wx.pch: $(O)/wxinc/wx/setup.h $(M)/fz.h $(W)/src/common/dummy.cpp
	@mkdir -p $(O)/obj/wx; ccx $(O)/obj/wx/pch.obj $(W)/src/common/dummy.cpp $(WXF) -Ycwx/wxprec.h -Fp$@
$(eval $(call lib,wxpng,$$(OPT) $$(TH) -DPNG_ARM_NEON_OPT=0))
$(eval $(call lib,wxzlib,$$(OPT) $$(TH)))
$(eval $(call lib,wxexpat,$$(OPT) $$(TH) -DCOMPILED_FROM_DSP -DHAVE_EXPAT_CONFIG_H))
$(eval $(call lib,wxregex,$$(OPT) $$(WX) $$(TH)))
FZ := $(OPT) $(WX) -I$(M) -I$(Z)/include -I$(O)/pre/include -I/src/sqlite/out/src/sqlite-amalgamation-3550000
$(eval $(call lib,engine,$$(FZ) -I$(Z)/engine))
$(eval $(call lib,interface,$$(FZ) -I$(Z)/interface))
$(eval $(call lib,tinyxml,$$(FZ) -DTIXML_USE_STL))
PT := $(OPT) -DSECURITY_WIN32 -DNO_GSSAPI -I$(O)/pre/include -FI$(M)/fzputty.h -I$(Z)/putty -I$(Z)/putty/windows
$(eval $(call lib,putty,$$(PT)))
$(eval $(call lib,fzsftp,$$(PT)))
$(eval $(call lib,fzputtygen,$$(PT)))
$(eval $(call lib,idn,$$(OPT) -DIDNAPI= -FI$(M)/idn/config.h -I$(M)/idn -I$(S)/libidn-1.42/lib))
# the three programs
RCF := rc -nologo -DNDEBUG -DUNICODE -D_UNICODE -DHAS_VERSIONRC -DwxUSE_NO_MANIFEST=1
$(O)/obj/filezilla.res: $(M)/filezilla.rc $(M)/version.rc $(O)/wxinc/wx/setup.h
	@$(RCF) -I$(M) -I$(Z)/interface/resources -I$(O)/wxinc -I$(W)/include -fo$@ $< > $@.log 2>&1 || { echo "RC FAIL $<"; tr -d '\r' < $@.log | head; exit 1; }
$(O)/obj/psftp.res: $(Z)/putty/windows/psftp.rc
	@$(RCF) -I$(Z)/putty/windows -I$(Z)/putty -fo$@ $< > $@.log 2>&1 || { echo "RC FAIL $<"; tr -d '\r' < $@.log | head; exit 1; }
$(O)/obj/compat.obj: $(M)/compat.c
	@ccx $@ $< $(OPT)
$(O)/obj/sqlite3.obj: /src/sqlite/out/src/sqlite-amalgamation-3550000/sqlite3.c $(M)/fzsqlite.h
	@ccx $@ $< $(OPT) -FI$(M)/fzsqlite.h -DSQLITE_OS_WINRT=0 -DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION
L = $(foreach l,$(1),$(O)/lib/$(l).lib)
SYS := ws2_32.lib powrprof.lib comctl32.lib comdlg32.lib winspool.lib version.lib shlwapi.lib rpcrt4.lib crypt32.lib winmm.lib mpr.lib netapi32.lib
$(D)/filezilla.exe: $(call L,interface engine tinyxml wx wxpng wxzlib wxexpat wxregex idn gnutls hogweed nettle gmp) $(O)/obj/sqlite3.obj $(O)/obj/compat.obj $(O)/obj/filezilla.res
	@mkdir -p $(D); xplink -subsystem:windows -entry:WinMainCRTStartup -map:Z:$(O)/obj/$(notdir $@).map -out:$@ $(O)/obj/wx/pch.obj $^ $(SYS)
$(D)/fzsftp.exe: $(call L,fzsftp putty nettle) $(O)/obj/compat.obj $(O)/obj/psftp.res
	@mkdir -p $(D); xplink -subsystem:console -entry:mainCRTStartup -map:Z:$(O)/obj/$(notdir $@).map -out:$@ $^ $(SYS)
$(D)/fzputtygen.exe: $(call L,fzputtygen putty nettle) $(O)/obj/compat.obj
	@mkdir -p $(D); xplink -subsystem:console -entry:mainCRTStartup -map:Z:$(O)/obj/$(notdir $@).map -out:$@ $^ $(SYS)
