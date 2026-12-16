MODULE := engines/vnm

MODULE_OBJS := \
	clubdead/access.o \
	clubdead/animation.o \
	clubdead/clock.o \
	clubdead/clubdead.o \
	clubdead/elevator.o \
	clubdead/ending.o \
	clubdead/font.o \
	clubdead/guide.o \
	clubdead/options.o \
	clubdead/panels.o \
	clubdead/saves.o \
	clubdead/scenario.o \
	clubdead/scn.o \
	dracula/dracula.o \
	dracula/movie.o \
	graphics.o \
	indian/cursor.o \
	indian/graphics.o \
	indian/movie.o \
	indian/saves.o \
	indian/script.o \
	indian/tables.o \
	metaengine.o \
	orpheo/cursor.o \
	orpheo/macmenu.o \
	orpheo/movie.o \
	orpheo/packets.o \
	orpheo/resource.o \
	orpheo/saves.o \
	orpheo/script.o \
	orpheo/slot_font.o \
	orpheo/sound.o \
	program.o \
	resource.o \
	saves.o \
	screen.o \
	script.o \
	slot_name.o \
	sound.o \
	umv.o \
	vnm.o \
	wiener/animation.o \
	wiener/enhancements.o \
	wiener/options.o \
	wiener/script.o \
	wiener/text.o

# This module can be built as a plugin
ifeq ($(ENABLE_VNM), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
