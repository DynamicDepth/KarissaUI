/**
 * @file content_loader.h
 * @brief Load study content and Bible from SD card JSON files
 */

#ifndef CONTENT_LOADER_H
#define CONTENT_LOADER_H

#include "karissa_types.h"
#include <stdbool.h>

/* Maximum content limits */
#define MAX_QUESTIONS_PER_SUBJECT   500
#define MAX_BIBLE_VERSES            32000
#define MAX_CALENDAR_EVENTS         500
#define MAX_QUESTION_TEXT_LEN       512
#define MAX_OPTION_TEXT_LEN         128
#define MAX_EXPLANATION_LEN         512
#define MAX_VERSE_TEXT_LEN          1024

/* Extended quiz question with explanation */
typedef struct {
    char question[MAX_QUESTION_TEXT_LEN];
    char options[4][MAX_OPTION_TEXT_LEN];
    char explanation[MAX_EXPLANATION_LEN];
    uint8_t correct_index;
    subject_t subject;
    uint8_t difficulty;  /* 1-3: easy, medium, hard */
    char topic[64];      /* Specific topic within subject */
} quiz_question_ext_t;

/* Extended Bible verse with search support */
typedef struct {
    char book[32];
    uint8_t chapter;
    uint8_t verse_start;
    uint8_t verse_end;
    char text[MAX_VERSE_TEXT_LEN];
    bible_topic_t topic;
    char keywords[128];  /* Comma-separated keywords for search */
} bible_verse_ext_t;

/* Progress tracking structure */
typedef struct {
    char name[32];
    uint32_t last_session_timestamp;

    /* Per-subject progress */
    struct {
        uint16_t questions_answered;
        uint16_t questions_correct;
        uint16_t current_streak;
        uint16_t best_streak;
        uint8_t mastery_level;  /* 0-100 */
    } subjects[SUBJECT_COUNT];

    /* Bible reading progress */
    uint16_t verses_read;
    uint16_t last_verse_index;
    bible_topic_t last_topic;

    /* Games stats */
    struct {
        uint16_t games_played;
        uint16_t games_won;
    } games[GAME_COUNT];

    /* Achievements */
    uint32_t achievements_unlocked;  /* Bitmask */

    /* Daily goals */
    uint8_t daily_questions_goal;
    uint8_t daily_questions_done;
    uint8_t daily_verses_goal;
    uint8_t daily_verses_done;
} progress_data_t;

/**
 * @brief Initialize content loader and load all content from SD card
 * @return true if content loaded successfully
 */
bool content_loader_init(void);

/**
 * @brief Get number of loaded questions for a subject
 * @param subject Subject type
 * @return Number of questions available
 */
uint16_t content_get_question_count(subject_t subject);

/**
 * @brief Get a question by index
 * @param subject Subject type
 * @param index Question index
 * @return Pointer to question or NULL
 */
const quiz_question_ext_t *content_get_question(subject_t subject, uint16_t index);

/**
 * @brief Get a random question for a subject
 * @param subject Subject type
 * @param difficulty 0 for any, 1-3 for specific difficulty
 * @return Pointer to question or NULL
 */
const quiz_question_ext_t *content_get_random_question(subject_t subject, uint8_t difficulty);

/**
 * @brief Get number of loaded Bible verses
 * @return Number of verses available
 */
uint16_t content_get_verse_count(void);

/**
 * @brief Get a Bible verse by index
 * @param index Verse index
 * @return Pointer to verse or NULL
 */
const bible_verse_ext_t *content_get_verse(uint16_t index);

/**
 * @brief Get verses by topic
 * @param topic Topic filter
 * @param indices Output array for matching indices
 * @param max_results Maximum results to return
 * @return Number of matching verses
 */
uint16_t content_get_verses_by_topic(bible_topic_t topic, uint16_t *indices, uint16_t max_results);

/**
 * @brief Search Bible verses by keyword
 * @param keyword Search term
 * @param indices Output array for matching indices
 * @param max_results Maximum results to return
 * @return Number of matching verses
 */
uint16_t content_search_verses(const char *keyword, uint16_t *indices, uint16_t max_results);

/**
 * @brief Get Bible verse by book, chapter, verse
 * @param book Book name
 * @param chapter Chapter number
 * @param verse Verse number
 * @return Pointer to verse or NULL
 */
const bible_verse_ext_t *content_get_verse_by_reference(const char *book, uint8_t chapter, uint8_t verse);

/**
 * @brief Load progress from SD card
 * @param progress Output progress data
 * @return true if loaded successfully
 */
bool content_load_progress(progress_data_t *progress);

/**
 * @brief Save progress to SD card
 * @param progress Progress data to save
 * @return true if saved successfully
 */
bool content_save_progress(const progress_data_t *progress);

/**
 * @brief Initialize default progress for new user
 * @param progress Progress data to initialize
 * @param name User name
 */
void content_init_progress(progress_data_t *progress, const char *name);

/**
 * @brief Free all loaded content
 */
void content_loader_deinit(void);

/**
 * @brief Check if content is loaded
 * @return true if content is available
 */
bool content_is_loaded(void);

#endif /* CONTENT_LOADER_H */
