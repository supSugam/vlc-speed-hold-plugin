#ifndef VLC_SPEED_HOLD_SUBTITLE_NAV_H
#define VLC_SPEED_HOLD_SUBTITLE_NAV_H

#include <vlc_common.h>
#include <vlc_interface.h>

void SubtitleNavInit(void);
void SubtitleNavCleanup(void);
void JumpSubtitle(intf_thread_t *p_intf_thread, int direction);

#endif /* VLC_SPEED_HOLD_SUBTITLE_NAV_H */
