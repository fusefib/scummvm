MODULE := engines/vnm

MODULE_OBJS := \
	graphics.o \
	indian/cursor.o \
	indian/graphics.o \
	indian/movie.o \
	indian/saves.o \
	indian/script.o \
	indian/tables.o \
	indian/text.o \
	metaengine.o \
	orpheo/cursor.o \
	orpheo/movie.o \
	orpheo/packets.o \
	orpheo/resource.o \
	orpheo/script.o \
	orpheo/sound.o \
	program.o \
	resource.o \
	script.o \
	sound.o \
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
