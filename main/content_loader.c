/**
 * @file content_loader.c
 * @brief Load study content and Bible from SD card JSON files
 */

#include "content_loader.h"
#include "sdcard.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "cJSON.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_random.h"

static const char *TAG = "content_loader";

/* Content storage - allocated in PSRAM for large datasets */
static quiz_question_ext_t *s_questions[SUBJECT_COUNT] = {NULL};
static uint16_t s_question_counts[SUBJECT_COUNT] = {0};

static bible_verse_ext_t *s_verses = NULL;
static uint16_t s_verse_count = 0;

static bool s_content_loaded = false;

/* Subject file names */
static const char *subject_files[] = {
    "math.json",
    "science.json",
    "ela.json",
    "history.json",
    "stem.json",
    "bible_quiz.json"  /* Bible quiz questions, separate from verses */
};

/* Topic string to enum mapping */
static bible_topic_t parse_bible_topic(const char *topic_str)
{
    if (topic_str == NULL) return BIBLE_TOPIC_ALL;

    if (strcasecmp(topic_str, "love") == 0) return BIBLE_TOPIC_LOVE;
    if (strcasecmp(topic_str, "wisdom") == 0) return BIBLE_TOPIC_WISDOM;
    if (strcasecmp(topic_str, "courage") == 0) return BIBLE_TOPIC_COURAGE;
    if (strcasecmp(topic_str, "kindness") == 0) return BIBLE_TOPIC_KINDNESS;
    if (strcasecmp(topic_str, "faith") == 0) return BIBLE_TOPIC_FAITH;
    if (strcasecmp(topic_str, "hope") == 0) return BIBLE_TOPIC_HOPE;

    return BIBLE_TOPIC_ALL;
}

/**
 * @brief Load questions for a single subject from JSON file
 */
static bool load_subject_questions(subject_t subject)
{
    if (subject >= SUBJECT_COUNT) return false;

    char path[128];
    snprintf(path, sizeof(path), "%s/%s", STUDY_PATH, subject_files[subject]);

    if (!sdcard_file_exists(path)) {
        ESP_LOGW(TAG, "Subject file not found: %s", path);
        return false;
    }

    char *json_buffer = NULL;
    size_t json_size = 0;

    if (!sdcard_read_file(path, &json_buffer, &json_size)) {
        ESP_LOGE(TAG, "Failed to read: %s", path);
        return false;
    }

    cJSON *root = cJSON_Parse(json_buffer);
    free(json_buffer);

    if (root == NULL) {
        ESP_LOGE(TAG, "Failed to parse JSON: %s", path);
        return false;
    }

    cJSON *questions = cJSON_GetObjectItem(root, "questions");
    if (!cJSON_IsArray(questions)) {
        ESP_LOGE(TAG, "Invalid questions array in: %s", path);
        cJSON_Delete(root);
        return false;
    }

    int count = cJSON_GetArraySize(questions);
    if (count <= 0 || count > MAX_QUESTIONS_PER_SUBJECT) {
        ESP_LOGE(TAG, "Invalid question count %d in: %s", count, path);
        cJSON_Delete(root);
        return false;
    }

    /* Allocate in PSRAM */
    s_questions[subject] = heap_caps_calloc(count, sizeof(quiz_question_ext_t),
                                             MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_questions[subject] == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for questions");
        cJSON_Delete(root);
        return false;
    }

    int loaded = 0;
    cJSON *q;
    cJSON_ArrayForEach(q, questions) {
        if (loaded >= count) break;

        quiz_question_ext_t *dest = &s_questions[subject][loaded];

        cJSON *question = cJSON_GetObjectItem(q, "question");
        cJSON *options = cJSON_GetObjectItem(q, "options");
        cJSON *correct = cJSON_GetObjectItem(q, "correct");
        cJSON *explanation = cJSON_GetObjectItem(q, "explanation");
        cJSON *difficulty = cJSON_GetObjectItem(q, "difficulty");
        cJSON *topic = cJSON_GetObjectItem(q, "topic");

        if (!cJSON_IsString(question) || !cJSON_IsArray(options) || !cJSON_IsNumber(correct)) {
            continue;
        }

        strncpy(dest->question, question->valuestring, MAX_QUESTION_TEXT_LEN - 1);
        dest->correct_index = (uint8_t)correct->valueint;
        dest->subject = subject;
        dest->difficulty = cJSON_IsNumber(difficulty) ? (uint8_t)difficulty->valueint : 2;

        if (cJSON_IsString(explanation)) {
            strncpy(dest->explanation, explanation->valuestring, MAX_EXPLANATION_LEN - 1);
        }

        if (cJSON_IsString(topic)) {
            strncpy(dest->topic, topic->valuestring, sizeof(dest->topic) - 1);
        }

        /* Load options */
        int opt_count = cJSON_GetArraySize(options);
        for (int i = 0; i < 4 && i < opt_count; i++) {
            cJSON *opt = cJSON_GetArrayItem(options, i);
            if (cJSON_IsString(opt)) {
                strncpy(dest->options[i], opt->valuestring, MAX_OPTION_TEXT_LEN - 1);
            }
        }

        loaded++;
    }

    s_question_counts[subject] = loaded;
    cJSON_Delete(root);

    ESP_LOGI(TAG, "Loaded %d questions for %s", loaded, subject_files[subject]);
    return true;
}

