#### Tools ####

ifeq ($(OS),Windows_NT)
  EXE := .exe
else
  EXE :=
endif

UNAME := $(shell uname)

TOOLCHAIN ?= $(DEVKITARM)
PREFIX ?= arm-none-eabi-

export PATH := $(TOOLCHAIN)/bin:$(PATH)

ifeq ($(UNAME),Darwin)
	SHELL := env PATH=$(PATH) /bin/bash
endif

CPP ?= $(PREFIX)cpp$(EXE)
AS := $(PREFIX)as$(EXE)
LD := $(PREFIX)ld$(EXE)
OBJCOPY := $(PREFIX)objcopy$(EXE)
STRIP := $(PREFIX)strip$(EXE)

CC1     := tools/agbcc/bin/agbcc$(EXE)
CC1_OLD := tools/agbcc/bin/old_agbcc$(EXE)

BIN2C      := tools/bin2c/bin2c$(EXE)
GBAGFX     := tools/gbagfx/gbagfx$(EXE)
SCANINC    := tools/scaninc/scaninc$(EXE)
AIF2PCM    := tools/aif2pcm/aif2pcm$(EXE)
MID2AGB    := tools/mid2agb/mid2agb$(EXE)
TEXTENCODE := tools/textencode/textencode$(EXE)
JSONPROC   := tools/jsonproc/jsonproc$(EXE)
FETSATOOL  := scripts/gfxtools/tsa_generator.py
TMAP2TSA   := scripts/tmap2tsa.py
PNG2TSA    := scripts/tsa_png.py
MARTOMAP   := scripts/mar_to_map.py
PYTHON    ?= python3
PAL2GBAPAL := $(GBAGFX)

ifeq ($(UNAME),Darwin)
	SED := sed -i ''
else
	SED := sed -i
endif

ifeq ($(UNAME),Darwin)
	SHASUM := shasum
else
	SHASUM := sha1sum
endif

