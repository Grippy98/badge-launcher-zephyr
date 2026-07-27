cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(badge_launcher)

if(NOT WEST_TOPDIR)
    message(FATAL_ERROR "Build from the west workspace so DoomGeneric can be located")
endif()

set(DOOMGENERIC_DIR "${WEST_TOPDIR}/deps/doomgeneric/doomgeneric")

target_sources(app PRIVATE 
    src/main.c
    src/battery_status.c
    src/bq27220.c
    src/eeprom_reader_app.c
    src/fuel_gauge_app.c
    src/snake_game.c
    src/button_test.c
    src/beaglegotchi.c
    src/dvd_app.c
    
    # Assets
    src/assets/dvd/dvd.c
    src/assets/shutdown/qr.c
    src/assets/ti_logo.c
    src/assets/badge/badge_andrei.c
    src/badge_mode_app.c
    src/i2c_scanner_app.c
    src/shutdown_app.c
    src/beagle_run.c
    src/space_invaders.c
    src/brick_breaker.c
    src/beagle_man.c
    src/froggr.c
    src/about_app.c
    src/serial_monitor.c
    src/timer_app.c
    src/chip_tunez.c
    src/assets/dvd/beagle.c
    src/assets/beaglegotchi/eating.c
    src/assets/beaglegotchi/hungry.c
    src/assets/beaglegotchi/sleeping.c
    src/assets/beaglegotchi/standard.c
    
    # Doom
    src/doom_app.c
    src/w_file_zephyr.c
    src/doom_wad.c
    src/doom_stubs.c
    
    # DoomGeneric Core (Excluding platform/stdc files)
    ${DOOMGENERIC_DIR}/am_map.c
    ${DOOMGENERIC_DIR}/d_event.c
    ${DOOMGENERIC_DIR}/d_items.c
    ${DOOMGENERIC_DIR}/d_iwad.c
    ${DOOMGENERIC_DIR}/d_loop.c
    ${DOOMGENERIC_DIR}/d_main.c
    ${DOOMGENERIC_DIR}/d_mode.c
    ${DOOMGENERIC_DIR}/d_net.c
    ${DOOMGENERIC_DIR}/doomdef.c
    ${DOOMGENERIC_DIR}/doomgeneric.c
    ${DOOMGENERIC_DIR}/doomstat.c
    ${DOOMGENERIC_DIR}/dstrings.c
    ${DOOMGENERIC_DIR}/f_finale.c
    ${DOOMGENERIC_DIR}/f_wipe.c
    ${DOOMGENERIC_DIR}/g_game.c
    ${DOOMGENERIC_DIR}/gusconf.c
    ${DOOMGENERIC_DIR}/hu_lib.c
    ${DOOMGENERIC_DIR}/hu_stuff.c
    ${DOOMGENERIC_DIR}/i_cdmus.c
    ${DOOMGENERIC_DIR}/i_endoom.c
    ${DOOMGENERIC_DIR}/i_input.c
    ${DOOMGENERIC_DIR}/i_joystick.c
    ${DOOMGENERIC_DIR}/i_scale.c
    ${DOOMGENERIC_DIR}/i_sound.c
    ${DOOMGENERIC_DIR}/i_system.c
    ${DOOMGENERIC_DIR}/i_timer.c
    ${DOOMGENERIC_DIR}/i_video.c
    ${DOOMGENERIC_DIR}/icon.c
    ${DOOMGENERIC_DIR}/info.c
    ${DOOMGENERIC_DIR}/m_argv.c
    ${DOOMGENERIC_DIR}/m_bbox.c
    ${DOOMGENERIC_DIR}/m_cheat.c
    ${DOOMGENERIC_DIR}/m_config.c
    ${DOOMGENERIC_DIR}/m_controls.c
    ${DOOMGENERIC_DIR}/m_fixed.c
    ${DOOMGENERIC_DIR}/m_menu.c
    ${DOOMGENERIC_DIR}/m_misc.c
    ${DOOMGENERIC_DIR}/m_random.c
    ${DOOMGENERIC_DIR}/memio.c
    ${DOOMGENERIC_DIR}/mus2mid.c
    ${DOOMGENERIC_DIR}/p_ceilng.c
    ${DOOMGENERIC_DIR}/p_doors.c
    ${DOOMGENERIC_DIR}/p_enemy.c
    ${DOOMGENERIC_DIR}/p_floor.c
    ${DOOMGENERIC_DIR}/p_inter.c
    ${DOOMGENERIC_DIR}/p_lights.c
    ${DOOMGENERIC_DIR}/p_map.c
    ${DOOMGENERIC_DIR}/p_maputl.c
    ${DOOMGENERIC_DIR}/p_mobj.c
    ${DOOMGENERIC_DIR}/p_plats.c
    ${DOOMGENERIC_DIR}/p_pspr.c
    ${DOOMGENERIC_DIR}/p_saveg.c
    ${DOOMGENERIC_DIR}/p_setup.c
    ${DOOMGENERIC_DIR}/p_sight.c
    ${DOOMGENERIC_DIR}/p_spec.c
    ${DOOMGENERIC_DIR}/p_switch.c
    ${DOOMGENERIC_DIR}/p_telept.c
    ${DOOMGENERIC_DIR}/p_tick.c
    ${DOOMGENERIC_DIR}/p_user.c
    ${DOOMGENERIC_DIR}/r_bsp.c
    ${DOOMGENERIC_DIR}/r_data.c
    ${DOOMGENERIC_DIR}/r_draw.c
    ${DOOMGENERIC_DIR}/r_main.c
    ${DOOMGENERIC_DIR}/r_plane.c
    ${DOOMGENERIC_DIR}/r_segs.c
    ${DOOMGENERIC_DIR}/r_sky.c
    ${DOOMGENERIC_DIR}/r_things.c
    ${DOOMGENERIC_DIR}/s_sound.c
    ${DOOMGENERIC_DIR}/sha1.c
    ${DOOMGENERIC_DIR}/sounds.c
    ${DOOMGENERIC_DIR}/st_lib.c
    ${DOOMGENERIC_DIR}/st_stuff.c
    ${DOOMGENERIC_DIR}/statdump.c
    ${DOOMGENERIC_DIR}/tables.c
    ${DOOMGENERIC_DIR}/v_video.c
    ${DOOMGENERIC_DIR}/w_checksum.c
    ${DOOMGENERIC_DIR}/w_file.c
    ${DOOMGENERIC_DIR}/w_main.c
    ${DOOMGENERIC_DIR}/w_wad.c
    ${DOOMGENERIC_DIR}/wi_stuff.c
    ${DOOMGENERIC_DIR}/z_zone.c
)

target_include_directories(app PRIVATE 
    src/assets/beaglegotchi
    ${DOOMGENERIC_DIR}
)

target_compile_definitions(app PRIVATE 
    DOOMGENERIC_RESX=320 
    DOOMGENERIC_RESY=200
)

# Force include string.h for strdup in doomgeneric files
target_compile_options(app PRIVATE -include string.h)
target_compile_definitions(app PRIVATE _GNU_SOURCE)

# Disable original I_ZoneBase in i_system.c so we can override it in doom_stubs.c
set_source_files_properties(${DOOMGENERIC_DIR}/i_system.c PROPERTIES COMPILE_DEFINITIONS "I_ZoneBase=I_ZoneBase_Disabled")
