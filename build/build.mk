# build/build.mk -- every compile and link of the game, as one Makefile.
#
# Each binary is a Visual C++ 6 project (.dsp) in a workspace (.dsw) of its
# own, written for this project, with the "Release" configuration that the
# retail binary shows. ext/tools/dsp2mk.py reads them and writes the rules
# (.build/<workspace>.mk): each compile with the flags of its project, one
# source per compile, each library and link. `make -j` then runs the
# compiles of every binary at once, and a rebuild does again only what
# changed: an object is built again when its source, a header it includes
# (ext/tools/mkdeps.py finds them) or its command line changes (the line is
# kept in <object>.cmd), a binary when one of its inputs changes.
#
# It is run from the root of the checkout, as build/compile.sh does:
#
#   make -f build/build.mk -j<N> [target...]
#
# Targets: all (the default: each project of WORKSPACES that is in the
# tree); a project by its name (CMPRSSH1, REVUPDAT, ...); any
# single output.
#
# The compilers see src/ as drive S: and ext/toolchains/ as T:, so they see
# the same paths wherever the checkout is.
#
# From the environment (empty for the release build, whose command lines
# are then exactly the project files' ones):
#   DFSRC_CFLAGS   appended to every compile
#   DFSRC_LDFLAGS  put first on every link
#   DFSRC_RCFLAGS  put first on every resource compile

ROOT := $(CURDIR)
SHELL := /bin/bash
.SUFFIXES:
.DELETE_ON_ERROR:
MAKEFLAGS += --no-builtin-rules --no-builtin-variables
.DEFAULT_GOAL := all

ifeq ($(wildcard $(ROOT)/build/build.mk),)
$(error run build/build.mk from the root of the checkout, as build/compile.sh does)
endif

empty :=
space := $(empty) $(empty)
comma := ,
tab := $(empty)	$(empty)
define nl


endef
# one shell word per make word, quoted: Windows paths keep their backslashes
q = $(foreach w,$(1),'$(subst ','\'',$(w))')

DFSRC_CFLAGS  ?=
DFSRC_LDFLAGS ?=
DFSRC_RCFLAGS ?=

# The workspaces, each with its projects. A workspace that is not in the
# tree yet is skipped: the game is built one binary at a time
# (docs/PLAN.md), and each binary's target in progress/targets.py is
# optional until its workspace is here.
WORKSPACES := \
    src/IBrowse/IBrowse.dsw:IBrowse \
    src/CMPRSSH1/CMPRSSH1.dsw:CMPRSSH1 \
    src/REVUPDAT/REVUPDAT.dsw:REVUPDAT \
    src/TextTool/TextTool.dsw:TextTool \
    src/pack/pack.dsw:pack \
    src/UPDATE/UPDATE.dsw:UPDATE \
    src/nlascexp/nlascexp.dsw:nlascexp \
    src/TrnGen/TrnGen.dsw:TrnGen \
    src/IBGL/IBGL.dsw:IBGL \
    src/dfbhd/dfbhd.dsw:dfbhd \
    src/dfbhdlc/dfbhdlc.dsw:dfbhdlc \
    src/dfbhdmed/dfbhdmed.dsw:dfbhdmed \
    src/df4oed/df4oed.dsw:df4oed

# ---------------------------------------------------------------------------
# Wine and the toolchains
export WINEDEBUG := -all
export WINEDLLOVERRIDES := mscoree,mshtml=
WINE := wine
PFX := $(ROOT)/.wine/drives

# Each binary's Rich header names its toolchain (progress/COMPILERS.md).
# The default is Visual C++ 6.0 SP5 (msvc-6.00-8966: cl 12.00.8966, link
# 6.00.8447, its CRT and headers), which built the game. A project of
# another toolchain sets its own compiler, linker, librarian and
# environment ($(call toolchain,<project>,<toolchain>) below). The SP5 tree
# has no resource compiler; RC.EXE is SP6's. The DirectX 8.1 SDK comes
# before VC's own directories, where its setup puts it.
TC      := $(ROOT)/ext/toolchains
VC8966  := $(TC)/msvc-6.00-8966
VC8168  := $(TC)/msvc-6.00-8168
VC9782  := $(TC)/msvc-6.00-9782
VC70    := $(TC)/msvc-7.00-9466
VC71    := $(TC)/msvc-7.10-3077
DXSDK   := $(TC)/dxsdk-8.1
CL      := $(VC8966)/BIN/cl.exe
LINK    := $(VC8966)/BIN/link.exe
LIBEXE  := $(VC8966)/BIN/lib.exe
RC      := $(VC9782)/Common/MSDev98/Bin/RC.EXE

