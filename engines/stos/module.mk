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
	grandad2/ambient.o \
	grandad2/amos_music.o \
	grandad2/animation.o \
	grandad2/data.o \
	grandad2/dialogue.o \
	grandad2/game.o \
	grandad2/give.o \
	grandad2/graphics.o \
	grandad2/hotspots.o \
	grandad2/input.o \
	grandad2/interface.o \
	grandad2/maestro.o \
	grandad2/movement.o \
	grandad2/objects.o \
	grandad2/program.o \
	grandad2/recovery.o \
	grandad2/resources.o \
	grandad2/rooms.o \
	grandad2/save.o \
	grandad2/state.o \
	grandad2/terminal.o \
	grandad2/text.o \
	grandad2/title.o \
	grandad2/treasure.o \
	grandad2/use.o \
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
