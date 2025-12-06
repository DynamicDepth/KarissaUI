/**
 * @file ui_study.c
 * @brief Study Zone screen implementation
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "study_quiz.h"
#include "bible.h"
#include "content_loader.h"
#include "esp_log.h"
#include <stdio.h>
#include "esp_random.h"

static const char *TAG = "ui_study";

/* UI Elements */
static lv_obj_t *tabview = NULL;
__attribute__((unused)) static lv_obj_t *tab_buttons[SUBJECT_COUNT] = {NULL};
static lv_obj_t *lbl_question = NULL;
static lv_obj_t *btn_options[4] = {NULL};
static lv_obj_t *lbl_explanation = NULL;
static lv_obj_t *lbl_score = NULL;
static lv_obj_t *lbl_streak = NULL;
static lv_obj_t *bar_progress = NULL;
static lv_obj_t *btn_next = NULL;
static lv_obj_t *panel_result = NULL;

/* Bible tab elements */
static lv_obj_t *lbl_verse_text = NULL;
static lv_obj_t *lbl_verse_ref = NULL;
static lv_obj_t *dropdown_topic = NULL;
static lv_obj_t *btn_prev_verse = NULL;
static lv_obj_t *btn_next_verse = NULL;

/* Current state */
static subject_t current_subject = SUBJECT_MATH;
static const quiz_question_ext_t *current_question = NULL;
static bool answer_submitted = false;
static int8_t selected_answer = -1;

/* Progress tracking */
static progress_data_t s_progress;

static void update_score_display(void)
{
    if (lbl_score != NULL) {
        static char score_buf[32];
        uint16_t correct = s_progress.subjects[current_subject].questions_correct;
        uint16_t total = s_progress.subjects[current_subject].questions_answered;
        snprintf(score_buf, sizeof(score_buf), "Score: %d/%d", correct, total);
        lv_label_set_text(lbl_score, score_buf);
    }

    if (lbl_streak != NULL) {
        static char streak_buf[32];
        uint16_t streak = s_progress.subjects[current_subject].current_streak;
        snprintf(streak_buf, sizeof(streak_buf), "Streak: %d", streak);
        lv_label_set_text(lbl_streak, streak_buf);
    }

    if (bar_progress != NULL) {
        uint8_t mastery = s_progress.subjects[current_subject].mastery_level;
        lv_bar_set_value(bar_progress, mastery, LV_ANIM_ON);
    }
}

static void load_question(void)
{
    if (current_subject == SUBJECT_BIBLE) {
        return;  /* Bible tab handled separately */
    }

    answer_submitted = false;
    selected_answer = -1;

    /* Try to load from SD card content first */
    if (content_is_loaded() && content_get_question_count(current_subject) > 0) {
        current_question = content_get_random_question(current_subject, 0);
    } else {
        current_question = NULL;
    }

    /* Hide result panel */
    if (panel_result != NULL) {
        lv_obj_add_flag(panel_result, LV_OBJ_FLAG_HIDDEN);
    }

    if (current_question != NULL) {
        /* Set question text */
        if (lbl_question != NULL) {
            lv_label_set_text(lbl_question, current_question->question);
        }

        /* Set option buttons */
        for (int i = 0; i < 4; i++) {
            if (btn_options[i] != NULL) {
                lv_obj_t *label = lv_obj_get_child(btn_options[i], 0);
                if (label != NULL) {
                    lv_label_set_text(label, current_question->options[i]);
                }
                /* Reset button style */
                lv_obj_set_style_bg_color(btn_options[i], lv_color_hex(0x2A2A4A), LV_PART_MAIN);
                lv_obj_clear_state(btn_options[i], LV_STATE_DISABLED);
            }
        }

        /* Enable next button but change text */
        if (btn_next != NULL) {
            lv_obj_t *label = lv_obj_get_child(btn_next, 0);
            if (label) lv_label_set_text(label, "Skip");
        }
    } else {
        /* No questions available - show fallback from embedded content */
        const quiz_question_t *fallback = quiz_get_random_question(current_subject);
        if (fallback != NULL && lbl_question != NULL) {
            lv_label_set_text(lbl_question, fallback->question);
            for (int i = 0; i < 4; i++) {
                if (btn_options[i] != NULL) {
                    lv_obj_t *label = lv_obj_get_child(btn_options[i], 0);
                    if (label != NULL) {
                        lv_label_set_text(label, fallback->options[i]);
                    }
                    lv_obj_set_style_bg_color(btn_options[i], lv_color_hex(0x2A2A4A), LV_PART_MAIN);
                }
            }
        } else if (lbl_question != NULL) {
            lv_label_set_text(lbl_question, "No questions available.\nPlease check SD card content.");
        }
    }

    update_score_display();
}