# Windows paths: src/ is S:, ext/toolchains/ T:, the rest Z:
wz = z:$(subst /,\,$(1))
ws = $(if $(filter $(ROOT)/src $(ROOT)/src/%,$(1)),s:$(subst /,\,$(patsubst $(ROOT)/src%,%,$(1))),$(if $(filter $(TC) $(TC)/%,$(1)),t:$(subst /,\,$(patsubst $(TC)%,%,$(1))),$(call wz,$(1))))

# The environment of a tool run, per toolchain. src/dfsrc/ (the project's
# own headers) is on every compiler's include path, last.
ENV_VC6 = WINEPREFIX=$(PFX) WINEPATH='$(call ws,$(1))\BIN;$(call ws,$(VC9782))\Common\MSDev98\Bin' \
    INCLUDE='$(call ws,$(DXSDK))\include;$(call ws,$(1))\INCLUDE;$(call ws,$(1))\MFC\INCLUDE;$(call ws,$(ROOT)/src/dfsrc)' \
    LIB='$(call ws,$(DXSDK))\lib;$(call ws,$(1))\LIB;$(call ws,$(1))\MFC\LIB'
ENV_VC7 = WINEPREFIX=$(PFX) WINEPATH='$(call ws,$(1))\bin' \
    INCLUDE='$(call ws,$(DXSDK))\include;$(call ws,$(1))\include;$(call ws,$(1))\atlmfc\include;$(call ws,$(1))\PlatformSDK\include;$(call ws,$(ROOT)/src/dfsrc)' \
    LIB='$(call ws,$(DXSDK))\lib;$(call ws,$(1))\lib;$(call ws,$(1))\atlmfc\lib;$(call ws,$(1))\PlatformSDK\lib'
ENV_VC70 := $(call ENV_VC7,$(VC70))
ENV_VC71 := $(call ENV_VC7,$(VC71))
ENV_GAME := $(call ENV_VC6,$(VC8966))

# $(call toolchain,<project>,8168|8966|7.00|7.10): the project's compiler,
# linker, librarian and environment (ext/tools/dsp2mk.py's CL_<project>,
# LINK_<project>, LIBEXE_<project>, ENV_<project>)
define toolchain
ifeq ($(2),7.10)
CL_$(1)     := $(VC71)/bin/cl.exe
LINK_$(1)   := $(VC71)/bin/link.exe
LIBEXE_$(1) := $(VC71)/bin/lib.exe
ENV_$(1)    := $(ENV_VC71)
else ifeq ($(2),7.00)
CL_$(1)     := $(VC70)/bin/cl.exe
LINK_$(1)   := $(VC70)/bin/link.exe
LIBEXE_$(1) := $(VC70)/bin/lib.exe
ENV_$(1)    := $(ENV_VC70)
else
CL_$(1)     := $(TC)/msvc-6.00-$(2)/BIN/cl.exe
LINK_$(1)   := $(TC)/msvc-6.00-$(2)/BIN/link.exe
LIBEXE_$(1) := $(TC)/msvc-6.00-$(2)/BIN/lib.exe
ENV_$(1)    := $(call ENV_VC6,$(TC)/msvc-6.00-$(2))
endif
endef

