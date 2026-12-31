PROJECT_ROOT := ../../..
SHORT_NAME := L
USE_NET := 1
FULL_NAME := Legend
APP_DEFINES := -DMDEC_CUSTOM=1 -DFIELD_RATE=50 -DWND_TITLE=\"Legend\" -DWND_WIDTH=960 -DWND_HEIGHT=720
APP_SOURCES := $(PROJECT_ROOT)/src/animated_surface.c \
	$(PROJECT_ROOT)/src/archive.c \
	$(PROJECT_ROOT)/src/audio.c \
	$(PROJECT_ROOT)/src/billboards.c \
	$(PROJECT_ROOT)/src/camera.c \
	$(PROJECT_ROOT)/src/campaign.c \
	$(PROJECT_ROOT)/src/collision.c \
	$(PROJECT_ROOT)/src/controls.c \
	$(PROJECT_ROOT)/src/devices.c \
	$(PROJECT_ROOT)/src/display.c \
	$(PROJECT_ROOT)/src/effects.c \
	$(PROJECT_ROOT)/src/enemy.c \
	$(PROJECT_ROOT)/src/geometry.c \
	$(PROJECT_ROOT)/src/ground.c \
	$(PROJECT_ROOT)/src/hd.c \
	$(PROJECT_ROOT)/src/hud.c \
	$(PROJECT_ROOT)/src/lighting.c \
	$(PROJECT_ROOT)/src/mesh_render.c \
	$(PROJECT_ROOT)/src/models.c \
	$(PROJECT_ROOT)/src/objects.c \
	$(PROJECT_ROOT)/src/online.c \
	$(PROJECT_ROOT)/src/online_game.c \
	$(PROJECT_ROOT)/src/online_world.c \
	$(PROJECT_ROOT)/src/ovl_map_credits.c \
	$(PROJECT_ROOT)/src/ovl_forest.c \
	$(PROJECT_ROOT)/src/ovl_city.c \
	$(PROJECT_ROOT)/src/ovl_gallery.c \
	$(PROJECT_ROOT)/src/ovl_arena.c \
	$(PROJECT_ROOT)/src/ovl_church.c \
	$(PROJECT_ROOT)/src/ovl_final.c \
	$(PROJECT_ROOT)/src/ovl_shop.c \
	$(PROJECT_ROOT)/src/ovl_menu.c \
	$(PROJECT_ROOT)/src/player.c \
	$(PROJECT_ROOT)/src/projectiles.c \
	$(PROJECT_ROOT)/src/props.c \
	$(PROJECT_ROOT)/src/scenery.c \
	$(PROJECT_ROOT)/src/stage_script.c \
	$(PROJECT_ROOT)/src/startup.c \
	$(PROJECT_ROOT)/src/textures.c \
	$(PROJECT_ROOT)/src/weather.c
WEB_EXCLUDE_FILES := DATA/*.RAW DATA/SLES_007.30 DATA/SYSTEM.CNF \
    DATA/FILE.DAT/7 DATA/FILE.DAT/11 DATA/FILE.DAT/154 DATA/FILE.DAT/160 \
    DATA/FILE.DAT/162 DATA/FILE.DAT/168 DATA/FILE.DAT/174 DATA/FILE.DAT/182 DATA/FILE.DAT/685
WEB_PACKAGER_FLAGS := --archive-exclusions $(PROJECT_ROOT)/src/platform/web/archive-exclusions.json
include ../../../../xport/src/platform/web/Makefile