CC1FLAGS := -mthumb-interwork -Wimplicit -Wparentheses -Werror -O2 -fhex-asm -ffix-debug-line -g
CPPFLAGS := -I tools/agbcc/include -iquote include -iquote . -nostdinc -undef
ifeq ($(SKILL_TEST_HACK),1)
CPPFLAGS += -DBLOOD_FURY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),curious-dance)
CPPFLAGS += -DCURIOUS_DANCE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),admiration)
CPPFLAGS += -DADMIRATION_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),alabaster-duty)
CPPFLAGS += -DALABASTER_DUTY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),aspiring-hero)
CPPFLAGS += -DASPIRING_HERO_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),big-personality)
CPPFLAGS += -DBIG_PERSONALITY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),blinding-flash)
CPPFLAGS += -DBLINDING_FLASH_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),charmer)
CPPFLAGS += -DCHARMER_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),contemplative)
CPPFLAGS += -DCONTEMPLATIVE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),crimson-cheer)
CPPFLAGS += -DCRIMSON_CHEER_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),divinely-inspiring)
CPPFLAGS += -DDIVINELY_INSPIRING_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),energized)
CPPFLAGS += -DENERGIZED_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),get-behind-me)
CPPFLAGS += -DGET_BEHIND_ME_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),expertise)
CPPFLAGS += -DEXPERTISE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),fair-fight)
CPPFLAGS += -DFAIR_FIGHT_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),fairy-tale-folk)
CPPFLAGS += -DFAIRY_TALE_FOLK_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),fell-protection)
CPPFLAGS += -DFELL_PROTECTION_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),generosity)
CPPFLAGS += -DGENEROSITY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),gentle-flower)
CPPFLAGS += -DGENTLE_FLOWER_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),disarming-sigh)
CPPFLAGS += -DDISARMING_SIGH_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),knightly-escort)
CPPFLAGS += -DKNIGHTLY_ESCORT_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),make-a-killing)
CPPFLAGS += -DMAKE_A_KILLING_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),meditation)
CPPFLAGS += -DMEDITATION_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),chain-attack)
CPPFLAGS += -DCHAIN_ATTACK_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),moved-to-tears)
CPPFLAGS += -DMOVED_TO_TEARS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),not-quite)
CPPFLAGS += -DNOT_QUITE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),party-animal)
CPPFLAGS += -DPARTY_ANIMAL_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),racket-of-solm)
CPPFLAGS += -DRACKET_OF_SOLM_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),packed-meal)
CPPFLAGS += -DPACKED_MEAL_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),seconds)
CPPFLAGS += -DSECONDS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),self-improver)
CPPFLAGS += -DSELF_IMPROVER_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),share-spoils)
CPPFLAGS += -DSHARE_SPOILS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),single-minded)
CPPFLAGS += -DSINGLE_MINDED_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),stunning-smile)
CPPFLAGS += -DSTUNNING_SMILE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),trained-to-kill)
CPPFLAGS += -DTRAINED_TO_KILL_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),verdant-faith)
CPPFLAGS += -DVERDANT_FAITH_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),weapon-insight)
CPPFLAGS += -DWEAPON_INSIGHT_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),will-to-win)
CPPFLAGS += -DWILL_TO_WIN_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),air-raid)
CPPFLAGS += -DAIR_RAID_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),allied-defense)
CPPFLAGS += -DALLIED_DEFENSE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),back-at-you)
CPPFLAGS += -DBACK_AT_YOU_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),brave-assist)
CPPFLAGS += -DBRAVE_ASSIST_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),careful-aim)
CPPFLAGS += -DCAREFUL_AIM_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),chaos-style)
CPPFLAGS += -DCHAOS_STYLE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),clear-the-way)
CPPFLAGS += -DCLEAR_THE_WAY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),convoy)
CPPFLAGS += -DCONVOY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),diffuse-healer)
CPPFLAGS += -DDIFFUSE_HEALER_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),divine-spirit)
CPPFLAGS += -DDIVINE_SPIRIT_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),golden-lotus)
CPPFLAGS += -DGOLDEN_LOTUS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),grasping-void)
CPPFLAGS += -DGRASPING_VOID_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),hobble)
CPPFLAGS += -DHOBBLE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),ignis)
CPPFLAGS += -DIGNIS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),luna)
CPPFLAGS += -DLUNA_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),merciless)
CPPFLAGS += -DMERCILESS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),no-distractions)
CPPFLAGS += -DNO_DISTRACTIONS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),pass)
CPPFLAGS += -DPASS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),pincer-attack)
CPPFLAGS += -DPINCER_ATTACK_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),pivot)
CPPFLAGS += -DPIVOT_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),reforge)
CPPFLAGS += -DREFORGE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),run-through)
CPPFLAGS += -DRUN_THROUGH_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),sandstorm)
CPPFLAGS += -DSANDSTORM_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),self-healing)
CPPFLAGS += -DSELF_HEALING_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),smash-plus)
CPPFLAGS += -DSMASH_PLUS_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),sol)
CPPFLAGS += -DSOL_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),soulblade)
CPPFLAGS += -DSOULBLADE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),special-dance)
CPPFLAGS += -DSPECIAL_DANCE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),spell-harmony)
CPPFLAGS += -DSPELL_HARMONY_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),swap)
CPPFLAGS += -DSWAP_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),world-tree)
CPPFLAGS += -DWORLD_TREE_TEST_HACK
else ifeq ($(SKILL_TEST_HACK),)
else ifeq ($(SKILL_TEST_HACK),0)
else
$(error Unsupported SKILL_TEST_HACK value '$(SKILL_TEST_HACK)': expected unset, 0, 1, curious-dance, admiration, alabaster-duty, aspiring-hero, big-personality, blinding-flash, charmer, contemplative, crimson-cheer, disarming-sigh, divinely-inspiring, energized, expertise, fair-fight, fairy-tale-folk, fell-protection, generosity, get-behind-me, gentle-flower, knightly-escort, make-a-killing, meditation, chain-attack, moved-to-tears, not-quite, party-animal, racket-of-solm, packed-meal, seconds, self-improver, share-spoils, single-minded, stunning-smile, trained-to-kill, verdant-faith, weapon-insight, will-to-win, air-raid, allied-defense, back-at-you, brave-assist, careful-aim, chaos-style, clear-the-way, convoy, diffuse-healer, divine-spirit, golden-lotus, grasping-void, hobble, ignis, luna, merciless, no-distractions, pass, pincer-attack, pivot, reforge, run-through, sandstorm, self-healing, smash-plus, sol, soulblade, special-dance, spell-harmony, swap, or world-tree)
endif
ASFLAGS  := -mcpu=arm7tdmi -mthumb-interwork -I include