# The toolchain of each project that is not the default (progress/COMPILERS.md)
$(eval $(call toolchain,CMPRSSH1,8168))
$(eval $(call toolchain,REVUPDAT,8168))
# ... and RunProcess (process.c), the Rich header's object without a
# @comp.id: Visual C++ 5.0, as UPDATE.EXE's novaftp.c (below)
CL_REVUPDAT__process  = $(VC50)/BIN/cl.exe
ENV_REVUPDAT__process = $(call ENV_VC6,$(VC50))
# pack.exe: Visual C++ .NET 2002 (cl 13.00.9466, link 7.00.9466)
$(eval $(call toolchain,pack,7.00))
# UPDATE.EXE: Visual C++ .NET 2002, and its three C files of the Rich
# header's cl 12.00.8168 (VC6 RTM): their string literals are in .data
$(eval $(call toolchain,UPDATE,7.00))
UPDATE_VC6 := ini wizard xfer
$(foreach f,$(UPDATE_VC6),$(eval CL_UPDATE__$(f) := $(VC8168)/BIN/cl.exe)$(eval ENV_UPDATE__$(f) := $(call ENV_VC6,$(VC8168))))
# ... and its FTP client, the Rich header's object without a @comp.id:
# Visual C++ 5.0 (cl 11.00.7303)
VC50    := $(TC)/msvc-5.00-7303
CL_UPDATE__novaftp  := $(VC50)/BIN/cl.exe
ENV_UPDATE__novaftp := $(call ENV_VC6,$(VC50))
# nlascexp.dle (the 3ds Max 5.1 exporter): cl 12.00.8168 (VC6 RTM), link
# 6.00.8447 (VC6 SP3)
$(eval $(call toolchain,nlascexp,8168))
LINK_nlascexp := $(TC)/msvc-6.00-8447/BIN/link.exe
# df4oed.exe, the object editor: Visual C++ .NET 2002 too
$(eval $(call toolchain,df4oed,7.00))
# IBGL.dll: Visual C++ .NET 2003; its xn library (src/IBGL/xn/xn.dsp) is
# the Rich header's 13 C objects of cl 12.00.8799 (VC6 SP4)
$(eval $(call toolchain,IBGL,7.10))
$(eval $(call toolchain,xn,8799))
# TrnGen.exe's GLib.cpp (NovaLogic's graphics library), Mesh.cpp (its mesh
# class) and PMTri.cpp, PMCost.cpp (the progressive mesh): of the Rich header's seven C++ objects of cl 12.00.8168
# (VC6 RTM), compiled /G6 (the .dsp); the rest of TrnGen.exe is VC6 SP5's.
# (Mesh.cpp's code is the same with 8966 /G6; GLib's needs 8168.)
CL_TrnGen__GLib  := $(VC8168)/BIN/cl.exe
ENV_TrnGen__GLib := $(call ENV_VC6,$(VC8168))
CL_TrnGen__Mesh  := $(VC8168)/BIN/cl.exe
ENV_TrnGen__Mesh := $(call ENV_VC6,$(VC8168))
CL_TrnGen__PMTri  := $(VC8168)/BIN/cl.exe
ENV_TrnGen__PMTri := $(call ENV_VC6,$(VC8168))
CL_TrnGen__PMCost  := $(VC8168)/BIN/cl.exe
ENV_TrnGen__PMCost := $(call ENV_VC6,$(VC8168))

# IBrowse.dll: Visual C++ .NET 2003; its libpng and zlib (src/IBrowse/libpng,
# src/IBrowse/zlib) are the default, VC6 SP5's (the Rich header's 19 C
# objects of cl 12.00.8966)
$(eval $(call toolchain,IBrowse,7.10))

# dfbhd.exe's objects of cl 12.00.8799 (VC6 SP4, msvc-6.00-8799; the Rich
# header's 21 objects of that build): name each one's base name in
# SP4_FILES when it is found (docs/DFBHD.md). None is yet. With every source
# file of dfbhd compiled with SP4 (the near round), no function that is near
# with SP5 becomes identical, and 5 identical functions change: the 21
# objects are not among our sources.
VC8799  := $(TC)/msvc-6.00-8799
SP4_FILES :=
define sp4file
CL_dfbhd__$(1)  := $(VC8799)/BIN/cl.exe
ENV_dfbhd__$(1) := $(call ENV_VC6,$(VC8799))
endef
$(foreach f,$(SP4_FILES),$(eval $(call sp4file,$(f))))

