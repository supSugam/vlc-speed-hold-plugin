#include <stdint.h>
#include <stdlib.h>

#include <vlc_common.h>
#include <vlc_actions.h>
#include <vlc_interface.h>

#include "config.h"
#include "hotkey_interface.h"
#include "speed_filter.h"
#include "subtitle_nav.h"

static vlc_object_t *get_libvlc_object(intf_thread_t *p_intf)
{
#if LIBVLC_VERSION_MAJOR >= 4
    return (vlc_object_t *)vlc_object_instance(p_intf);
#else
    return (vlc_object_t *)p_intf->obj.libvlc;
#endif
}

static uint_fast32_t parse_configured_hotkey(intf_thread_t *p_intf, const char *cfg_name)
{
    char *key_text = var_InheritString((vlc_object_t *)p_intf, cfg_name);
    if (!key_text || key_text[0] == '\0') {
        free(key_text);
        return KEY_UNSET;
    }
    uint_fast32_t keycode = vlc_str2keycode(key_text);
    free(key_text);
    return keycode;
}

static int on_key_pressed(vlc_object_t *p_obj, const char *var_name,
                          vlc_value_t old_val, vlc_value_t new_val, void *data)
{
    (void)p_obj;
    (void)var_name;
    (void)old_val;

    intf_thread_t *p_intf = (intf_thread_t *)data;
    uint_fast32_t pressed = (uint_fast32_t)new_val.i_int;
    if (!p_intf || pressed == KEY_UNSET) {
        return VLC_SUCCESS;
    }

    uint_fast32_t prev_key = parse_configured_hotkey(p_intf, SUBTITLE_PREV_KEY_CFG);
    if (prev_key != KEY_UNSET && pressed == prev_key) {
        JumpSubtitle(p_intf, -1);
        return VLC_SUCCESS;
    }

    uint_fast32_t next_key = parse_configured_hotkey(p_intf, SUBTITLE_NEXT_KEY_CFG);
    if (next_key != KEY_UNSET && pressed == next_key) {
        JumpSubtitle(p_intf, 1);
    }
    return VLC_SUCCESS;
}

int OpenSpeedHoldInterface(vlc_object_t *p_this)
{
    intf_thread_t *p_intf = (intf_thread_t *)p_this;
    SubtitleNavInit();
    RegisterFilterInterface(p_intf);
    var_AddCallback(get_libvlc_object(p_intf), "key-pressed", on_key_pressed, p_intf);
    return VLC_SUCCESS;
}

void CloseSpeedHoldInterface(vlc_object_t *p_this)
{
    intf_thread_t *p_intf = (intf_thread_t *)p_this;
    var_DelCallback(get_libvlc_object(p_intf), "key-pressed", on_key_pressed, p_intf);
    RegisterFilterInterface(NULL);
    SubtitleNavCleanup();
}
