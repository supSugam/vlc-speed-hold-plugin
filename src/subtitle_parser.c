#include <ctype.h>
#include <string.h>

#include "subtitle_parser.h"

static bool ends_with_ci(const char *str, const char *suffix)
{
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (str_len < suffix_len) {
        return false;
    }
    const char *tail = str + (str_len - suffix_len);
    for (size_t i = 0; i < suffix_len; i++) {
        if (tolower((unsigned char)tail[i]) != tolower((unsigned char)suffix[i])) {
            return false;
        }
    }
    return true;
}

subtitle_format_t detect_subtitle_format(const char *path)
{
    if (!path) return SUBTITLE_FORMAT_UNKNOWN;
    if (ends_with_ci(path, ".srt")) return SUBTITLE_FORMAT_SRT;
    if (ends_with_ci(path, ".vtt")) return SUBTITLE_FORMAT_VTT;
    if (ends_with_ci(path, ".ass") || ends_with_ci(path, ".ssa")) return SUBTITLE_FORMAT_ASS;
    return SUBTITLE_FORMAT_UNKNOWN;
}

static bool parse_uint_digits(const char **cursor, int min_digits, int max_digits, int64_t *value_out, int *digits_out)
{
    const char *p = *cursor;
    int64_t value = 0;
    int count = 0;
    while (count < max_digits && isdigit((unsigned char)*p)) {
        value = value * 10 + (*p - '0');
        p++;
        count++;
    }
    if (count < min_digits) {
        return false;
    }
    *cursor = p;
    *value_out = value;
    if (digits_out) *digits_out = count;
    return true;
}

static bool parse_timestamp(const char **cursor, bool allow_short_vtt, int64_t *time_us_out)
{
    const char *p = *cursor;
    while (*p == ' ' || *p == '\t') p++;

    int64_t first = 0, second = 0, third = 0;
    if (!parse_uint_digits(&p, 1, 3, &first, NULL) || *p != ':') return false;
    p++;
    if (!parse_uint_digits(&p, 2, 2, &second, NULL)) return false;

    int64_t hours = 0, minutes = 0, seconds = 0;
    if (*p == ':') {
        p++;
        if (!parse_uint_digits(&p, 2, 2, &third, NULL)) return false;
        hours = first;
        minutes = second;
        seconds = third;
    } else if (allow_short_vtt) {
        minutes = first;
        seconds = second;
    } else {
        return false;
    }

    int64_t frac_us = 0;
    if (*p == '.' || *p == ',') {
        p++;
        int64_t frac = 0;
        int digits = 0;
        if (!parse_uint_digits(&p, 1, 3, &frac, &digits)) return false;
        frac_us = (digits == 1) ? frac * 100000LL : (digits == 2) ? frac * 10000LL : frac * 1000LL;
    }

    *cursor = p;
    *time_us_out = ((hours * 3600LL) + (minutes * 60LL) + seconds) * 1000000LL + frac_us;
    return true;
}

static bool parse_line_cue(const char *line, size_t len, subtitle_format_t format, int64_t *start_out, int64_t *end_out)
{
    char buf[256];
    size_t copy_len = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
    memcpy(buf, line, copy_len);
    buf[copy_len] = '\0';

    const char *p = buf;
    while (*p == ' ' || *p == '\t') p++;

    if (format == SUBTITLE_FORMAT_ASS) {
        if (strncmp(p, "Dialogue:", 9) != 0) return false;
        const char *comma1 = strchr(p + 9, ',');
        if (!comma1) return false;
        const char *cursor = comma1 + 1;
        if (!parse_timestamp(&cursor, false, start_out) || *cursor != ',') return false;
        cursor++;
        return parse_timestamp(&cursor, false, end_out);
    }

    const char *arrow = strstr(p, "-->");
    if (!arrow) return false;
    bool short_vtt = (format == SUBTITLE_FORMAT_VTT);
    if (!parse_timestamp(&p, short_vtt, start_out)) return false;
    const char *cursor = arrow + 3;
    return parse_timestamp(&cursor, short_vtt, end_out);
}

bool parse_subtitle_buffer(const char *data, size_t length, subtitle_format_t format, subtitle_cue_list_t *list_out)
{
    if (!data || !list_out || format == SUBTITLE_FORMAT_UNKNOWN) {
        return false;
    }
    *list_out = (subtitle_cue_list_t){0};

    size_t offset = 0;
    if (length >= 3 && (unsigned char)data[0] == 0xEF &&
        (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF) {
        offset = 3;
    }

    while (offset < length) {
        size_t line_start = offset;
        while (offset < length && data[offset] != '\n' && data[offset] != '\r') {
            offset++;
        }
        int64_t start_us = 0, end_us = 0;
        if (parse_line_cue(data + line_start, offset - line_start, format, &start_us, &end_us)) {
            if (!append_subtitle_cue(list_out, start_us, end_us)) {
                free_subtitle_cue_list(list_out);
                return false;
            }
        }
        if (offset < length && data[offset] == '\r') offset++;
        if (offset < length && data[offset] == '\n') offset++;
    }

    sort_and_dedupe_cues(list_out);
    return list_out->count > 0;
}
