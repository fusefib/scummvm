MODULE := engines/slickrock

MODULE_OBJS = \
	actor.o \
	hyperman/balloon.o \
	congo/branch.o \
	congo/inventory.o \
	congo/mac/balls.o \
	congo/mac/escape.o \
	congo/mac/gadgets.o \
	congo/mac/game.o \
	congo/mac/inventory.o \
	congo/mac/jungle.o \
	congo/mac/mines.o \
	congo/mac/movie.o \
	congo/mac/navigation.o \
	congo/mac/opening.o \
	congo/mac/panel.o \
	congo/mac/pda.o \
	congo/mac/resources.o \
	congo/mac/saveload.o \
	congo/mac/screen.o \
	congo/mac/sound.o \
	congo/mac/state.o \
	congo/mac/volcano.o \
	congo/mac/zinj.o \
	metaengine.o \
	congo/midi.o \
	hyperman/mine.o \
	movie.o \
	congo/palette.o \
	congo/saveload.o \
	hyperman/saveload.o \
	scene.o \
	script.o \
	slickrock.o \
	sound.o \
	srf.o \
	stage.o \
	state.o

ifeq ($(ENABLE_SLICKROCK), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

include $(srcdir)/rules.mk

DETECT_OBJS += $(MODULE)/detection.o