# The prefix: made the first time, then only checked; every tool run waits
# for it (an order-only prerequisite, so it causes no rebuild).
$(PFX)/.ready:
	@echo "   WINE prefix $(@D)"
	@mkdir -p $(@D) && export WINEPREFIX=$(@D) && { $(WINE) wineboot -i >/dev/null 2>&1; \
	  for v in TEMP TMP; do $(WINE) reg add 'HKCU\Environment' /v $$v /t REG_SZ /d 'C:\windows\temp' /f >/dev/null 2>&1; done; \
	  wineserver -w; } && test -f $(@D)/system.reg && touch $@
.PHONY: wine-drives FORCE
wine-drives: $(PFX)/.ready
	@ln -sfn $(ROOT)/src $(PFX)/dosdevices/s:
	@ln -sfn $(TC) $(PFX)/dosdevices/t:

# ---------------------------------------------------------------------------
# The machinery
#
# Every output's command is a variable, cmd_<output>, that the rule runs and
# keeps in <output>.cmd. An output whose command differs from the kept one
# is built again (FORCE): a changed flag, a file added to a link.
cmd_changed = $(call str_ne,$(strip $(cmd_$(1))),$(strip $(file <$(1).cmd)),FORCE)
str_ne = $(if $(subst x$(1),,x$(2))$(subst x$(2),,x$(1)),$(3))

OBJECTS :=
DEPSPEC :=
TOOLS :=

# $(call compile,<object>,<working dir>,<source as spelled>,<env>,<exe>,<flags>,<prefix>)
# One compile: `<exe> <flags> <source> $(DFSRC_CFLAGS)` in <working dir>
# (the variant flags last: /Oy- must follow the /O2 that implies /Oy).
define compile
OBJECTS += $(1)
cmd_$(1) := cd $(2) && $(4) $(WINE) $(5) $(call q,$(6) $(3) $(DFSRC_CFLAGS))
DEPSPEC += $(subst $(space),|,$(1)$(tab)$(2)$(tab)$(3)$(tab)$(strip $(6)))
$(1): $$(call cmd_changed,$(1)) | $(7)
endef

# $(call tool,<output>,<prerequisites>,<command>): any other build step
define tool
cmd_$(1) := $(3)
$(1): $$(call cmd_changed,$(1)) $(2)
TOOLS += $(1)
endef

# $(call rcfile,<res>,<project dir>,<rc as spelled>,<rc in the tree>,<flags>)
# What the script can include ext/tools/mkdeps.py finds, as it finds a
# compile's headers.
define rcfile
DEPSPEC += $(subst $(space),|,$(1)$(tab)$(2)$(tab)$(3)$(tab)$(strip $(DFSRC_RCFLAGS) $(5)))
$(call tool,$(1),$(4) | wine-drives,\
    cd $(2) && $(ENV_GAME) $(WINE) $(RC) $(DFSRC_RCFLAGS) $(call q,$(5) $(3)))
endef

# $(call library,<lib>,<project dir>,<flags>,<objects>,<objects as the project dir sees them>,<env>,<lib.exe>)
define library
$(call tool,$(1),$(4) | wine-drives,\
    cd $(2) && { printf '%s\n' $(call q,$(3) $(subst /,\,$(5))) > $(1:%=$(ROOT)/%).rsp; } && \
    $(6) $(WINE) $(7) '@$(call ws,$(ROOT)/$(1)).rsp')
endef

# $(call binary,<dll or exe>,<project dir>,<flags>,<prerequisites>,<inputs as the project dir sees them>,
#   <the libraries' precompiled-header objects, as the project dir sees them>,<env>,<link.exe>)
# Through a response file, as Developer Studio links; with a map beside it
# (ext/tools/progress.py reads both).
Z7 := $(findstring /Z7,$(DFSRC_CFLAGS))
define binary
$(call tool,$(1),$(4) | wine-drives,\
    cd $(2) && { printf '%s\n' $(call q,$(DFSRC_LDFLAGS) $(3) /map:$(call ws,$(ROOT)/$(basename $(1))).map $(subst /,\,$(5) $(if $(Z7),$(6)))) > $(1:%=$(ROOT)/%).rsp; } && \
    $(7) $(WINE) $(8) '@$(call ws,$(ROOT)/$(1)).rsp')