#### Files ####

C_SUBDIR = src
ASM_SUBDIR = asm
DATA_SUBDIR = data
DATA_SRC_SUBDIR = src/data
SAMPLE_SUBDIR = sound/direct_sound_samples
MID_SUBDIR = sound/songs/midi
MAP_LAYOUT_SUBDIR = graphics/map/layout

ROM          := fireemblem8.gba
ELF          := $(ROM:.gba=.elf)
MAP          := $(ROM:.gba=.map)
LDSCRIPT     := ldscript.txt
SYM_FILES    := sym_iwram.txt
CFILES_GENERATED := $(C_SUBDIR)/msg_data.c
CFILES       := $(wildcard $(C_SUBDIR)/*.c)
ifeq (,$(findstring $(CFILES_GENERATED),$(CFILES)))
CFILES       += $(CFILES_GENERATED)
endif
# Reusable engine extensions (pure logic + their FE8 adapters).
CFILES       += $(wildcard src/engine_mechanics/*.c)
ASM_S_FILES  := $(wildcard $(ASM_SUBDIR)/*.s)
SRC_S_FILES  := src/rom_header.s src/crt0.s src/m4a_1.s src/libagbsyscall.s
DATA_S_FILES := $(wildcard $(DATA_SUBDIR)/*.s)
SOUND_S_FILES := $(wildcard sound/*.s sound/songs/*.s sound/songs/mml/*.s sound/voicegroups/*.s)
SFILES       := $(ASM_S_FILES) $(SRC_S_FILES) $(DATA_S_FILES) $(SOUND_S_FILES)
SFILES_COMPILED := $(CFILES:.c=.s)
C_OBJECTS    := $(CFILES:.c=.o)
ASM_OBJECTS  := $(SFILES:.s=.o)
BANIM_OBJECT := data/banim/data_banim.o
MID_FILES    := $(wildcard $(MID_SUBDIR)/*.mid)
MID_OBJECTS  := $(MID_FILES:.mid=.o)
ALL_OBJECTS  := $(C_OBJECTS) $(ASM_OBJECTS) $(BANIM_OBJECT) $(MID_OBJECTS)
OBJECTS_LST  := objects.lst
DEPS_DIR     := .dep

AUTO_GEN_TARGETS :=

# Use the older compiler to build library code
src/agb_sram.o: CC1FLAGS := -mthumb-interwork -Wimplicit -Wparentheses -Werror -O1 -ffix-debug-line -g
src/m4a.o: CC1 := $(CC1_OLD)

# TODO: find a more elegant solution to the inlining issue
src/bmitem.o: CC1FLAGS += -Wno-error
src/menu_def.o: CC1FLAGS += -Wno-error

#### Main Targets ####

compare: $(ROM)
	$(SHASUM) -c checksum.sha1

.PHONY: compare

CLEAN_FILES := $(ROM) $(ELF) $(MAP) $(OBJECTS_LST) $(SFILES_COMPILED) graphics/*.h $(CFILES_GENERATED)
# Recursive assignment: TEST_BUILD is defined later in the host-side tests block.
CLEAN_DIRS = $(DEPS_DIR) $(TEST_BUILD)
CLEAN_BINS := graphics/statscreen/*.bin $(SAMPLE_SUBDIR)/*.bin $(MAP_LAYOUT_SUBDIR)/*.bin $(AUTO_GEN_TARGETS)
CLEAN_SONGS := $(MID_SUBDIR)/*.s

# Shared clean routine
clean_common:
	$(RM) $(CLEAN_FILES) $(CLEAN_BINS) $(CLEAN_SONGS)
	$(RM) -rf $(CLEAN_DIRS)

clean_fast: clean_common
	$(RM) $(C_OBJECTS) $(ASM_OBJECTS) $(MID_OBJECTS)
	@find . \( -iname '*.o' -o -iname '*.obj' -o -iname '*.feimg*.bin'  -o -iname '*.fetsa*.bin' -o -iname '*.1bpp' -o -iname '*.4bpp' -o -iname '*.8bpp' -o -iname '*.gbapal' -o -iname '*.lz' -o -iname '*.fk' -o -iname '*.latfont' -o -iname '*.hwjpnfont' -o -iname '*.fwjpnfont' \) -not -path './data/banim/*' -exec rm {} +

.PHONY: clean_fast clean_common

clean: clean_common
	$(RM) $(ALL_OBJECTS)
	# Remove battle animation binaries
	$(RM) -f data/banim/*.bin data/banim/*.o data/banim/*.lz data/banim/*.bak
	@find . \( -iname '*.o' -o -iname '*.obj' -o -iname '*.feimg*.bin'  -o -iname '*.fetsa*.bin' -o -iname '*.1bpp' -o -iname '*.4bpp' -o -iname '*.8bpp' -o -iname '*.gbapal' -o -iname '*.lz' -o -iname '*.fk' -o -iname '*.latfont' -o -iname '*.hwjpnfont' -o -iname '*.fwjpnfont' \) -exec rm {} +

.PHONY: clean

# Hard clean: remove every untracked and ignored file in the working tree,
# preserving only baserom.gba (and embedded git repos like .deps/agbcc).
# After this you must rebuild the tools (and reinstall agbcc into tools/agbcc
# via .deps/agbcc/install.sh) before `make` will work again.
clean_all:
	git clean -dfx -e baserom.gba

.PHONY: clean_all

tag:
	gtags
	ctags -R
	cscope -Rbkq

.PHONY: tag

#### Recipes ####

# Comprssed Texts Recipes

# =========
# = Texts =
# =========
TEXT_DIR := texts
TEXT_TOOLS := scripts/texttools

TEXT_DECODER := $(PYTHON)  $(TEXT_TOOLS)/textdecoder.py
TEXT_DPARSER := $(PYTHON) $(TEXT_TOOLS)/textdeparser.py
TEXT_PROCESS := $(PYTHON) $(TEXT_TOOLS)/textprocess.py

TEXT_MAIN := $(TEXT_DIR)/texts.txt
TEXT_DEFS := $(TEXT_DIR)/textdefs.txt
TEXT_SRC  := $(TEXT_MAIN) $(shell find $(TEXT_DIR) -type f -name "*.txt")

TEXT_HEADER := include/constants/msg.h
MSG_LIST    := src/msg_data.c

src/msg_data.c: $(TEXT_SRC) $(TEXT_DEFS)
	@$(TEXT_PROCESS) $(TEXT_MAIN) $(TEXT_DEFS) $@ $(TEXT_HEADER) utf8

# Graphics Recipes

include graphics_file_rules.mk
include graphics/banim/assets/img/banim_img_rules.mk
include songs.mk
include json_data_rules.mk

%.s: ;
%.png: ;
%.pal: ;
%.aif: ;

%.1bpp: %.png  ; $(GBAGFX) $< $@
%.4bpp: %.png  ; $(GBAGFX) $< $@
%.8bpp: %.png  ; $(GBAGFX) $< $@
%.gbapal: %.pal ; $(PAL2GBAPAL) $< $@
%.gbapal: %.png ; $(GBAGFX) $< $@
%.lz: % ; $(GBAGFX) $< $@
%.rl: % ; $(GBAGFX) $< $@
%.fk: % ; ./scripts/compressor.py $< fk
%.bin: %.mar  ; $(MARTOMAP)  $< $@
# Background tile maps built from their screen PNGs (scripts/tsa_png.py). Only these eight.
BG_TSA_MAPS := $(addsuffix .bin,$(addprefix graphics/bg/bg_,Cell Grass_Plains_2 Interior_Black Castle_Back Garden Manse_Back Serafew_Village Volcano))
$(BG_TSA_MAPS): %.bin: %.screen.png %.png ; $(PYTHON) $(PNG2TSA) build $*.screen.png $*.png $@ $(if $(wildcard $*.overrides),--overrides $*.overrides)
sound/%.bin: sound/%.aif ; $(AIF2PCM) $< $@

%.4bpp.h: %.4bpp
	$(BIN2C) $< $(subst .,_,$(notdir $<)) | sed 's/^const //' > $@

%.feimg1.bin %.fetsa1.bin: %.png
	$(FETSATOOL) $< $*.feimg1.bin $*.fetsa1.bin

%.feimg2.bin %.fetsa2.bin: %.png
	$(FETSATOOL) $< $*.feimg2.bin $*.fetsa2.bin

%.feimg3.bin %.fetsa3.bin: %.png
	$(FETSATOOL) $< $*.feimg3.bin $*.fetsa3.bin

%.feimg4.bin %.fetsa4.bin: %.png
	$(FETSATOOL) $< $*.feimg4.bin $*.fetsa4.bin

# Battle Animation Recipes

$(BANIM_OBJECT): $(shell ./scripts/arm_compressing_linker.py -t linker_script_banim.txt -m)
	./scripts/arm_compressing_linker.py -o $@ -t linker_script_banim.txt -b 0x8c02000 -l $(LD) --objcopy $(OBJCOPY) -c ./scripts/compressor.py

%_modes.bin: %_motion.o
	$(OBJCOPY) -O binary -j .data.modes $< $@

%_oam_l.bin: %_motion.o
	$(OBJCOPY) -O binary -j .data.oam_l $< $@

%_oam_r.bin: %_motion.o
	$(OBJCOPY) -O binary -j .data.oam_r $< $@

# Automatic dependency generation

MAKEDEP = mkdir -p $(DEPS_DIR)/$(dir $*) && $(CPP) $(CPPFLAGS) $< -MM -MG -MT $*.o > $(DEPS_DIR)/$*.d

# Keep ROM dependencies for the default build and mixed goals like "test compare".
BUILD_GOALS := $(if $(MAKECMDGOALS),$(MAKECMDGOALS),$(ROM))
ifeq (,$(filter-out clean tag test,$(BUILD_GOALS)))
NODEP := 1
else
-include $(addprefix $(DEPS_DIR)/,$(CFILES:.c=.d))
endif

$(DEPS_DIR)/%.d: %.c
	@$(MAKEDEP)

$(OBJECTS_LST): $(ALL_OBJECTS)
	@echo $(ALL_OBJECTS) > $@

$(ELF): $(ALL_OBJECTS) $(OBJECTS_LST) $(LDSCRIPT) $(SYM_FILES)
	$(LD) -T $(LDSCRIPT) -Map $(MAP) @$(OBJECTS_LST) -R $(BANIM_OBJECT).sym.o -L tools/agbcc/lib -o $@ -lc -lgcc
	$(STRIP) -N .gcc2_compiled. $@

%.gba: %.elf
	$(OBJCOPY) --strip-debug -O binary --pad-to 0x9000000 --gap-fill=0xff $< $@

SKILL_FORCE:

.PHONY: SKILL_FORCE

$(DEPS_DIR)/skill_hack.flags: SKILL_FORCE
	@mkdir -p $(DEPS_DIR)
	@printf '%s\n' '$(if $(filter 1,$(SKILL_TEST_HACK)),set,$(if $(filter-out 0,$(SKILL_TEST_HACK)),$(SKILL_TEST_HACK),unset))' > $@.new
	@cmp -s $@.new $@ || mv $@.new $@
	@$(RM) -f $@.new

src/bmskills.o src/bmchain.o src/events_udefs.o: $(DEPS_DIR)/skill_hack.flags

$(C_OBJECTS): %.o: %.c $(DEPS_DIR)/%.d
	@$(MAKEDEP)
	$(CPP) $(CPPFLAGS) $< | iconv -f UTF-8 -t CP932 | $(CC1) $(CC1FLAGS) -o $*.s
	echo '.ALIGN 2, 0' >> $*.s
ifeq ($(UNAME),Darwin)
	$(SED) -f scripts/align_2_before_debug_section_for_osx.sed $*.s
else
	$(SED) '/.section	.debug_line/i\.align 2, 0' $*.s
endif
	$(AS) $(ASFLAGS) $*.s -o $@

ifeq ($(NODEP),1)
asm/%.o:      data_dep :=
else
asm/%.o:      data_dep = $(shell $(SCANINC) -I include -I "" $*.s)
endif

ifeq ($(NODEP),1)
src/%.o:      data_dep :=
else
src/%.o:      data_dep = $(shell $(SCANINC) -I include -I "" $*.s)
endif

ifeq ($(NODEP),1)
data/%.o:     data_dep :=
else
data/%.o:     data_dep = $(shell $(SCANINC) -I include -I "" $*.s)
endif

ifeq ($(NODEP),1)
banim/%.o:    data_dep :=
else
banim/%.o:    data_dep = $(shell $(SCANINC) -I include -I "" $*.s)
endif

ifeq ($(NODEP),1)
sound/%.o:    data_dep :=
else
sound/%.o:    data_dep = $(shell $(SCANINC) -I include -I "" $*.s)
endif

.SECONDEXPANSION:
$(ASM_OBJECTS): %.o: %.s $$(data_dep)
	$(AS) $(ASFLAGS) -g $< -o $@
%.lz:$(MAP_LAYOUT_SUBDIR)/%.bin ; $(GBAGFX) $< $@

# Don't delete intermediate files
.SECONDARY:

# debug print, to use, call "make print-(your label here)"
print-% : ; $(info $* is a $(flavor $*) variable set to [$($*)]) @true

#### Host-side tests ####

# Unit tests compile on the host with $(HOSTCC) against pure-logic sources.
# Each tests/test_*.c is a standalone executable with its own main(); it links
# the vendored Unity framework plus every src/engine_mechanics/*.c module.
# No GBA toolchain, agbcc, or baserom.gba is involved. The pure-logic rule:
# tested code may include only gba/types.h or <stdint.h> from include/ --
# never global.h, GBA headers, IWRAM globals, or engine externs; pass state
# in as parameters or structs.
#
# NOTE: future src/engine_mechanics/*.c modules that are wired into the game
# will also need ROM build registration (compiled via CFILES, placed by
# ldscript.txt). That registration is a separate task from this harness.

HOSTCC     ?= cc
HOSTCFLAGS ?= -std=gnu11 -Wall -Wextra -g -O0
TEST_DIR       := tests
TEST_BUILD     := $(TEST_DIR)/build
UNITY_SRC      := $(TEST_DIR)/vendor/unity/unity.c
TEST_INCLUDES  := -I include -I $(TEST_DIR) -I $(TEST_DIR)/vendor/unity
TEST_SRCS      := $(wildcard $(TEST_DIR)/test_*.c)
MECHANICS_SRCS := $(wildcard src/engine_mechanics/*.c)

# Only build names discovered in tests/test_*.c. Keep TEST out of shell commands.
ifneq ($(strip $(TEST)),)
TEST_SRCS := $(filter $(TEST_SRCS),$(TEST_DIR)/$(strip $(TEST)).c)
endif
TEST_BINS := $(patsubst $(TEST_DIR)/%.c,$(TEST_BUILD)/%,$(TEST_SRCS))

$(TEST_BUILD):
	mkdir -p $(TEST_BUILD)

# Rebuild selected binaries even after header-only changes or a change of host OS.
.PHONY: test FORCE_HOST_TEST
FORCE_HOST_TEST:

$(TEST_BUILD)/%: $(TEST_DIR)/%.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmchain: $(TEST_DIR)/test_bmchain.c src/bmchain.c src/bmskills.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCHAIN_ATTACK_TEST_HACK $(TEST_INCLUDES) $< src/bmchain.c src/bmskills.c $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter: $(TEST_DIR)/test_bmskills_adapter.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCURIOUS_DANCE_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_admiration: $(TEST_DIR)/test_bmskills_adapter_admiration.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DADMIRATION_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_crimson_cheer: $(TEST_DIR)/test_bmskills_adapter_crimson_cheer.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCRIMSON_CHEER_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_fair_fight: $(TEST_DIR)/test_bmskills_adapter_fair_fight.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DFAIR_FIGHT_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_disarming_sigh: $(TEST_DIR)/test_bmskills_adapter_disarming_sigh.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DDISARMING_SIGH_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_fairy_tale_folk: $(TEST_DIR)/test_bmskills_adapter_fairy_tale_folk.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DFAIRY_TALE_FOLK_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_divinely_inspiring: $(TEST_DIR)/test_bmskills_adapter_divinely_inspiring.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DDIVINELY_INSPIRING_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_fell_protection: $(TEST_DIR)/test_bmskills_adapter_fell_protection.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DFELL_PROTECTION_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_alabaster: $(TEST_DIR)/test_bmskills_adapter_alabaster.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DALABASTER_DUTY_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_aspiring_hero: $(TEST_DIR)/test_bmskills_adapter_aspiring_hero.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DASPIRING_HERO_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_blinding_flash: $(TEST_DIR)/test_bmskills_adapter_blinding_flash.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DBLINDING_FLASH_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_charmer: $(TEST_DIR)/test_bmskills_adapter_charmer.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCHARMER_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_energized: $(TEST_DIR)/test_bmskills_adapter_energized.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DENERGIZED_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_get_behind_me: $(TEST_DIR)/test_bmskills_adapter_get_behind_me.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DGET_BEHIND_ME_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_knightly_escort: $(TEST_DIR)/test_bmskills_adapter_knightly_escort.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DKNIGHTLY_ESCORT_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_make_a_killing: $(TEST_DIR)/test_bmskills_adapter_make_a_killing.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DMAKE_A_KILLING_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_moved_to_tears: $(TEST_DIR)/test_bmskills_adapter_moved_to_tears.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DMOVED_TO_TEARS_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_not_quite: $(TEST_DIR)/test_bmskills_adapter_not_quite.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DNOT_QUITE_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_party_animal: $(TEST_DIR)/test_bmskills_adapter_party_animal.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DPARTY_ANIMAL_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_racket_of_solm: $(TEST_DIR)/test_bmskills_adapter_racket_of_solm.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DRACKET_OF_SOLM_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_seconds: $(TEST_DIR)/test_bmskills_adapter_seconds.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DSECONDS_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_self_improver: $(TEST_DIR)/test_bmskills_adapter_self_improver.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DSELF_IMPROVER_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_share_spoils: $(TEST_DIR)/test_bmskills_adapter_share_spoils.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DSHARE_SPOILS_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_single_minded: $(TEST_DIR)/test_bmskills_adapter_single_minded.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DSINGLE_MINDED_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_stunning_smile: $(TEST_DIR)/test_bmskills_adapter_stunning_smile.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DSTUNNING_SMILE_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_trained_to_kill: $(TEST_DIR)/test_bmskills_adapter_trained_to_kill.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DTRAINED_TO_KILL_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_verdant_faith: $(TEST_DIR)/test_bmskills_adapter_verdant_faith.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DVERDANT_FAITH_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_weapon_insight: $(TEST_DIR)/test_bmskills_adapter_weapon_insight.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DWEAPON_INSIGHT_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_will_to_win: $(TEST_DIR)/test_bmskills_adapter_will_to_win.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DWILL_TO_WIN_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_air_raid: $(TEST_DIR)/test_bmskills_adapter_air_raid.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DAIR_RAID_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_allied_defense: $(TEST_DIR)/test_bmskills_adapter_allied_defense.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DALLIED_DEFENSE_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_back_at_you: $(TEST_DIR)/test_bmskills_adapter_back_at_you.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DBACK_AT_YOU_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_brave_assist: $(TEST_DIR)/test_bmskills_adapter_brave_assist.c src/bmchain.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DBRAVE_ASSIST_TEST_HACK $(TEST_INCLUDES) $< src/bmchain.c $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_careful_aim: $(TEST_DIR)/test_bmskills_adapter_careful_aim.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCAREFUL_AIM_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_chaos_style: $(TEST_DIR)/test_bmskills_adapter_chaos_style.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCHAOS_STYLE_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_clear_the_way: $(TEST_DIR)/test_bmskills_adapter_clear_the_way.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCLEAR_THE_WAY_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_convoy: $(TEST_DIR)/test_bmskills_adapter_convoy.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCONVOY_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_diffuse_healer: $(TEST_DIR)/test_bmskills_adapter_diffuse_healer.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DDIFFUSE_HEALER_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_divine_spirit: $(TEST_DIR)/test_bmskills_adapter_divine_spirit.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DDIVINE_SPIRIT_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_golden_lotus: $(TEST_DIR)/test_bmskills_adapter_golden_lotus.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DGOLDEN_LOTUS_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_grasping_void: $(TEST_DIR)/test_bmskills_adapter_grasping_void.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DGRASPING_VOID_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_hobble: $(TEST_DIR)/test_bmskills_adapter_hobble.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DHOBBLE_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_ignis: $(TEST_DIR)/test_bmskills_adapter_ignis.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DIGNIS_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_luna: $(TEST_DIR)/test_bmskills_adapter_luna.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DLUNA_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_meditation: $(TEST_DIR)/test_bmskills_adapter_meditation.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DMEDITATION_TEST_HACK $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_generosity: $(TEST_DIR)/test_bmskills_adapter_generosity.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DGENEROSITY_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_gentle_flower: $(TEST_DIR)/test_bmskills_adapter_gentle_flower.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DGENTLE_FLOWER_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_expertise: $(TEST_DIR)/test_bmskills_adapter_expertise.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DEXPERTISE_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_contemplative: $(TEST_DIR)/test_bmskills_adapter_contemplative.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -DCONTEMPLATIVE_TEST_HACK -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_big_personality: $(TEST_DIR)/test_bmskills_adapter_big_personality.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

$(TEST_BUILD)/test_bmskills_adapter_big_personality_disabled: $(TEST_DIR)/test_bmskills_adapter_big_personality_disabled.c $(UNITY_SRC) $(MECHANICS_SRCS) FORCE_HOST_TEST | $(TEST_BUILD)
	$(HOSTCC) $(HOSTCFLAGS) -I $(TEST_DIR)/stubs $(TEST_INCLUDES) $< $(UNITY_SRC) $(MECHANICS_SRCS) -o $@

test: $(TEST_BINS)
	@test -n "$(strip $(TEST_BINS))" || { echo "No matching tests in $(TEST_DIR)/test_*.c" >&2; exit 1; }
	@fail=0; for t in $(TEST_BINS); do echo "== $$t =="; ./$$t || fail=1; done; \
	  if [ $$fail -ne 0 ]; then echo "TESTS FAILED"; exit 1; fi; \
	  echo "ALL TESTS PASSED"
