/**
 * @file study_quiz.c
 * @brief Quiz engine implementation - Missouri Learning Standards 6th Grade
 */

#include "study_quiz.h"
#include "esp_log.h"
#include "esp_random.h"
#include <string.h>

static const char *TAG = "study_quiz";

/* ========== Math Questions (Ratios, Rational Numbers, Expressions, Geometry, Statistics) ========== */
static const quiz_question_t math_questions[] = {
    {
        .question = "What is the ratio of 12 to 4 in simplest form?",
        .options = {"3:1", "4:1", "2:1", "6:2"},
        .correct_index = 0,
        .subject = SUBJECT_MATH
    },
    {
        .question = "Which fraction is equivalent to 0.75?",
        .options = {"1/2", "3/4", "2/3", "4/5"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "What is the value of 3 + 4 x 2?",
        .options = {"14", "11", "10", "24"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "A rectangle has length 8 and width 5. What is the area?",
        .options = {"13", "26", "40", "80"},
        .correct_index = 2,
        .subject = SUBJECT_MATH
    },
    {
        .question = "What is the mean of: 10, 15, 20, 25, 30?",
        .options = {"15", "20", "25", "100"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "Which number is a rational number?",
        .options = {"Pi", "Square root of 2", "1/3", "Square root of 5"},
        .correct_index = 2,
        .subject = SUBJECT_MATH
    },
    {
        .question = "If x = 5, what is 2x + 3?",
        .options = {"10", "13", "8", "15"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "What is 25% of 80?",
        .options = {"15", "20", "25", "40"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "How many degrees are in a triangle?",
        .options = {"90", "180", "270", "360"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    },
    {
        .question = "What is the median of: 3, 7, 9, 12, 15?",
        .options = {"7", "9", "10", "12"},
        .correct_index = 1,
        .subject = SUBJECT_MATH
    }
};

/* ========== Science Questions (Ecosystems, Heredity, Weather, Matter) ========== */
static const quiz_question_t science_questions[] = {
    {
        .question = "What is the role of a producer in an ecosystem?",
        .options = {"Eat other animals", "Make food from sunlight", "Break down dead matter", "Hunt prey"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What carries genetic information from parents to offspring?",
        .options = {"Blood", "DNA", "Oxygen", "Water"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What type of weather front brings thunderstorms?",
        .options = {"Warm front", "Cold front", "Stationary front", "Dry front"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What are the three states of matter?",
        .options = {"Hot, cold, warm", "Solid, liquid, gas", "Heavy, light, medium", "Big, small, tiny"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What layer of Earth do we live on?",
        .options = {"Core", "Mantle", "Crust", "Outer core"},
        .correct_index = 2,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What do decomposers do in an ecosystem?",
        .options = {"Hunt prey", "Make oxygen", "Break down dead organisms", "Produce food"},
        .correct_index = 2,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "Ball pythons are cold-blooded. What does this mean?",
        .options = {"They are always cold", "Body temp matches surroundings", "They live in cold places", "They have cold blood"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What causes tectonic plates to move?",
        .options = {"Wind", "Ocean currents", "Heat from Earth's core", "Gravity from the moon"},
        .correct_index = 2,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What is the water cycle?",
        .options = {"Water in a circle", "Water moving through environment", "Rain falling down", "Rivers flowing"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    },
    {
        .question = "What is a dominant trait?",
        .options = {"A weak trait", "A trait that shows up", "A hidden trait", "A rare trait"},
        .correct_index = 1,
        .subject = SUBJECT_SCIENCE
    }
};

/* ========== ELA Questions (Theme, Inference, Writing, Grammar) ========== */
static const quiz_question_t ela_questions[] = {
    {
        .question = "What is the theme of a story?",
        .options = {"The setting", "The main message", "The characters", "The plot"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What does it mean to make an inference?",
        .options = {"Copy exactly", "Use clues to figure out", "Ask someone", "Read aloud"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "Which is a complete sentence?",
        .options = {"Running fast.", "She runs fast.", "Fast running girl.", "Runs and jumps."},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What is a noun?",
        .options = {"Action word", "Person, place, or thing", "Describing word", "Connecting word"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What is the purpose of a narrative essay?",
        .options = {"Persuade", "Tell a story", "Explain facts", "List items"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "Which word is a verb?",
        .options = {"Beautiful", "Quickly", "Jump", "Happiness"},
        .correct_index = 2,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What is point of view in a story?",
        .options = {"Where story happens", "Who tells the story", "When story happens", "Why story happens"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "Which is correct punctuation?",
        .options = {"whats your name", "What's your name?", "Whats your name.", "what's your name"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What is a synonym for 'happy'?",
        .options = {"Sad", "Angry", "Joyful", "Tired"},
        .correct_index = 2,
        .subject = SUBJECT_ELA
    },
    {
        .question = "What does 'summarize' mean?",
        .options = {"Add details", "Give main points briefly", "Copy everything", "Change the meaning"},
        .correct_index = 1,
        .subject = SUBJECT_ELA
    }
};

/* ========== History Questions (Ancient Civilizations, Geography, Early US) ========== */
static const quiz_question_t history_questions[] = {
    {
        .question = "Which river was important to ancient Egypt?",
        .options = {"Amazon", "Nile", "Mississippi", "Yangtze"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What are the seven continents?",
        .options = {"Countries", "Large land masses", "Oceans", "Islands"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "Who were the Pilgrims?",
        .options = {"Native Americans", "English settlers", "Spanish explorers", "French traders"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What is a democracy?",
        .options = {"Rule by one king", "Rule by the people", "Rule by military", "No government"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "Which ancient civilization built the pyramids?",
        .options = {"Romans", "Greeks", "Egyptians", "Chinese"},
        .correct_index = 2,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What ocean is on the east coast of the United States?",
        .options = {"Pacific", "Atlantic", "Indian", "Arctic"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What is the capital of the United States?",
        .options = {"New York", "Los Angeles", "Washington D.C.", "Chicago"},
        .correct_index = 2,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What document starts with 'We the People'?",
        .options = {"Declaration of Independence", "Constitution", "Bill of Rights", "Mayflower Compact"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "Ancient Greece is known for inventing what type of government?",
        .options = {"Monarchy", "Democracy", "Dictatorship", "Empire"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    },
    {
        .question = "What are latitude and longitude used for?",
        .options = {"Measuring time", "Finding locations", "Measuring weight", "Counting people"},
        .correct_index = 1,
        .subject = SUBJECT_HISTORY
    }
};

/* ========== STEM Questions (Engineering Principles, Process Steps) ========== */
static const quiz_question_t stem_questions[] = {
    {
        .question = "What is the first step in the engineering design process?",
        .options = {"Build it", "Identify the problem", "Test it", "Share it"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What does a prototype help you do?",
        .options = {"Skip testing", "Test your design", "Avoid problems", "Finish faster"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "Why do engineers test their designs?",
        .options = {"For fun", "To find problems", "To waste time", "To look busy"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What is coding used for?",
        .options = {"Drawing pictures", "Giving computers instructions", "Writing stories", "Playing music"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What makes a bridge strong?",
        .options = {"Bright colors", "Triangle shapes", "Square shapes", "Heavy materials only"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What is the purpose of brainstorming?",
        .options = {"Pick the first idea", "Generate many ideas", "Avoid thinking", "Copy others"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What does 'iterate' mean in engineering?",
        .options = {"Give up", "Repeat and improve", "Start over completely", "Ask for help"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What is a constraint in engineering?",
        .options = {"A wish", "A limitation to work within", "A dream", "A reward"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "Why is teamwork important in STEM?",
        .options = {"Less work for you", "Different ideas and skills", "More breaks", "Blame others"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    },
    {
        .question = "What is robotics?",
        .options = {"Study of plants", "Building and programming robots", "Study of rocks", "Study of stars"},
        .correct_index = 1,
        .subject = SUBJECT_STEM
    }
};

/* Question indices per subject */
static uint16_t question_indices[SUBJECT_COUNT] = {0};
static uint16_t correct_counts[SUBJECT_COUNT] = {0};
static uint16_t total_counts[SUBJECT_COUNT] = {0};

static const quiz_question_t *get_question_array(subject_t subject, uint16_t *count)
{
    switch (subject) {
        case SUBJECT_MATH:
            *count = sizeof(math_questions) / sizeof(math_questions[0]);
            return math_questions;
        case SUBJECT_SCIENCE:
            *count = sizeof(science_questions) / sizeof(science_questions[0]);
            return science_questions;
        case SUBJECT_ELA:
            *count = sizeof(ela_questions) / sizeof(ela_questions[0]);
            return ela_questions;
        case SUBJECT_HISTORY:
            *count = sizeof(history_questions) / sizeof(history_questions[0]);
            return history_questions;
        case SUBJECT_STEM:
            *count = sizeof(stem_questions) / sizeof(stem_questions[0]);
            return stem_questions;
        default:
            *count = 0;
            return NULL;
    }
}

void quiz_init(void)
{
    ESP_LOGI(TAG, "Quiz system initialized");
    memset(question_indices, 0, sizeof(question_indices));
    memset(correct_counts, 0, sizeof(correct_counts));
    memset(total_counts, 0, sizeof(total_counts));
}

uint16_t quiz_get_question_count(subject_t subject)
{
    uint16_t count = 0;
    get_question_array(subject, &count);
    return count;
}

const quiz_question_t *quiz_get_current_question(subject_t subject)
{
    if (subject >= SUBJECT_COUNT || subject == SUBJECT_BIBLE) {
        return NULL;
    }

    uint16_t count = 0;
    const quiz_question_t *questions = get_question_array(subject, &count);
    if (questions == NULL || count == 0) {
        return NULL;
    }

    return &questions[question_indices[subject] % count];
}

const quiz_question_t *quiz_get_random_question(subject_t subject)
{
    if (subject >= SUBJECT_COUNT || subject == SUBJECT_BIBLE) {
        return NULL;
    }

    uint16_t count = 0;
    const quiz_question_t *questions = get_question_array(subject, &count);
    if (questions == NULL || count == 0) {
        return NULL;
    }

    uint16_t idx = esp_random() % count;
    question_indices[subject] = idx;
    return &questions[idx];
}

void quiz_next_question(subject_t subject)
{
    if (subject >= SUBJECT_COUNT || subject == SUBJECT_BIBLE) {
        return;
    }

    uint16_t count = quiz_get_question_count(subject);
    if (count > 0) {
        question_indices[subject] = (question_indices[subject] + 1) % count;
    }
}

bool quiz_check_answer(subject_t subject, uint8_t answer_index)
{
    if (subject >= SUBJECT_COUNT || subject == SUBJECT_BIBLE) {
        return false;
    }

    const quiz_question_t *q = quiz_get_current_question(subject);
    if (q == NULL) {
        return false;
    }

    total_counts[subject]++;
    bool correct = (answer_index == q->correct_index);
    if (correct) {
        correct_counts[subject]++;
    }

    return correct;
}

void quiz_get_score(subject_t subject, uint16_t *correct, uint16_t *total)
{
    if (subject >= SUBJECT_COUNT) {
        if (correct) *correct = 0;
        if (total) *total = 0;
        return;
    }

    if (correct) *correct = correct_counts[subject];
    if (total) *total = total_counts[subject];
}

void quiz_reset(subject_t subject)
{
    if (subject >= SUBJECT_COUNT) {
        return;
    }

    question_indices[subject] = 0;
    correct_counts[subject] = 0;
    total_counts[subject] = 0;
}

const char *quiz_get_subject_name(subject_t subject)
{
    static const char *names[] = {
        "Math",
        "Science",
        "ELA",
        "History",
        "STEM",
        "Bible"
    };

    if (subject >= SUBJECT_COUNT) {
        return "Unknown";
    }

    return names[subject];
}
