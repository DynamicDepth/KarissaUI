/**
 * @file bible.h
 * @brief KJV Bible verse module for Karissa UI
 */

#ifndef BIBLE_H
#define BIBLE_H

#include "karissa_types.h"

/**
 * @brief Initialize the Bible module
 */
void bible_init(void);

/**
 * @brief Get total number of verses
 * @return Total verse count
 */
uint16_t bible_get_verse_count(void);

/**
 * @brief Get verse count for a specific topic
 * @param topic The topic filter
 * @return Number of verses matching topic
 */
uint16_t bible_get_topic_verse_count(bible_topic_t topic);

/**
 * @brief Set topic filter for verse browsing
 * @param topic The topic to filter by (BIBLE_TOPIC_ALL for no filter)
 */
void bible_set_topic_filter(bible_topic_t topic);

/**
 * @brief Get current topic filter
 * @return Current topic filter
 */
bible_topic_t bible_get_topic_filter(void);

/**
 * @brief Get current verse based on filter
 * @return Pointer to current verse or NULL
 */
const bible_verse_t *bible_get_current_verse(void);

/**
 * @brief Move to next verse (respects topic filter)
 */
void bible_next_verse(void);

/**
 * @brief Move to previous verse (respects topic filter)
 */
void bible_prev_verse(void);

/**
 * @brief Get a random verse (respects topic filter)
 * @return Pointer to a random verse
 */
const bible_verse_t *bible_get_random_verse(void);

/**
 * @brief Get verse at specific index
 * @param index Verse index
 * @return Pointer to verse or NULL if out of range
 */
const bible_verse_t *bible_get_verse_by_index(uint16_t index);

/**
 * @brief Get topic name as string
 * @param topic The topic type
 * @return Topic name string
 */
const char *bible_get_topic_name(bible_topic_t topic);

#endif /* BIBLE_H */
