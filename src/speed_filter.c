#include <stdlib.h>

#include <vlc_common.h>
#include <vlc_filter.h>
#include <vlc_messages.h>

#include "osd.h"
#include "playback.h"
#include "speed_filter.h"
#include "speed_filter_mouse.h"

static intf_thread_t *g_interface_thread = NULL;

void RegisterFilterInterface(intf_thread_t *p_intf)
{
    g_interface_thread = p_intf;
}

static picture_t *filter_video(filter_t *p_filter, picture_t *p_pic_in)
{
    (void)p_filter;
    return p_pic_in;
}

#if LIBVLC_VERSION_MAJOR >= 4
static int filter_mouse_v4(filter_t *p_filter, vlc_mouse_t *p_mouse_new_out, const vlc_mouse_t *p_mouse_old)
{
    vlc_mouse_t mouse_new = *p_mouse_new_out;
    return HandleSpeedHoldMouse(p_filter, p_mouse_new_out, p_mouse_old, &mouse_new);
}

static const struct vlc_filter_operations filter_ops = {
    .filter_video = filter_video,
    .video_mouse = filter_mouse_v4,
    .close = (void (*)(filter_t *))CloseFilter,
};
#endif

int OpenFilter(vlc_object_t *p_this)
{
    filter_t *p_filter = (filter_t *)p_this;
    if (!g_interface_thread) {
        msg_Err(p_filter, "[Speed Hold] interface sub-plugin is not initialized. "
                "Enable it in Preferences -> All -> Interface -> Control interfaces and restart VLC.");
        return VLC_EGENERIC;
    }

    filter_sys_t *p_sys = calloc(1, sizeof(filter_sys_t));
    if (!p_sys) {
        return VLC_ENOMEM;
    }

    vlc_mutex_init(&p_sys->lock);
    p_sys->p_intf = g_interface_thread;
    p_sys->original_rate = GetRate(g_interface_thread);
    atomic_init(&p_sys->is_timer_scheduled, false);

    if (vlc_timer_create(&p_sys->timer, SpeedHoldTimerCallback, p_filter) != VLC_SUCCESS) {
        vlc_mutex_destroy(&p_sys->lock);
        free(p_sys);
        return VLC_EGENERIC;
    }
    p_sys->is_timer_initialized = true;
    p_filter->p_sys = p_sys;

#if LIBVLC_VERSION_MAJOR >= 4
    p_filter->ops = &filter_ops;
#else
    p_filter->pf_video_filter = filter_video;
    p_filter->pf_video_mouse = HandleSpeedHoldMouse;
#endif
    return VLC_SUCCESS;
}

void CloseFilter(vlc_object_t *p_this)
{
    filter_t *p_filter = (filter_t *)p_this;
    filter_sys_t *p_sys = p_filter->p_sys;
    if (!p_sys) {
        return;
    }

    /* Destroy the timer before freeing p_sys so no callback can race with cleanup. */
    if (p_sys->is_timer_initialized) {
        vlc_timer_destroy(p_sys->timer);
        p_sys->is_timer_initialized = false;
    }
    if (p_sys->is_rate_changed_by_mouse) {
        SetRate(p_sys->p_intf, p_sys->original_rate);
        display_speed_text(p_sys->p_intf, "");
    }
    vlc_mutex_destroy(&p_sys->lock);
    free(p_sys);
    p_filter->p_sys = NULL;
}
