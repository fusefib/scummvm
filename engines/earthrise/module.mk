MODULE := engines/earthrise

MODULE_OBJS := \
	audio.o \
	audio_queue.o \
	audio_stream.o \
	bee.o \
	console.o \
	copy_protection.o \
	earthrise.o \
	figures.o \
	game_data.o \
	game_state.o \
	graphics_profile.o \
	input.o \
	inventory.o \
	key_panels.o \
	metaengine.o \
	parser.o \
	pressure.o \
	random.o \
	resident_ui.o \
	resources.o \
	room_ui.o \
	route.o \
	route_input.o \
	route_movement.o \
	savegame.o \
	saveload.o \
	sol_intro.o \
	user_keys.o \
	winter_score.o \
	rooms/antenna_box.o \
	rooms/cracked_passage.o \
	rooms/disintegrator.o \
	rooms/engine_pit.o \
	rooms/hub.o \
	rooms/maintenance_passage.o \
	rooms/projection_rooms.o \
	rooms/quarters.o \
	rooms/shore.o \
	rooms/surface.o \
	rooms/tunnel.o \
	rooms/vol0a_shuttle_cockpit.o \
	rooms/vol0b_airlock_drift.o \
	rooms/vol0b_shuttle_transit.o \
	rooms/vol0c_pod.o \
	rooms/vol0d_airlock.o \
	rooms/vol0d_bridge.o \
	rooms/vol0d_bridge_controls.o \
	rooms/vol1a_slime.o \
	rooms/vol1c_antenna.o \
	rooms/vol2a_excavation.o \
	rooms/vol2a_skylight.o \
	rooms/vol2b_personnel_office.o \
	rooms/vol2b_station_access.o \
	rooms/vol2b_station_gate.o \
	rooms/vol3a_ending.o \
	rooms/vol3a_radio_room.o \
	rooms/vol3b_brelt.o \
	rooms/vol3c_motor_room.o \
	rooms/vol3d_observatory.o \
	rooms/vol3d_security_office.o \
	rooms/vol3d_security_terminal.o \
	rooms/vol4a_greenhouse.o \
	rooms/vol4a_karik.o \
	rooms/vol4a_spider.o \
	rooms/vol4b_laboratory.o \
	rooms/vol4b_operations_access.o \
	rooms/vol4c_torch_cabinet.o \
	rooms/vol4c_zeld.o \
	rooms/vol4c_zeld_bee.o \
	rooms/vol5a_bedrooms.o \
	rooms/vol5a_residence_passages.o \
	rooms/vol5b_glitten.o \
	rooms/vol5b_kitchen.o \
	rooms/vol5b_magnet.o \
	rooms/vol6a_engine_control.o \
	rooms/vol6a_oxygen_valves.o \
	rooms/vol6b_ladder_shaft.o \
	rooms/vol6b_shaft_control.o \
	rooms/vol6c_machinery.o \
	rooms/vol6d_cave_fall.o \
	rooms/vol6d_mine_access.o \
	rooms/vol6d_tymak.o \
	rooms/vol6e_navigation_room.o

# This module can be built as a plugin
ifeq ($(ENABLE_EARTHRISE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