endef

# $(call custom,<outputs>,<input>,<project dir>,<commands>): a source's
# custom build step, its commands run by cmd.exe
define custom
$(1) &: $(2) | wine-drives
	@echo "   GEN  $(1)"
	@cd $(3) && $(ENV_GAME) $(WINE) cmd /c $(call q,$(4)) >/dev/null
endef

# ---------------------------------------------------------------------------
# The projects (ext/tools/dsp2mk.py)

DEPDIR := $(ROOT)/.build
$(shell mkdir -p $(DEPDIR))
PROJECTS :=
WANTED :=
# $(call workspace,<dsw>,<projects, comma-separated>): its rules, from
# ext/tools/dsp2mk.py, which gets the projects earlier workspaces already
# build (--have), so that a library two workspaces share is built once.
define workspace
ifneq ($(wildcard $(ROOT)/$(1)),)
DSP_OK := $$(shell python3 ext/tools/dsp2mk.py --have "$$(PROJECTS)" $(1) Release $(DEPDIR)/$(basename $(notdir $(1))).mk $(subst $(comma), ,$(2)) 2>$(DEPDIR)/dsp2mk-$(basename $(notdir $(1))).log && echo ok)
ifneq ($$(DSP_OK),ok)
$$(error ext/tools/dsp2mk.py failed on $(1): $$(file <$(DEPDIR)/dsp2mk-$(basename $(notdir $(1))).log))
endif
include $(DEPDIR)/$(basename $(notdir $(1))).mk
WANTED += $$(filter $$(PROJECTS),$(subst $(comma), ,$(2)))
endif
endef
$(foreach w,$(WORKSPACES),$(eval $(call workspace,$(firstword $(subst :, ,$(w))),$(lastword $(subst :, ,$(w))))))

.PHONY: all game
all game: $(WANTED)

# ---------------------------------------------------------------------------
# The rules all compiles and tools share

dups := $(strip $(foreach o,$(sort $(OBJECTS)),$(if $(word 2,$(filter $(o),$(OBJECTS))),$(o))))
ifneq ($(dups),)
$(error two sources compile to one object: $(dups))
endif

# Under Wine, a compile now and then dies with C1001 (an internal compiler
# error) or C1060 ("out of heap space") while other compiles run; the same
# compile run again succeeds, and gives the same object. Those two are
# tried again, up to three tries in all (said so in the log); any other
# error stops the build at once.
$(OBJECTS):
	@echo "   CC   $@"
	@mkdir -p $(@D) && rm -f $@
	@for try in 1 2 3; do \
	  out=$$( { $(cmd_$@); } 2>&1 ); rc=$$?; \
	  if [ $$rc = 0 ] || [ $$try = 3 ] || ! grep -qE 'error C10(01|60)' <<< "$$out"; then printf '%s\n' "$$out"; break; fi; \
	  echo "   CC   $@: $$(grep -oE 'error C10(01|60)' <<< "$$out" | head -1), compiling it again"; rm -f $@; \
	done; exit $$rc
	@test -f $@ || { echo "error: $@ was not built" >&2; exit 1; }
	@printf '%s\n' '$(subst ','\'',$(cmd_$@))' > $@.cmd

$(TOOLS):
	@echo "   GEN  $@"
	@mkdir -p $(@D) && rm -f $@
	@$(cmd_$@)
	@test -f $@ || { echo "error: $@ was not built" >&2; exit 1; }
	@printf '%s\n' '$(subst ','\'',$(cmd_$@))' > $@.cmd

FORCE:

# Header dependencies (ext/tools/mkdeps.py), brought up to date on every run
$(file >$(DEPDIR)/deps.spec,$(subst |, ,$(subst $(space),$(nl),$(DEPSPEC))))
DEPS_OK := $(shell python3 ext/tools/mkdeps.py $(DEPDIR)/deps.spec $(DEPDIR)/deps.mk && echo ok)
ifneq ($(DEPS_OK),ok)
$(error ext/tools/mkdeps.py failed)
endif
include $(DEPDIR)/deps.mk
