#include <stdint.h>
#include <stdio.h>

#include "config.h"
#include "osd.h"
#include "playback.h"
#include "speed_filter_mouse.h"

static int resolve_mouse_button_mask(filter_t *p_filter)
{
    int option = (int)var_InheritInteger(p_filter, MOUSE_BUTTON_CFG);
    int button_index = MOUSE_BUTTON_LEFT;
    if (option == MOUSE_BUTTON_OPTION_MIDDLE) {
        button_index = MOUSE_BUTTON_CENTER;
    } else if (option == MOUSE_BUTTON_OPTION_RIGHT) {
        button_index = MOUSE_BUTTON_RIGHT;
    }
    return 1 << button_index;
}

static float resolve_target_rate(filter_t *p_filter, int mouse_x)
{
    bool is_regional = var_InheritBool(p_filter, REGIONAL_SPEED_CFG);
    if (is_regional && p_filter->fmt_in.video.i_width > 0) {
        float percentage = (float)mouse_x / (float)p_filter->fmt_in.video.i_width;
        if (percentage < EDGE_REGION_RATIO || percentage > (1.0f - EDGE_REGION_RATIO)) {
            return var_InheritFloat(p_filter, EDGE_ACCELERATION_RATE_CFG);
        }
    }
    return var_InheritFloat(p_filter, ACCELERATION_RATE_CFG);
}

static void format_speed_label(float rate, char *buffer, size_t size)
{
    if (rate == (float)(int)rate) {
        snprintf(buffer, size, "%dx", (int)rate);
    } else {
        snprintf(buffer, size, "%.2fx", rate);
    }
}

void SpeedHoldTimerCallback(void *data)
{
    filter_t *p_filter = (filter_t *)data;
    filter_sys_t *p_sys = p_filter ? p_filter->p_sys : NULL;
    if (!p_sys || !atomic_exchange(&p_sys->is_timer_scheduled, false)) {
        return;
    }

    vlc_mutex_lock(&p_sys->lock);
    if (p_sys->is_rate_changed_by_mouse) {
        vlc_mutex_unlock(&p_sys->lock);
        return;
    }
    p_sys->is_rate_changed_by_mouse = true;
    int mouse_x = p_sys->mouse_x;
    intf_thread_t *p_intf = p_sys->p_intf;
    vlc_mutex_unlock(&p_sys->lock);

    float new_rate = resolve_target_rate(p_filter, mouse_x);
    SetRate(p_intf, new_rate);

    char label[32];
    format_speed_label(new_rate, label, sizeof(label));
    display_speed_text(p_intf, label);
}

int HandleSpeedHoldMouse(filter_t *p_filter, vlc_mouse_t *p_mouse_out,
                         const vlc_mouse_t *p_mouse_old, const vlc_mouse_t *p_mouse_new)
{
    *p_mouse_out = *p_mouse_new;
    if (p_mouse_old->i_pressed == p_mouse_new->i_pressed) {
        return VLC_SUCCESS;
    }

    filter_sys_t *p_sys = p_filter->p_sys;
    if (!p_sys) {
        return VLC_SUCCESS;
    }

    int button_mask = resolve_mouse_button_mask(p_filter);
    bool is_pressed = (p_mouse_new->i_pressed & button_mask) != 0;
    bool was_pressed = (p_mouse_old->i_pressed & button_mask) != 0;

    if (is_pressed && !was_pressed) {
        vlc_mutex_lock(&p_sys->lock);
        if (!p_sys->is_rate_changed_by_mouse) {
            p_sys->original_rate = GetRate(p_sys->p_intf);
        }
        p_sys->mouse_x = p_mouse_new->i_x;
        p_sys->mouse_y = p_mouse_new->i_y;
        vlc_mutex_unlock(&p_sys->lock);

        int64_t delay_ms = var_InheritInteger(p_filter, HOLD_DELAY_CFG);
        if (delay_ms < HOLD_DELAY_MIN_MS) delay_ms = HOLD_DELAY_MIN_MS;
        if (delay_ms > HOLD_DELAY_MAX_MS) delay_ms = HOLD_DELAY_MAX_MS;

        atomic_store(&p_sys->is_timer_scheduled, true);
        vlc_timer_schedule(p_sys->timer, false, delay_ms * MICROSECONDS_PER_MILLISECOND, 0);
    } else if (!is_pressed && was_pressed) {
        vlc_timer_schedule(p_sys->timer, false, 0, 0);
        atomic_store(&p_sys->is_timer_scheduled, false);

        vlc_mutex_lock(&p_sys->lock);
        bool was_accelerated = p_sys->is_rate_changed_by_mouse;
        float restore_rate = p_sys->original_rate;
        intf_thread_t *p_intf = p_sys->p_intf;
        p_sys->is_rate_changed_by_mouse = false;
        vlc_mutex_unlock(&p_sys->lock);

        if (was_accelerated) {
            SetRate(p_intf, restore_rate);
            display_speed_text(p_intf, "");
        } else {
            TogglePlayPause(p_intf);
        }
    }
    return VLC_SUCCESS;
}
