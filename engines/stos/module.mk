MODULE := engines/stos

MODULE_OBJS = \
	metaengine.o \
	saveload.o \
	stos.o \
	presenter.o \
	shared/resources/compiled.o \
	shared/resources/program_file.o \
	shared/audio/music.o \
	shared/audio/music_sequence.o \
	shared/graphics/cursor.o \
	shared/graphics/font.o \
	shared/graphics/packed_picture.o \
	shared/graphics/sprite_bank.o \
	shared/graphics/text_window.o \
	shared/grandad/panels.o \
	shared/grandad/resources.o \
	grandad1/data.o \
	grandad1/dialogue.o \
	grandad1/game.o \
	grandad1/graphics.o \
	grandad1/hotspots.o \
	grandad1/input.o \
	grandad1/interface.o \
	grandad1/maze.o \
	grandad1/maze_data.o \
	grandad1/movement.o \
	grandad1/objects.o \
	grandad1/program.o \
	grandad1/resources.o \
	grandad1/rooms.o \
	grandad1/save.o \
	grandad1/state.o \
	grandad1/text.o \
	grandad1/title.o \
	grandad1/treasure.o \
	grandad1/use.o \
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