/**
 * @brief Load Bible verses from JSON file
 */
static bool load_bible_verses(void)
{
    const char *path = BIBLE_PATH "/kjv.json";

    if (!sdcard_file_exists(path)) {
        ESP_LOGW(TAG, "Bible file not found: %s", path);
        return false;
    }

    char *json_buffer = NULL;
    size_t json_size = 0;

    if (!sdcard_read_file(path, &json_buffer, &json_size)) {
        ESP_LOGE(TAG, "Failed to read Bible file");
        return false;
    }

    ESP_LOGI(TAG, "Parsing Bible JSON (%zu bytes)...", json_size);

    cJSON *root = cJSON_Parse(json_buffer);
    free(json_buffer);

    if (root == NULL) {
        ESP_LOGE(TAG, "Failed to parse Bible JSON");
        return false;
    }

    cJSON *verses = cJSON_GetObjectItem(root, "verses");
    if (!cJSON_IsArray(verses)) {
        ESP_LOGE(TAG, "Invalid verses array in Bible file");
        cJSON_Delete(root);
        return false;
    }

    int count = cJSON_GetArraySize(verses);
    if (count <= 0 || count > MAX_BIBLE_VERSES) {
        ESP_LOGE(TAG, "Invalid verse count: %d", count);
        cJSON_Delete(root);
        return false;
    }

    /* Allocate in PSRAM */
    s_verses = heap_caps_calloc(count, sizeof(bible_verse_ext_t),
                                 MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_verses == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for verses");
        cJSON_Delete(root);
        return false;
    }

    int loaded = 0;
    cJSON *v;
    cJSON_ArrayForEach(v, verses) {
        if (loaded >= count) break;

        bible_verse_ext_t *dest = &s_verses[loaded];

        cJSON *book = cJSON_GetObjectItem(v, "book");
        cJSON *chapter = cJSON_GetObjectItem(v, "chapter");
        cJSON *verse_start = cJSON_GetObjectItem(v, "verse");
        cJSON *verse_end = cJSON_GetObjectItem(v, "verse_end");
        cJSON *text = cJSON_GetObjectItem(v, "text");
        cJSON *topic = cJSON_GetObjectItem(v, "topic");
        cJSON *keywords = cJSON_GetObjectItem(v, "keywords");

        if (!cJSON_IsString(book) || !cJSON_IsNumber(chapter) ||
            !cJSON_IsNumber(verse_start) || !cJSON_IsString(text)) {
            continue;
        }

        strncpy(dest->book, book->valuestring, sizeof(dest->book) - 1);
        dest->chapter = (uint8_t)chapter->valueint;
        dest->verse_start = (uint8_t)verse_start->valueint;
        dest->verse_end = cJSON_IsNumber(verse_end) ? (uint8_t)verse_end->valueint : dest->verse_start;
        strncpy(dest->text, text->valuestring, MAX_VERSE_TEXT_LEN - 1);

        if (cJSON_IsString(topic)) {
            dest->topic = parse_bible_topic(topic->valuestring);
        }

        if (cJSON_IsString(keywords)) {
            strncpy(dest->keywords, keywords->valuestring, sizeof(dest->keywords) - 1);
        }

        loaded++;
    }

    s_verse_count = loaded;
    cJSON_Delete(root);

    ESP_LOGI(TAG, "Loaded %d Bible verses", loaded);
    return true;
}

