MODULE := engines/vnm

MODULE_OBJS := \
	indian/cursor.o \
	indian/movie.o \
	indian/saves.o \
	indian/script.o \
	metaengine.o \
	program.o \
	resource.o \
	script.o \
	vnm.o \
	wiener/animation.o \
	wiener/enhancements.o \
	wiener/graphics.o \
	wiener/options.o \
	wiener/script.o \
	wiener/sound.o \
	wiener/text.o

# This module can be built as a plugin
ifeq ($(ENABLE_VNM), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
