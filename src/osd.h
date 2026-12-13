#ifndef VLC_SPEED_HOLD_OSD_H
#define VLC_SPEED_HOLD_OSD_H

#include <stdint.h>
#include <vlc_common.h>
#include <vlc_interface.h>

void display_osd_text(intf_thread_t *p_intf_thread, const char *text, int64_t duration_us);
void display_speed_text(intf_thread_t *p_intf_thread, const char *text);

#endif /* VLC_SPEED_HOLD_OSD_H */