bool content_loader_init(void)
{
    ESP_LOGI(TAG, "Initializing content loader");

    if (!sdcard_is_mounted()) {
        ESP_LOGE(TAG, "SD card not mounted");
        return false;
    }

    /* Load questions for each subject */
    for (int i = 0; i < SUBJECT_COUNT; i++) {
        load_subject_questions((subject_t)i);
    }

    /* Load Bible verses */
    load_bible_verses();

    s_content_loaded = true;

    /* Report what was loaded */
    uint32_t total_questions = 0;
    for (int i = 0; i < SUBJECT_COUNT; i++) {
        total_questions += s_question_counts[i];
    }

    ESP_LOGI(TAG, "Content loaded: %lu questions, %d verses",
             total_questions, s_verse_count);

    return true;
}

uint16_t content_get_question_count(subject_t subject)
{
    if (subject >= SUBJECT_COUNT) return 0;
    return s_question_counts[subject];
}

const quiz_question_ext_t *content_get_question(subject_t subject, uint16_t index)
{
    if (subject >= SUBJECT_COUNT) return NULL;
    if (index >= s_question_counts[subject]) return NULL;
    if (s_questions[subject] == NULL) return NULL;

    return &s_questions[subject][index];
}

const quiz_question_ext_t *content_get_random_question(subject_t subject, uint8_t difficulty)
{
    if (subject >= SUBJECT_COUNT) return NULL;
    if (s_question_counts[subject] == 0) return NULL;

    /* If no difficulty filter, return any random question */
    if (difficulty == 0) {
        uint16_t idx = esp_random() % s_question_counts[subject];
        return &s_questions[subject][idx];
    }

    /* Find questions matching difficulty */
    uint16_t matches[MAX_QUESTIONS_PER_SUBJECT];
    uint16_t match_count = 0;

    for (uint16_t i = 0; i < s_question_counts[subject] && match_count < MAX_QUESTIONS_PER_SUBJECT; i++) {
        if (s_questions[subject][i].difficulty == difficulty) {
            matches[match_count++] = i;
        }
    }

    if (match_count == 0) {
        /* Fall back to any question */
        uint16_t idx = esp_random() % s_question_counts[subject];
        return &s_questions[subject][idx];
    }

    uint16_t idx = matches[esp_random() % match_count];
    return &s_questions[subject][idx];
}

uint16_t content_get_verse_count(void)
{
    return s_verse_count;
}

const bible_verse_ext_t *content_get_verse(uint16_t index)
{
    if (index >= s_verse_count || s_verses == NULL) return NULL;
    return &s_verses[index];
}

uint16_t content_get_verses_by_topic(bible_topic_t topic, uint16_t *indices, uint16_t max_results)
{
    if (indices == NULL || max_results == 0 || s_verses == NULL) return 0;

    uint16_t found = 0;

    for (uint16_t i = 0; i < s_verse_count && found < max_results; i++) {
        if (topic == BIBLE_TOPIC_ALL || s_verses[i].topic == topic) {
            indices[found++] = i;
        }
    }

    return found;
}

uint16_t content_search_verses(const char *keyword, uint16_t *indices, uint16_t max_results)
{
    if (keyword == NULL || indices == NULL || max_results == 0 || s_verses == NULL) return 0;

    uint16_t found = 0;

    for (uint16_t i = 0; i < s_verse_count && found < max_results; i++) {
        /* Search in text and keywords */
        if (strcasestr(s_verses[i].text, keyword) != NULL ||
            strcasestr(s_verses[i].keywords, keyword) != NULL) {
            indices[found++] = i;
        }
    }

    return found;
}

const bible_verse_ext_t *content_get_verse_by_reference(const char *book, uint8_t chapter, uint8_t verse)
{
    if (book == NULL || s_verses == NULL) return NULL;

    for (uint16_t i = 0; i < s_verse_count; i++) {
        if (strcasecmp(s_verses[i].book, book) == 0 &&
            s_verses[i].chapter == chapter &&
            verse >= s_verses[i].verse_start &&
            verse <= s_verses[i].verse_end) {
            return &s_verses[i];
        }
    }

    return NULL;
}

