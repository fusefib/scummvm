MODULE := engines/vnm

MODULE_OBJS := \
	metaengine.o \
	program.o \
	resource.o \
	wiener/animation.o \
	wiener/enhancements.o \
	wiener/graphics.o \
	wiener/options.o \
	wiener/script.o \
	wiener/sound.o \
	wiener/text.o \
	wiener/wiener.o

# This module can be built as a plugin
ifeq ($(ENABLE_VNM), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
