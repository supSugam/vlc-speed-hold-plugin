#ifndef VLC_SPEED_HOLD_SUBTITLE_CUES_H
#define VLC_SPEED_HOLD_SUBTITLE_CUES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef struct subtitle_cue_t {
    int64_t start_us;
    int64_t end_us;
} subtitle_cue_t;

typedef struct subtitle_cue_list_t {
    subtitle_cue_t *cues;
    size_t count;
    size_t capacity;
} subtitle_cue_list_t;

bool append_subtitle_cue(subtitle_cue_list_t *list, int64_t start_us, int64_t end_us);
void sort_and_dedupe_cues(subtitle_cue_list_t *list);
void free_subtitle_cue_list(subtitle_cue_list_t *list);

ssize_t find_next_subtitle_index(const subtitle_cue_list_t *list, int64_t current_time_us);
ssize_t find_prev_subtitle_index(const subtitle_cue_list_t *list, int64_t current_time_us, int64_t replay_threshold_us);

#endif /* VLC_SPEED_HOLD_SUBTITLE_CUES_H */
