/**
 * @file study_quiz.h
 * @brief Quiz engine for Study Zone
 */

#ifndef STUDY_QUIZ_H
#define STUDY_QUIZ_H

#include "karissa_types.h"

/**
 * @brief Initialize the quiz system
 */
void quiz_init(void);

/**
 * @brief Get number of questions for a subject
 * @param subject The subject type
 * @return Number of questions available
 */
uint16_t quiz_get_question_count(subject_t subject);

/**
 * @brief Get current question for a subject
 * @param subject The subject type
 * @return Pointer to current question or NULL
 */
const quiz_question_t *quiz_get_current_question(subject_t subject);

/**
 * @brief Get a random question for a subject
 * @param subject The subject type
 * @return Pointer to a random question or NULL
 */
const quiz_question_t *quiz_get_random_question(subject_t subject);

/**
 * @brief Move to next question for a subject
 * @param subject The subject type
 */
void quiz_next_question(subject_t subject);

/**
 * @brief Check if answer is correct and update score
 * @param subject The subject type
 * @param answer_index Selected answer index (0-3)
 * @return true if correct
 */
bool quiz_check_answer(subject_t subject, uint8_t answer_index);

/**
 * @brief Get current score for a subject
 * @param subject The subject type
 * @param correct Output: number correct
 * @param total Output: total answered
 */
void quiz_get_score(subject_t subject, uint16_t *correct, uint16_t *total);

/**
 * @brief Reset quiz progress for a subject
 * @param subject The subject type
 */
void quiz_reset(subject_t subject);

/**
 * @brief Get subject name as string
 * @param subject The subject type
 * @return Subject name string
 */
const char *quiz_get_subject_name(subject_t subject);

#endif /* STUDY_QUIZ_H */