bool content_load_progress(progress_data_t *progress)
{
    if (progress == NULL) return false;

    if (!sdcard_file_exists(PROGRESS_FILE)) {
        ESP_LOGI(TAG, "No progress file found, will create new one");
        return false;
    }

    char *json_buffer = NULL;
    size_t json_size = 0;

    if (!sdcard_read_file(PROGRESS_FILE, &json_buffer, &json_size)) {
        return false;
    }

    cJSON *root = cJSON_Parse(json_buffer);
    free(json_buffer);

    if (root == NULL) {
        ESP_LOGE(TAG, "Failed to parse progress file");
        return false;
    }

    /* Parse progress data */
    cJSON *name = cJSON_GetObjectItem(root, "name");
    if (cJSON_IsString(name)) {
        strncpy(progress->name, name->valuestring, sizeof(progress->name) - 1);
    }

    cJSON *timestamp = cJSON_GetObjectItem(root, "last_session");
    if (cJSON_IsNumber(timestamp)) {
        progress->last_session_timestamp = (uint32_t)timestamp->valueint;
    }

    /* Parse subject progress */
    cJSON *subjects = cJSON_GetObjectItem(root, "subjects");
    if (cJSON_IsArray(subjects)) {
        int idx = 0;
        cJSON *subj;
        cJSON_ArrayForEach(subj, subjects) {
            if (idx >= SUBJECT_COUNT) break;

            cJSON *answered = cJSON_GetObjectItem(subj, "answered");
            cJSON *correct = cJSON_GetObjectItem(subj, "correct");
            cJSON *streak = cJSON_GetObjectItem(subj, "streak");
            cJSON *best = cJSON_GetObjectItem(subj, "best_streak");
            cJSON *mastery = cJSON_GetObjectItem(subj, "mastery");

            if (cJSON_IsNumber(answered)) progress->subjects[idx].questions_answered = answered->valueint;
            if (cJSON_IsNumber(correct)) progress->subjects[idx].questions_correct = correct->valueint;
            if (cJSON_IsNumber(streak)) progress->subjects[idx].current_streak = streak->valueint;
            if (cJSON_IsNumber(best)) progress->subjects[idx].best_streak = best->valueint;
            if (cJSON_IsNumber(mastery)) progress->subjects[idx].mastery_level = mastery->valueint;

            idx++;
        }
    }

    /* Parse Bible progress */
    cJSON *bible = cJSON_GetObjectItem(root, "bible");
    if (cJSON_IsObject(bible)) {
        cJSON *read = cJSON_GetObjectItem(bible, "verses_read");
        cJSON *last = cJSON_GetObjectItem(bible, "last_verse");
        cJSON *topic = cJSON_GetObjectItem(bible, "last_topic");

        if (cJSON_IsNumber(read)) progress->verses_read = read->valueint;
        if (cJSON_IsNumber(last)) progress->last_verse_index = last->valueint;
        if (cJSON_IsNumber(topic)) progress->last_topic = topic->valueint;
    }

    /* Parse games progress */
    cJSON *games = cJSON_GetObjectItem(root, "games");
    if (cJSON_IsArray(games)) {
        int idx = 0;
        cJSON *game;
        cJSON_ArrayForEach(game, games) {
            if (idx >= GAME_COUNT) break;

            cJSON *played = cJSON_GetObjectItem(game, "played");
            cJSON *won = cJSON_GetObjectItem(game, "won");

            if (cJSON_IsNumber(played)) progress->games[idx].games_played = played->valueint;
            if (cJSON_IsNumber(won)) progress->games[idx].games_won = won->valueint;

            idx++;
        }
    }

    /* Parse daily goals */
    cJSON *daily = cJSON_GetObjectItem(root, "daily");
    if (cJSON_IsObject(daily)) {
        cJSON *q_goal = cJSON_GetObjectItem(daily, "questions_goal");
        cJSON *q_done = cJSON_GetObjectItem(daily, "questions_done");
        cJSON *v_goal = cJSON_GetObjectItem(daily, "verses_goal");
        cJSON *v_done = cJSON_GetObjectItem(daily, "verses_done");

        if (cJSON_IsNumber(q_goal)) progress->daily_questions_goal = q_goal->valueint;
        if (cJSON_IsNumber(q_done)) progress->daily_questions_done = q_done->valueint;
        if (cJSON_IsNumber(v_goal)) progress->daily_verses_goal = v_goal->valueint;
        if (cJSON_IsNumber(v_done)) progress->daily_verses_done = v_done->valueint;
    }

    cJSON *achievements = cJSON_GetObjectItem(root, "achievements");
    if (cJSON_IsNumber(achievements)) {
        progress->achievements_unlocked = (uint32_t)achievements->valueint;
    }

    cJSON_Delete(root);

    ESP_LOGI(TAG, "Loaded progress for %s", progress->name);
    return true;
}