static void show_answer_result(bool correct, int correct_idx)
{
    answer_submitted = true;

    /* Show correct/incorrect colors */
    for (int i = 0; i < 4; i++) {
        if (btn_options[i] != NULL) {
            lv_obj_add_state(btn_options[i], LV_STATE_DISABLED);

            if (i == correct_idx) {
                lv_obj_set_style_bg_color(btn_options[i], COLOR_SUCCESS, LV_PART_MAIN);
            } else if (i == selected_answer && !correct) {
                lv_obj_set_style_bg_color(btn_options[i], COLOR_DANGER, LV_PART_MAIN);
            }
        }
    }

    /* Show explanation panel */
    if (panel_result != NULL) {
        lv_obj_clear_flag(panel_result, LV_OBJ_FLAG_HIDDEN);

        if (lbl_explanation != NULL) {
            const char *explanation = "";
            if (current_question != NULL && current_question->explanation[0] != '\0') {
                explanation = current_question->explanation;
            } else {
                explanation = correct ? "Great job! You got it right!" :
                              "That's not quite right. Keep studying!";
            }
            lv_label_set_text(lbl_explanation, explanation);
        }
    }

    /* Update progress */
    s_progress.subjects[current_subject].questions_answered++;
    if (correct) {
        s_progress.subjects[current_subject].questions_correct++;
        s_progress.subjects[current_subject].current_streak++;
        if (s_progress.subjects[current_subject].current_streak >
            s_progress.subjects[current_subject].best_streak) {
            s_progress.subjects[current_subject].best_streak =
                s_progress.subjects[current_subject].current_streak;
        }
    } else {
        s_progress.subjects[current_subject].current_streak = 0;
    }

    /* Update mastery level */
    if (s_progress.subjects[current_subject].questions_answered > 0) {
        s_progress.subjects[current_subject].mastery_level =
            (s_progress.subjects[current_subject].questions_correct * 100) /
            s_progress.subjects[current_subject].questions_answered;
    }

    /* Update daily progress */
    s_progress.daily_questions_done++;

    /* Save progress */
    content_save_progress(&s_progress);

    /* Update display */
    update_score_display();

    /* Change next button text */
    if (btn_next != NULL) {
        lv_obj_t *label = lv_obj_get_child(btn_next, 0);
        if (label) lv_label_set_text(label, "Next Question");
    }
}

static void option_click_handler(lv_event_t *e)
{
    if (answer_submitted) return;

    int option_idx = (int)(uintptr_t)lv_event_get_user_data(e);
    selected_answer = option_idx;

    /* Determine correct answer */
    int correct_idx = 0;
    if (current_question != NULL) {
        correct_idx = current_question->correct_index;
    } else {
        const quiz_question_t *fallback = quiz_get_current_question(current_subject);
        if (fallback) correct_idx = fallback->correct_index;
    }

    bool correct = (option_idx == correct_idx);
    show_answer_result(correct, correct_idx);
}

static void next_question_handler(lv_event_t *e)
{
    (void)e;
    load_question();
}

static void tab_changed_handler(lv_event_t *e)
{
    (void)e;

    uint16_t tab_idx = lv_tabview_get_tab_act(tabview);
    if (tab_idx < SUBJECT_COUNT) {
        current_subject = (subject_t)tab_idx;
        ESP_LOGI(TAG, "Switched to subject: %s", quiz_get_subject_name(current_subject));

        if (current_subject == SUBJECT_BIBLE) {
            /* Refresh Bible display */
            const bible_verse_t *verse = bible_get_current_verse();
            if (verse != NULL && lbl_verse_text != NULL) {
                lv_label_set_text(lbl_verse_text, verse->text);
                static char ref_buf[64];
                snprintf(ref_buf, sizeof(ref_buf), "- %s %d:%d",
                         verse->book, verse->chapter, verse->verse_start);
                if (lbl_verse_ref) lv_label_set_text(lbl_verse_ref, ref_buf);
            }
        } else {
            load_question();
        }
    }
}

static void topic_dropdown_handler(lv_event_t *e)
{
    (void)e;

    uint16_t sel = lv_dropdown_get_selected(dropdown_topic);
    bible_set_topic_filter((bible_topic_t)sel);

    const bible_verse_t *verse = bible_get_current_verse();
    if (verse != NULL) {
        if (lbl_verse_text) lv_label_set_text(lbl_verse_text, verse->text);
        static char ref_buf[64];
        snprintf(ref_buf, sizeof(ref_buf), "- %s %d:%d",
                 verse->book, verse->chapter, verse->verse_start);
        if (lbl_verse_ref) lv_label_set_text(lbl_verse_ref, ref_buf);
    }
}

