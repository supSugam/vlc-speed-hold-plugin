#ifndef VLC_SPEED_HOLD_FILTER_MOUSE_H
#define VLC_SPEED_HOLD_FILTER_MOUSE_H

#include <stdbool.h>
#include <vlc_atomic.h>
#include <vlc_common.h>
#include <vlc_filter.h>
#include <vlc_interface.h>
#include <vlc_mouse.h>
#include <vlc_threads.h>

struct filter_sys_t {
    vlc_mutex_t lock;
    vlc_timer_t timer;
    bool is_timer_initialized;
    atomic_bool is_timer_scheduled;
    float original_rate;
    bool is_rate_changed_by_mouse;
    int mouse_x;
    int mouse_y;
    intf_thread_t *p_intf;
};

void SpeedHoldTimerCallback(void *data);
int HandleSpeedHoldMouse(filter_t *p_filter, vlc_mouse_t *p_mouse_out,
                         const vlc_mouse_t *p_mouse_old, const vlc_mouse_t *p_mouse_new);

#endif /* VLC_SPEED_HOLD_FILTER_MOUSE_H */
