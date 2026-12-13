#ifndef VLC_SPEED_HOLD_SUBTITLE_PARSER_H
#define VLC_SPEED_HOLD_SUBTITLE_PARSER_H

#include <stdbool.h>
#include <stddef.h>

#include "subtitle_cues.h"

typedef enum subtitle_format_t {
    SUBTITLE_FORMAT_UNKNOWN = 0,
    SUBTITLE_FORMAT_SRT,
    SUBTITLE_FORMAT_VTT,
    SUBTITLE_FORMAT_ASS
} subtitle_format_t;

subtitle_format_t detect_subtitle_format(const char *path);
bool parse_subtitle_buffer(const char *data, size_t length, subtitle_format_t format, subtitle_cue_list_t *list_out);

#endif /* VLC_SPEED_HOLD_SUBTITLE_PARSER_H */