static void prev_verse_handler(lv_event_t *e)
{
    (void)e;
    bible_prev_verse();

    const bible_verse_t *verse = bible_get_current_verse();
    if (verse != NULL) {
        if (lbl_verse_text) lv_label_set_text(lbl_verse_text, verse->text);
        static char ref_buf[64];
        snprintf(ref_buf, sizeof(ref_buf), "- %s %d:%d",
                 verse->book, verse->chapter, verse->verse_start);
        if (lbl_verse_ref) lv_label_set_text(lbl_verse_ref, ref_buf);
    }

    s_progress.verses_read++;
    s_progress.daily_verses_done++;
    content_save_progress(&s_progress);
}

static void next_verse_handler(lv_event_t *e)
{
    (void)e;
    bible_next_verse();

    const bible_verse_t *verse = bible_get_current_verse();
    if (verse != NULL) {
        if (lbl_verse_text) lv_label_set_text(lbl_verse_text, verse->text);
        static char ref_buf[64];
        snprintf(ref_buf, sizeof(ref_buf), "- %s %d:%d",
                 verse->book, verse->chapter, verse->verse_start);
        if (lbl_verse_ref) lv_label_set_text(lbl_verse_ref, ref_buf);
    }

    s_progress.verses_read++;
    s_progress.daily_verses_done++;
    content_save_progress(&s_progress);
}