bool content_save_progress(const progress_data_t *progress)
{
    if (progress == NULL) return false;

    /* Ensure directory exists */
    sdcard_mkdir(PROGRESS_PATH);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return false;

    cJSON_AddStringToObject(root, "name", progress->name);
    cJSON_AddNumberToObject(root, "last_session", progress->last_session_timestamp);

    /* Subject progress */
    cJSON *subjects = cJSON_AddArrayToObject(root, "subjects");
    for (int i = 0; i < SUBJECT_COUNT; i++) {
        cJSON *subj = cJSON_CreateObject();
        cJSON_AddNumberToObject(subj, "answered", progress->subjects[i].questions_answered);
        cJSON_AddNumberToObject(subj, "correct", progress->subjects[i].questions_correct);
        cJSON_AddNumberToObject(subj, "streak", progress->subjects[i].current_streak);
        cJSON_AddNumberToObject(subj, "best_streak", progress->subjects[i].best_streak);
        cJSON_AddNumberToObject(subj, "mastery", progress->subjects[i].mastery_level);
        cJSON_AddItemToArray(subjects, subj);
    }

    /* Bible progress */
    cJSON *bible = cJSON_AddObjectToObject(root, "bible");
    cJSON_AddNumberToObject(bible, "verses_read", progress->verses_read);
    cJSON_AddNumberToObject(bible, "last_verse", progress->last_verse_index);
    cJSON_AddNumberToObject(bible, "last_topic", progress->last_topic);

    /* Games progress */
    cJSON *games = cJSON_AddArrayToObject(root, "games");
    for (int i = 0; i < GAME_COUNT; i++) {
        cJSON *game = cJSON_CreateObject();
        cJSON_AddNumberToObject(game, "played", progress->games[i].games_played);
        cJSON_AddNumberToObject(game, "won", progress->games[i].games_won);
        cJSON_AddItemToArray(games, game);
    }

    /* Daily goals */
    cJSON *daily = cJSON_AddObjectToObject(root, "daily");
    cJSON_AddNumberToObject(daily, "questions_goal", progress->daily_questions_goal);
    cJSON_AddNumberToObject(daily, "questions_done", progress->daily_questions_done);
    cJSON_AddNumberToObject(daily, "verses_goal", progress->daily_verses_goal);
    cJSON_AddNumberToObject(daily, "verses_done", progress->daily_verses_done);

    cJSON_AddNumberToObject(root, "achievements", progress->achievements_unlocked);

    char *json_str = cJSON_Print(root);
    cJSON_Delete(root);

    if (json_str == NULL) {
        ESP_LOGE(TAG, "Failed to create progress JSON");
        return false;
    }

    bool result = sdcard_write_file(PROGRESS_FILE, json_str, strlen(json_str));
    cJSON_free(json_str);

    if (result) {
        ESP_LOGI(TAG, "Saved progress for %s", progress->name);
    }

    return result;
}

void content_init_progress(progress_data_t *progress, const char *name)
{
    if (progress == NULL) return;

    memset(progress, 0, sizeof(progress_data_t));

    if (name != NULL) {
        strncpy(progress->name, name, sizeof(progress->name) - 1);
    } else {
        strcpy(progress->name, "Karissa");
    }

    /* Set default daily goals */
    progress->daily_questions_goal = 10;
    progress->daily_verses_goal = 3;

    ESP_LOGI(TAG, "Initialized new progress for %s", progress->name);
}

void content_loader_deinit(void)
{
    /* Free questions */
    for (int i = 0; i < SUBJECT_COUNT; i++) {
        if (s_questions[i] != NULL) {
            heap_caps_free(s_questions[i]);
            s_questions[i] = NULL;
        }
        s_question_counts[i] = 0;
    }

    /* Free verses */
    if (s_verses != NULL) {
        heap_caps_free(s_verses);
        s_verses = NULL;
    }
    s_verse_count = 0;

    s_content_loaded = false;

    ESP_LOGI(TAG, "Content loader deinitialized");
}

bool content_is_loaded(void)
{
    return s_content_loaded;
}
