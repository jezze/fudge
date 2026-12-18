B:=\
    $(DIR_PKG)/doom/src/doom \

O:=\
    $(DIR_PKG)/doom/src/am_map.o \
    $(DIR_PKG)/doom/src/cybermind.o \
    $(DIR_PKG)/doom/src/d_client.o \
    $(DIR_PKG)/doom/src/d_deh.o \
    $(DIR_PKG)/doom/src/d_items.o \
    $(DIR_PKG)/doom/src/d_main.o \
    $(DIR_PKG)/doom/src/dbopl.o \
    $(DIR_PKG)/doom/src/doomdef.o \
    $(DIR_PKG)/doom/src/doomstat.o \
    $(DIR_PKG)/doom/src/dstrings.o \
    $(DIR_PKG)/doom/src/e6y.o \
    $(DIR_PKG)/doom/src/f_finale.o \
    $(DIR_PKG)/doom/src/f_wipe.o \
    $(DIR_PKG)/doom/src/g_game.o \
    $(DIR_PKG)/doom/src/g_overflow.o \
    $(DIR_PKG)/doom/src/hu_lib.o \
    $(DIR_PKG)/doom/src/hu_stuff.o \
    $(DIR_PKG)/doom/src/hu_tracers.o \
    $(DIR_PKG)/doom/src/i_main.o \
    $(DIR_PKG)/doom/src/i_sound.o \
    $(DIR_PKG)/doom/src/i_system.o \
    $(DIR_PKG)/doom/src/i_video.o \
    $(DIR_PKG)/doom/src/info.o \
    $(DIR_PKG)/doom/src/lprintf.o \
    $(DIR_PKG)/doom/src/m_argv.o \
    $(DIR_PKG)/doom/src/m_bbox.o \
    $(DIR_PKG)/doom/src/m_cheat.o \
    $(DIR_PKG)/doom/src/m_menu.o \
    $(DIR_PKG)/doom/src/m_misc.o \
    $(DIR_PKG)/doom/src/m_random.o \
    $(DIR_PKG)/doom/src/md5.o \
    $(DIR_PKG)/doom/src/memio.o \
    $(DIR_PKG)/doom/src/midifile.o \
    $(DIR_PKG)/doom/src/mus2mid.o \
    $(DIR_PKG)/doom/src/opl.o \
    $(DIR_PKG)/doom/src/opl_queue.o \
    $(DIR_PKG)/doom/src/oplplayer.o \
    $(DIR_PKG)/doom/src/p_ceilng.o \
    $(DIR_PKG)/doom/src/p_checksum.o \
    $(DIR_PKG)/doom/src/p_doors.o \
    $(DIR_PKG)/doom/src/p_enemy.o \
    $(DIR_PKG)/doom/src/p_floor.o \
    $(DIR_PKG)/doom/src/p_genlin.o \
    $(DIR_PKG)/doom/src/p_inter.o \
    $(DIR_PKG)/doom/src/p_lights.o \
    $(DIR_PKG)/doom/src/p_map.o \
    $(DIR_PKG)/doom/src/p_maputl.o \
    $(DIR_PKG)/doom/src/p_mobj.o \
    $(DIR_PKG)/doom/src/p_plats.o \
    $(DIR_PKG)/doom/src/p_pspr.o \
    $(DIR_PKG)/doom/src/p_saveg.o \
    $(DIR_PKG)/doom/src/p_setup.o \
    $(DIR_PKG)/doom/src/p_sight.o \
    $(DIR_PKG)/doom/src/p_spec.o \
    $(DIR_PKG)/doom/src/p_switch.o \
    $(DIR_PKG)/doom/src/p_telept.o \
    $(DIR_PKG)/doom/src/p_tick.o \
    $(DIR_PKG)/doom/src/p_user.o \
    $(DIR_PKG)/doom/src/port.o \
    $(DIR_PKG)/doom/src/r_bsp.o \
    $(DIR_PKG)/doom/src/r_data.o \
    $(DIR_PKG)/doom/src/r_demo.o \
    $(DIR_PKG)/doom/src/r_draw.o \
    $(DIR_PKG)/doom/src/r_filter.o \
    $(DIR_PKG)/doom/src/r_fps.o \
    $(DIR_PKG)/doom/src/r_main.o \
    $(DIR_PKG)/doom/src/r_patch.o \
    $(DIR_PKG)/doom/src/r_plane.o \
    $(DIR_PKG)/doom/src/r_segs.o \
    $(DIR_PKG)/doom/src/r_sky.o \
    $(DIR_PKG)/doom/src/r_things.o \
    $(DIR_PKG)/doom/src/s_advsound.o \
    $(DIR_PKG)/doom/src/s_sound.o \
    $(DIR_PKG)/doom/src/sc_man.o \
    $(DIR_PKG)/doom/src/sounds.o \
    $(DIR_PKG)/doom/src/st_lib.o \
    $(DIR_PKG)/doom/src/st_stuff.o \
    $(DIR_PKG)/doom/src/tables.o \
    $(DIR_PKG)/doom/src/v_video.o \
    $(DIR_PKG)/doom/src/version.o \
    $(DIR_PKG)/doom/src/w_memcache.o \
    $(DIR_PKG)/doom/src/w_wad.o \
    $(DIR_PKG)/doom/src/wi_stuff.o \
    $(DIR_PKG)/doom/src/z_bmalloc.o \
    $(DIR_PKG)/doom/src/z_zone.o \

L:=\
    $(DIR_LIB)/abi/abi.a \
    $(DIR_LIB)/fudge/fudge.a \

DOOM_WARNINGS:=-Wno-misleading-indentation -Wno-pointer-sign -Wno-switch -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-value -Wno-unused-function -Wno-stringop-overflow -Wno-missing-braces -Wno-format

$(DIR_PKG)/doom/src/%.s: PP_FLAGS:=$(PP_FLAGS) -DHAVE_CONFIG_H
$(DIR_PKG)/doom/src/%.s: CC_FLAGS:=$(filter-out $(CC_FLAGS_FLOAT), $(CC_FLAGS)) $(CC_FLAGS_FPU) -fcommon -fno-short-enums $(DOOM_WARNINGS)

include $(DIR_MK)/bin.mk