static lv_obj_t *create_quiz_content(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(container, PADDING_MEDIUM, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    /* Progress bar at top */
    lv_obj_t *progress_container = lv_obj_create(container);
    lv_obj_set_size(progress_container, LV_PCT(100), 50);
    lv_obj_align(progress_container, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(progress_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(progress_container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(progress_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *mascot = lv_label_create(progress_container);
    lv_label_set_text(mascot, LV_SYMBOL_SETTINGS);  /* Robot mascot placeholder */
    lv_obj_set_style_text_font(mascot, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(mascot, COLOR_NEON_GREEN, 0);
    lv_obj_align(mascot, LV_ALIGN_LEFT_MID, 0, 0);

    bar_progress = lv_bar_create(progress_container);
    lv_obj_set_size(bar_progress, 300, 15);
    lv_obj_align(bar_progress, LV_ALIGN_LEFT_MID, 40, 0);
    lv_bar_set_range(bar_progress, 0, 100);
    lv_obj_add_style(bar_progress, &style_progress_bar, LV_PART_MAIN);
    lv_obj_add_style(bar_progress, &style_progress_indicator, LV_PART_INDICATOR);

    lbl_score = lv_label_create(progress_container);
    lv_label_set_text(lbl_score, "Score: 0/0");
    lv_obj_set_style_text_font(lbl_score, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_score, COLOR_WHITE, 0);
    lv_obj_align(lbl_score, LV_ALIGN_RIGHT_MID, -100, 0);

    lbl_streak = lv_label_create(progress_container);
    lv_label_set_text(lbl_streak, "Streak: 0");
    lv_obj_set_style_text_font(lbl_streak, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_streak, COLOR_NEON_PINK, 0);
    lv_obj_align(lbl_streak, LV_ALIGN_RIGHT_MID, 0, 0);

    /* Question card */
    lv_obj_t *question_card = lv_obj_create(container);
    lv_obj_set_size(question_card, LV_PCT(100), 100);
    lv_obj_align(question_card, LV_ALIGN_TOP_MID, 0, 55);
    ui_apply_card_style(question_card);
    lv_obj_clear_flag(question_card, LV_OBJ_FLAG_SCROLLABLE);

    lbl_question = lv_label_create(question_card);
    lv_label_set_text(lbl_question, "Loading question...");
    lv_obj_set_width(lbl_question, LV_PCT(95));
    lv_label_set_long_mode(lbl_question, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_question, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_question, COLOR_WHITE, 0);
    lv_obj_center(lbl_question);

    /* Answer options - 2x2 grid */
    lv_obj_t *options_container = lv_obj_create(container);
    lv_obj_set_size(options_container, LV_PCT(100), 160);
    lv_obj_align(options_container, LV_ALIGN_TOP_MID, 0, 165);
    lv_obj_set_style_bg_opa(options_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(options_container, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(options_container, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(options_container, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(options_container, LV_FLEX_ALIGN_SPACE_BETWEEN,
                          LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(options_container, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < 4; i++) {
        btn_options[i] = lv_btn_create(options_container);
        lv_obj_set_size(btn_options[i], 380, 65);
        lv_obj_set_style_bg_color(btn_options[i], lv_color_hex(0x2A2A4A), LV_PART_MAIN);
        lv_obj_set_style_bg_color(btn_options[i], lv_color_hex(0x3A3A5A), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn_options[i], RADIUS_MEDIUM, LV_PART_MAIN);
        lv_obj_set_style_border_width(btn_options[i], 0, LV_PART_MAIN);

        lv_obj_t *label = lv_label_create(btn_options[i]);
        lv_label_set_text(label, "Option");
        lv_obj_set_width(label, 360);
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_font(label, FONT_SIZE_BODY, 0);
        lv_obj_set_style_text_color(label, COLOR_WHITE, 0);
        lv_obj_center(label);

        lv_obj_add_event_cb(btn_options[i], option_click_handler, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)i);
    }

    /* Result/explanation panel (hidden initially) */
    panel_result = lv_obj_create(container);
    lv_obj_set_size(panel_result, LV_PCT(100), 70);
    lv_obj_align(panel_result, LV_ALIGN_TOP_MID, 0, 335);
    lv_obj_set_style_bg_color(panel_result, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_radius(panel_result, RADIUS_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel_result, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel_result, COLOR_NEON_PINK, LV_PART_MAIN);
    lv_obj_add_flag(panel_result, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(panel_result, LV_OBJ_FLAG_SCROLLABLE);

    lbl_explanation = lv_label_create(panel_result);
    lv_label_set_text(lbl_explanation, "");
    lv_obj_set_width(lbl_explanation, LV_PCT(95));
    lv_label_set_long_mode(lbl_explanation, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_explanation, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_explanation, COLOR_TEXT_SECONDARY, 0);
    lv_obj_center(lbl_explanation);

    /* Next button */
    btn_next = ui_create_styled_button(container, "Skip", true);
    lv_obj_set_size(btn_next, 200, 45);
    lv_obj_align(btn_next, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_event_cb(btn_next, next_question_handler, LV_EVENT_CLICKED, NULL);

    return container;
}

static lv_obj_t *create_bible_content(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(container, PADDING_MEDIUM, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    /* Topic dropdown */
    lv_obj_t *topic_container = lv_obj_create(container);
    lv_obj_set_size(topic_container, LV_PCT(100), 50);
    lv_obj_align(topic_container, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(topic_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(topic_container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(topic_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *topic_label = lv_label_create(topic_container);
    lv_label_set_text(topic_label, "Topic:");
    lv_obj_set_style_text_font(topic_label, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(topic_label, COLOR_WHITE, 0);
    lv_obj_align(topic_label, LV_ALIGN_LEFT_MID, 0, 0);

    dropdown_topic = lv_dropdown_create(topic_container);
    lv_dropdown_set_options(dropdown_topic,
        "All Topics\n"
        "Love\n"
        "Wisdom\n"
        "Courage\n"
        "Kindness\n"
        "Faith\n"
        "Hope");
    lv_obj_set_width(dropdown_topic, 200);
    lv_obj_align(dropdown_topic, LV_ALIGN_LEFT_MID, 70, 0);
    lv_obj_set_style_bg_color(dropdown_topic, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_set_style_text_color(dropdown_topic, COLOR_WHITE, LV_PART_MAIN);
    lv_obj_add_event_cb(dropdown_topic, topic_dropdown_handler, LV_EVENT_VALUE_CHANGED, NULL);

    /* Verse card */
    lv_obj_t *verse_card = lv_obj_create(container);
    lv_obj_set_size(verse_card, LV_PCT(100), 280);
    lv_obj_align(verse_card, LV_ALIGN_TOP_MID, 0, 60);
    ui_apply_card_style(verse_card);
    lv_obj_clear_flag(verse_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *verse_icon = lv_label_create(verse_card);
    lv_label_set_text(verse_icon, LV_SYMBOL_DUMMY);
    lv_obj_set_style_text_font(verse_icon, FONT_SIZE_HEADER, 0);
    lv_obj_set_style_text_color(verse_icon, COLOR_NEON_PINK, 0);
    lv_obj_align(verse_icon, LV_ALIGN_TOP_MID, 0, 10);

    lbl_verse_text = lv_label_create(verse_card);
    lv_label_set_text(lbl_verse_text, "Loading verse...");
    lv_obj_set_width(lbl_verse_text, LV_PCT(90));
    lv_label_set_long_mode(lbl_verse_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_verse_text, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_verse_text, COLOR_WHITE, 0);
    lv_obj_set_style_text_align(lbl_verse_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl_verse_text, LV_ALIGN_CENTER, 0, 0);

    lbl_verse_ref = lv_label_create(verse_card);
    lv_label_set_text(lbl_verse_ref, "");
    lv_obj_set_style_text_font(lbl_verse_ref, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_verse_ref, COLOR_NEON_GREEN, 0);
    lv_obj_align(lbl_verse_ref, LV_ALIGN_BOTTOM_MID, 0, -15);

    /* Navigation buttons */
    lv_obj_t *nav_container = lv_obj_create(container);
    lv_obj_set_size(nav_container, LV_PCT(100), 60);
    lv_obj_align(nav_container, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_opa(nav_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(nav_container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(nav_container, LV_OBJ_FLAG_SCROLLABLE);

    btn_prev_verse = ui_create_styled_button(nav_container, LV_SYMBOL_LEFT " Previous", false);
    lv_obj_set_size(btn_prev_verse, 180, 45);
    lv_obj_align(btn_prev_verse, LV_ALIGN_LEFT_MID, 50, 0);
    lv_obj_add_event_cb(btn_prev_verse, prev_verse_handler, LV_EVENT_CLICKED, NULL);

    btn_next_verse = ui_create_styled_button(nav_container, "Next " LV_SYMBOL_RIGHT, true);
    lv_obj_set_size(btn_next_verse, 180, 45);
    lv_obj_align(btn_next_verse, LV_ALIGN_RIGHT_MID, -50, 0);
    lv_obj_add_event_cb(btn_next_verse, next_verse_handler, LV_EVENT_CLICKED, NULL);

    /* Load initial verse */
    const bible_verse_t *verse = bible_get_current_verse();
    if (verse != NULL) {
        lv_label_set_text(lbl_verse_text, verse->text);
        static char ref_buf[64];
        snprintf(ref_buf, sizeof(ref_buf), "- %s %d:%d",
                 verse->book, verse->chapter, verse->verse_start);
        lv_label_set_text(lbl_verse_ref, ref_buf);
    }

    return container;
}

void ui_study_refresh_question(void)
{
    load_question();
}

void ui_study_create(void)
{
    ESP_LOGI(TAG, "Creating study screen");

    scr_study = lv_obj_create(NULL);
    lv_obj_add_style(scr_study, &style_bg_main, LV_PART_MAIN);
    lv_obj_clear_flag(scr_study, LV_OBJ_FLAG_SCROLLABLE);

    /* Header */
    ui_create_header(scr_study, "Study Zone");

    /* Load or initialize progress */
    if (!content_load_progress(&s_progress)) {
        content_init_progress(&s_progress, "Karissa");
    }

    /* Tab view for subjects */
    tabview = lv_tabview_create(scr_study, LV_DIR_TOP, 45);
    lv_obj_set_size(tabview, KARISSA_LCD_H_RES - 40, 440);
    lv_obj_align(tabview, LV_ALIGN_TOP_MID, 0, 75);
    lv_obj_set_style_bg_color(tabview, COLOR_BG_MAIN, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(tabview, LV_OPA_COVER, LV_PART_MAIN);

    /* Style tab buttons */
    lv_obj_t *tab_btns = lv_tabview_get_tab_btns(tabview);
    lv_obj_set_style_bg_color(tab_btns, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_text_color(tab_btns, COLOR_TEXT_SECONDARY, LV_PART_MAIN);
    lv_obj_set_style_text_color(tab_btns, COLOR_WHITE, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(tab_btns, COLOR_NEON_GREEN, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_font(tab_btns, FONT_SIZE_SMALL, LV_PART_MAIN);

    /* Create tabs */
    const char *tab_names[] = {"MATH", "SCIENCE", "ELA", "HISTORY", "STEM", "BIBLE"};

    for (int i = 0; i < SUBJECT_COUNT; i++) {
        lv_obj_t *tab = lv_tabview_add_tab(tabview, tab_names[i]);
        lv_obj_set_style_bg_opa(tab, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);

        if (i == SUBJECT_BIBLE) {
            create_bible_content(tab);
        } else {
            /* Quiz content will be shared, we just need to track which tab */
            create_quiz_content(tab);
        }
    }

    /* Tab change event */
    lv_obj_add_event_cb(tabview, tab_changed_handler, LV_EVENT_VALUE_CHANGED, NULL);

    /* Load initial question */
    load_question();

    /* Bottom dock */
    ui_create_dock(scr_study);

    ESP_LOGI(TAG, "Study screen created");
}
