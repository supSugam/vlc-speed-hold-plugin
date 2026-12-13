#include <vlc_common.h>
#include <vlc_interface.h>
#include <vlc_input.h>
#if LIBVLC_VERSION_MAJOR >= 4
# include <vlc_player.h>
#endif
#include <vlc_playlist.h>

#include "playback.h"

#if LIBVLC_VERSION_MAJOR >= 4
static vlc_player_t *acquire_player(intf_thread_t *p_intf_thread)
{
    if (!p_intf_thread) {
        return NULL;
    }
    return vlc_playlist_GetPlayer(vlc_intf_GetMainPlaylist(p_intf_thread));
}
#else
static input_thread_t *acquire_current_input(intf_thread_t *p_intf_thread)
{
    if (!p_intf_thread) {
        return NULL;
    }
    playlist_t *p_playlist = pl_Get(p_intf_thread);
    return p_playlist ? playlist_CurrentInput(p_playlist) : NULL;
}
#endif

float GetRate(intf_thread_t *p_intf_thread)
{
#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = acquire_player(p_intf_thread);
    if (!player) return 1.0f;
    vlc_player_Lock(player);
    float rate = vlc_player_GetRate(player);
    vlc_player_Unlock(player);
    return rate;
#else
    input_thread_t *p_input = acquire_current_input(p_intf_thread);
    if (!p_input) return 1.0f;
    float rate = var_GetFloat(p_input, "rate");
    vlc_object_release(p_input);
    return rate;
#endif
}

void SetRate(intf_thread_t *p_intf_thread, float rate)
{
#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = acquire_player(p_intf_thread);
    if (!player) return;
    vlc_player_Lock(player);
    vlc_player_SetRate(player, rate);
    vlc_player_Unlock(player);
#else
    input_thread_t *p_input = acquire_current_input(p_intf_thread);
    if (p_input) {
        var_SetFloat(p_input, "rate", rate);
        vlc_object_release(p_input);
    }
#endif
}

void TogglePlayPause(intf_thread_t *p_intf_thread)
{
#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = acquire_player(p_intf_thread);
    if (!player) return;
    vlc_player_Lock(player);
    int state = vlc_player_GetState(player);
    state == VLC_PLAYER_STATE_PLAYING ? vlc_player_Pause(player) : vlc_player_Resume(player);
    vlc_player_Unlock(player);
#else
    if (!p_intf_thread) return;
    playlist_t *p_playlist = pl_Get(p_intf_thread);
    if (!p_playlist) return;
    playlist_status_t status = playlist_Status(p_playlist);
    playlist_Control(p_playlist, status == PLAYLIST_RUNNING ? PLAYLIST_PAUSE : PLAYLIST_PLAY, 0);
#endif
}

bool GetPlaybackTimeAndSpuDelay(intf_thread_t *p_intf_thread, int64_t *time_us_out, int64_t *spu_delay_us_out)
{
    if (!time_us_out || !spu_delay_us_out) return false;

#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = acquire_player(p_intf_thread);
    if (!player) return false;
    vlc_player_Lock(player);
    vlc_tick_t time_us = vlc_player_GetTime(player);
    vlc_tick_t delay_us = vlc_player_GetSubtitleDelay(player);
    vlc_player_Unlock(player);
    if (time_us == VLC_TICK_INVALID) return false;
    *time_us_out = (int64_t)time_us;
    *spu_delay_us_out = (int64_t)delay_us;
    return true;
#else
    input_thread_t *p_input = acquire_current_input(p_intf_thread);
    if (!p_input) return false;
    int64_t time_us = var_GetInteger(p_input, "time");
    int64_t delay_us = var_GetInteger(p_input, "spu-delay");
    vlc_object_release(p_input);
    if (time_us < 0) return false;
    *time_us_out = time_us;
    *spu_delay_us_out = delay_us;
    return true;
#endif
}

bool SeekToTime(intf_thread_t *p_intf_thread, int64_t target_time_us)
{
    if (target_time_us < 0) target_time_us = 0;

#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = acquire_player(p_intf_thread);
    if (!player) return false;
    vlc_player_Lock(player);
    vlc_player_SetTime(player, (vlc_tick_t)target_time_us);
    vlc_player_Unlock(player);
    return true;
#else
    input_thread_t *p_input = acquire_current_input(p_intf_thread);
    if (!p_input) return false;
    int result = var_SetInteger(p_input, "time", target_time_us);
    vlc_object_release(p_input);
    return result == VLC_SUCCESS;
#endif
}

