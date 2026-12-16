MODULE := engines/earthrise

MODULE_OBJS := \
	audio.o \
	audio_queue.o \
	audio_stream.o \
	copy_protection.o \
	figures.o \
	game_data.o \
	game_state.o \
	graphics_profile.o \
	input.o \
	key_panels.o \
	metaengine.o \
	parser.o \
	random.o \
	resident_ui.o \
	resources.o \
	route.o \
	savegame.o \
	sol_intro.o \
	user_keys.o \
	winter_score.o \
	rooms/vol0c_pod.o

# This module can be built as a plugin
ifeq ($(ENABLE_EARTHRISE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
