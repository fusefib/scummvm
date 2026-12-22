MODULE := engines/stos

MODULE_OBJS = \
	metaengine.o \
	saveload.o \
	stos.o \
	presenter.o \
	resources/program_file.o \
	audio/music.o \
	audio/music_sequence.o \
	graphics/cursor.o \
	graphics/font.o \
	graphics/packed_picture.o \
	graphics/sprite_bank.o \
	graphics/text_window.o \
	persee/adventure.o \
	persee/game.o \
	persee/parser.o \
	persee/program.o \
	persee/renderer.o \
	persee/resources.o \
	persee/save.o \
	persee/sequences.o \
	persee/state.o \
	persee/views.o

ifeq ($(ENABLE_STOS), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
