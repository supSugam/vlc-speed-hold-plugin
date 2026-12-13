#ifndef VLC_SPEED_HOLD_PLAYBACK_H
#define VLC_SPEED_HOLD_PLAYBACK_H

#include <stdbool.h>
#include <stdint.h>
#include <vlc_common.h>
#include <vlc_interface.h>

float GetRate(intf_thread_t *p_intf_thread);
void SetRate(intf_thread_t *p_intf_thread, float rate);
void TogglePlayPause(intf_thread_t *p_intf_thread);
bool GetPlaybackTimeAndSpuDelay(intf_thread_t *p_intf_thread, int64_t *time_us_out, int64_t *spu_delay_us_out);
bool SeekToTime(intf_thread_t *p_intf_thread, int64_t target_time_us);

#endif /* VLC_SPEED_HOLD_PLAYBACK_H */
