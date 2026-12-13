#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vlc_common.h>
#include <vlc_threads.h>

#include "config.h"
#include "osd.h"
#include "playback.h"
#include "subtitle_cues.h"
#include "subtitle_loader.h"
#include "subtitle_nav.h"

#define RAPID_TAP_WINDOW_US 800000LL
#define SEEK_MATCH_TOLERANCE_US 600000LL

static vlc_mutex_t nav_mutex;
static bool nav_mutex_initialized = false;
static char *cached_sub_path = NULL;
static subtitle_cue_list_t cached_cues = {0};
static ssize_t last_jump_index = -1;
static int64_t last_target_video_us = 0;
static int64_t last_jump_wall_us = 0;

static int64_t get_monotonic_us(void)
{
#if LIBVLC_VERSION_MAJOR >= 4
    return (int64_t)vlc_tick_now();
#else
    return (int64_t)mdate();
#endif
}

static void reset_cache_locked(void)
{
    free(cached_sub_path);
    cached_sub_path = NULL;
    free_subtitle_cue_list(&cached_cues);
    last_jump_index = -1;
    last_target_video_us = 0;
    last_jump_wall_us = 0;
}

static bool ensure_cues_loaded_locked(intf_thread_t *p_intf_thread)
{
    char *sub_path = resolve_external_subtitle_path(p_intf_thread);
    if (!sub_path) {
        reset_cache_locked();
        return false;
    }

    if (cached_sub_path && strcmp(cached_sub_path, sub_path) == 0 && cached_cues.count > 0) {
        free(sub_path);
        return true;
    }

    subtitle_cue_list_t loaded = {0};
    if (!load_subtitle_cues_from_file(sub_path, &loaded)) {
        free(sub_path);
        reset_cache_locked();
        return false;
    }

    reset_cache_locked();
    cached_sub_path = sub_path;
    cached_cues = loaded;
    return true;
}

void SubtitleNavInit(void)
{
    if (!nav_mutex_initialized) {
        vlc_mutex_init(&nav_mutex);
        nav_mutex_initialized = true;
    }
}

void SubtitleNavCleanup(void)
{
    if (!nav_mutex_initialized) return;
    vlc_mutex_lock(&nav_mutex);
    reset_cache_locked();
    vlc_mutex_unlock(&nav_mutex);
    vlc_mutex_destroy(&nav_mutex);
    nav_mutex_initialized = false;
}

void JumpSubtitle(intf_thread_t *p_intf_thread, int direction)
{
    if (!p_intf_thread || !nav_mutex_initialized || direction == 0) return;

    int64_t current_time_us = 0, spu_delay_us = 0;
    if (!GetPlaybackTimeAndSpuDelay(p_intf_thread, &current_time_us, &spu_delay_us)) return;

    vlc_mutex_lock(&nav_mutex);
    if (!ensure_cues_loaded_locked(p_intf_thread)) {
        vlc_mutex_unlock(&nav_mutex);
        display_osd_text(p_intf_thread, "No external subtitle", SUBTITLE_OSD_DURATION_US);
        return;
    }

    int64_t now_us = get_monotonic_us();
    int64_t diff_us = current_time_us - last_target_video_us;
    if (diff_us < 0) diff_us = -diff_us;

    ssize_t target_index = -1;
    if (last_jump_index >= 0 &&
        (now_us - last_jump_wall_us) <= RAPID_TAP_WINDOW_US &&
        diff_us <= SEEK_MATCH_TOLERANCE_US) {
        target_index = last_jump_index + (direction > 0 ? 1 : -1);
        if (target_index < 0) target_index = 0;
        else if ((size_t)target_index >= cached_cues.count) target_index = -1;
    } else {
        int64_t sub_time_us = current_time_us - spu_delay_us;
        target_index = direction > 0
            ? find_next_subtitle_index(&cached_cues, sub_time_us)
            : find_prev_subtitle_index(&cached_cues, sub_time_us, SUBTITLE_REPLAY_THRESHOLD_US);
    }

    if (target_index < 0 || (size_t)target_index >= cached_cues.count) {
        vlc_mutex_unlock(&nav_mutex);
        display_osd_text(p_intf_thread,
                         direction > 0 ? "End of subtitles" : "Start of subtitles",
                         SUBTITLE_OSD_DURATION_US);
        return;
    }

    int64_t seek_time_us = cached_cues.cues[target_index].start_us + spu_delay_us;
    if (seek_time_us < 0) seek_time_us = 0;

    last_jump_index = target_index;
    last_target_video_us = seek_time_us;
    last_jump_wall_us = now_us;
    size_t total_cues = cached_cues.count;
    vlc_mutex_unlock(&nav_mutex);

    if (SeekToTime(p_intf_thread, seek_time_us)) {
        char label[48];
        snprintf(label, sizeof(label), "Sub %lu/%lu",
                 (unsigned long)(target_index + 1), (unsigned long)total_cues);
        display_osd_text(p_intf_thread, label, SUBTITLE_OSD_DURATION_US);
    }
}
