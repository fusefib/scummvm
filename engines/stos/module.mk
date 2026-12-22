MODULE := engines/stos

MODULE_OBJS = \
	metaengine.o \
	saveload.o \
	stos.o \
	presenter.o \
	shared/resources/program_file.o \
	shared/audio/music.o \
	shared/audio/music_sequence.o \
	shared/graphics/cursor.o \
	shared/graphics/font.o \
	shared/graphics/packed_picture.o \
	shared/graphics/sprite_bank.o \
	shared/graphics/text_window.o \
	persee/adventure.o \
	persee/game.o \
	persee/options.o \
	persee/parser.o \
	persee/program.o \
	persee/renderer.o \
	persee/resources.o \
	persee/save.o \
	persee/sequences.o \
	persee/state.o \
	persee/translation.o \
	persee/views.o

ifeq ($(ENABLE_STOS), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
