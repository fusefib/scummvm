MODULE := engines/slickrock

MODULE_OBJS = \
	actor.o \
	hyperman/balloon.o \
	congo/branch.o \
	congo/inventory.o \
	congo/mac/sound.o \
	congo/mac/resources.o \
	congo/mac/screen.o \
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
