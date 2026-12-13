#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "subtitle_cues.h"
#include "subtitle_parser.h"

static void test_srt_parsing_and_navigation(void)
{
    const char *srt =
        "\xEF\xBB\xBF"
        "1\r\n"
        "00:00:01,500 --> 00:00:03,000\r\n"
        "Hello A --> B\r\n\r\n"
        "2\n"
        "00:00:05,250 --> 00:00:08,000\n"
        "Second line\n\n"
        "3\n"
        "00:00:10.50 --> 00:00:12.00\n"
        "Third line\n";

    subtitle_cue_list_t list = {0};
    assert(detect_subtitle_format("movie.SRT") == SUBTITLE_FORMAT_SRT);
    assert(parse_subtitle_buffer(srt, strlen(srt), SUBTITLE_FORMAT_SRT, &list));
    assert(list.count == 3);
    assert(list.cues[0].start_us == 1500000LL);
    assert(list.cues[1].start_us == 5250000LL);
    assert(list.cues[2].start_us == 10500000LL);

    assert(find_next_subtitle_index(&list, 0) == 0);
    assert(find_next_subtitle_index(&list, 1500000LL) == 1);
    assert(find_next_subtitle_index(&list, 11000000LL) == -1);

    /* Before first cue clamps to first cue */
    assert(find_prev_subtitle_index(&list, 500000LL, 1500000LL) == 0);
    /* Within 1500 ms of cue 1 jumps to cue 0 */
    assert(find_prev_subtitle_index(&list, 6000000LL, 1500000LL) == 0);
    /* Past 1500 ms of cue 1 replays cue 1 */
    assert(find_prev_subtitle_index(&list, 7000000LL, 1500000LL) == 1);

    free_subtitle_cue_list(&list);
}

static void test_vtt_parsing(void)
{
    const char *vtt =
        "WEBVTT\n\n"
        "00:12.5 --> 00:15.000 align:start\n"
        "Short timestamp\n\n"
        "01:02:03.456 --> 01:02:05.789\n"
        "Long timestamp\n";

    subtitle_cue_list_t list = {0};
    assert(detect_subtitle_format("/tmp/sub.vtt") == SUBTITLE_FORMAT_VTT);
    assert(parse_subtitle_buffer(vtt, strlen(vtt), SUBTITLE_FORMAT_VTT, &list));
    assert(list.count == 2);
    assert(list.cues[0].start_us == 12500000LL);
    assert(list.cues[1].start_us == 3723456000LL);
    free_subtitle_cue_list(&list);
}

static void test_ass_sorting_and_dedupe(void)
{
    const char *ass =
        "[Events]\n"
        "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
        "Dialogue: 0,0:00:20.00,0:00:22.00,Default,,0,0,0,,Later\n"
        "Dialogue: 1,0:00:05.00,0:00:07.00,Sign,,0,0,0,,Simultaneous A\n"
        "Dialogue: 0,0:00:05.02,0:00:08.50,Default,,0,0,0,,Simultaneous B\n";

    subtitle_cue_list_t list = {0};
    assert(detect_subtitle_format("ep01.ass") == SUBTITLE_FORMAT_ASS);
    assert(parse_subtitle_buffer(ass, strlen(ass), SUBTITLE_FORMAT_ASS, &list));
    assert(list.count == 2);
    assert(list.cues[0].start_us == 5000000LL);
    assert(list.cues[0].end_us == 8500000LL);
    assert(list.cues[1].start_us == 20000000LL);
    free_subtitle_cue_list(&list);
}

int main(void)
{
    test_srt_parsing_and_navigation();
    test_vtt_parsing();
    test_ass_sorting_and_dedupe();
    printf("All subtitle parser tests passed.\n");
    return 0;
}
