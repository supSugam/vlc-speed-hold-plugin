#include <stdlib.h>

#include "subtitle_cues.h"

/* Merge cues within 50 ms so simultaneous typesetting/lines step as one cue. */
#define SUBTITLE_DEDUPE_WINDOW_US 50000LL

static int compare_cues(const void *a, const void *b)
{
    const subtitle_cue_t *cue_a = (const subtitle_cue_t *)a;
    const subtitle_cue_t *cue_b = (const subtitle_cue_t *)b;
    if (cue_a->start_us < cue_b->start_us) return -1;
    if (cue_a->start_us > cue_b->start_us) return 1;
    if (cue_a->end_us < cue_b->end_us) return -1;
    if (cue_a->end_us > cue_b->end_us) return 1;
    return 0;
}

bool append_subtitle_cue(subtitle_cue_list_t *list, int64_t start_us, int64_t end_us)
{
    if (!list) {
        return false;
    }
    if (list->count == list->capacity) {
        size_t next_capacity = list->capacity == 0 ? 64 : list->capacity * 2;
        subtitle_cue_t *resized = realloc(list->cues, next_capacity * sizeof(subtitle_cue_t));
        if (!resized) {
            return false;
        }
        list->cues = resized;
        list->capacity = next_capacity;
    }
    list->cues[list->count].start_us = start_us;
    list->cues[list->count].end_us = end_us >= start_us ? end_us : start_us;
    list->count++;
    return true;
}

void sort_and_dedupe_cues(subtitle_cue_list_t *list)
{
    if (!list || list->count <= 1) {
        return;
    }
    qsort(list->cues, list->count, sizeof(subtitle_cue_t), compare_cues);

    size_t write_index = 1;
    for (size_t i = 1; i < list->count; i++) {
        subtitle_cue_t *prev = &list->cues[write_index - 1];
        const subtitle_cue_t *curr = &list->cues[i];
        if (curr->start_us - prev->start_us <= SUBTITLE_DEDUPE_WINDOW_US) {
            if (curr->end_us > prev->end_us) {
                prev->end_us = curr->end_us;
            }
            continue;
        }
        list->cues[write_index++] = *curr;
    }
    list->count = write_index;
}

void free_subtitle_cue_list(subtitle_cue_list_t *list)
{
    if (!list) {
        return;
    }
    free(list->cues);
    list->cues = NULL;
    list->count = 0;
    list->capacity = 0;
}

ssize_t find_next_subtitle_index(const subtitle_cue_list_t *list, int64_t current_time_us)
{
    if (!list || list->count == 0) {
        return -1;
    }
    size_t low = 0;
    size_t high = list->count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (list->cues[mid].start_us <= current_time_us) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return low < list->count ? (ssize_t)low : -1;
}

ssize_t find_prev_subtitle_index(const subtitle_cue_list_t *list, int64_t current_time_us, int64_t replay_threshold_us)
{
    if (!list || list->count == 0) {
        return -1;
    }
    size_t low = 0;
    size_t high = list->count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (list->cues[mid].start_us <= current_time_us) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low == 0) {
        return 0;
    }
    size_t current_index = low - 1;
    int64_t elapsed_us = current_time_us - list->cues[current_index].start_us;
    if (elapsed_us > replay_threshold_us || current_index == 0) {
        return (ssize_t)current_index;
    }
    return (ssize_t)(current_index - 1);
}
