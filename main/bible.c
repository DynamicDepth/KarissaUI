/**
 * @file bible.c
 * @brief KJV Bible verse module implementation
 * All verses are from the King James Version (Public Domain)
 */

#include "bible.h"
#include "esp_log.h"
#include "esp_random.h"

static const char *TAG = "bible";

/* ========== KJV Bible Verses Database ========== */
static const bible_verse_t verses[] = {
    /* LOVE */
    {
        .book = "John",
        .chapter = 3,
        .verse_start = 16,
        .verse_end = 16,
        .text = "For God so loved the world, that he gave his only begotten Son, that whosoever believeth in him should not perish, but have everlasting life.",
        .topic = BIBLE_TOPIC_LOVE
    },
    {
        .book = "1 John",
        .chapter = 4,
        .verse_start = 19,
        .verse_end = 19,
        .text = "We love him, because he first loved us.",
        .topic = BIBLE_TOPIC_LOVE
    },
    {
        .book = "1 Corinthians",
        .chapter = 13,
        .verse_start = 4,
        .verse_end = 4,
        .text = "Charity suffereth long, and is kind; charity envieth not; charity vaunteth not itself, is not puffed up.",
        .topic = BIBLE_TOPIC_LOVE
    },
    {
        .book = "Romans",
        .chapter = 8,
        .verse_start = 38,
        .verse_end = 39,
        .text = "For I am persuaded, that neither death, nor life, nor angels, nor principalities, nor powers, nor things present, nor things to come, Nor height, nor depth, nor any other creature, shall be able to separate us from the love of God.",
        .topic = BIBLE_TOPIC_LOVE
    },
    {
        .book = "1 John",
        .chapter = 4,
        .verse_start = 8,
        .verse_end = 8,
        .text = "He that loveth not knoweth not God; for God is love.",
        .topic = BIBLE_TOPIC_LOVE
    },

    /* WISDOM */
    {
        .book = "Proverbs",
        .chapter = 3,
        .verse_start = 5,
        .verse_end = 6,
        .text = "Trust in the LORD with all thine heart; and lean not unto thine own understanding. In all thy ways acknowledge him, and he shall direct thy paths.",
        .topic = BIBLE_TOPIC_WISDOM
    },
    {
        .book = "James",
        .chapter = 1,
        .verse_start = 5,
        .verse_end = 5,
        .text = "If any of you lack wisdom, let him ask of God, that giveth to all men liberally, and upbraideth not; and it shall be given him.",
        .topic = BIBLE_TOPIC_WISDOM
    },
    {
        .book = "Proverbs",
        .chapter = 9,
        .verse_start = 10,
        .verse_end = 10,
        .text = "The fear of the LORD is the beginning of wisdom: and the knowledge of the holy is understanding.",
        .topic = BIBLE_TOPIC_WISDOM
    },
    {
        .book = "Proverbs",
        .chapter = 4,
        .verse_start = 7,
        .verse_end = 7,
        .text = "Wisdom is the principal thing; therefore get wisdom: and with all thy getting get understanding.",
        .topic = BIBLE_TOPIC_WISDOM
    },
    {
        .book = "Colossians",
        .chapter = 3,
        .verse_start = 16,
        .verse_end = 16,
        .text = "Let the word of Christ dwell in you richly in all wisdom; teaching and admonishing one another in psalms and hymns and spiritual songs.",
        .topic = BIBLE_TOPIC_WISDOM
    },

    /* COURAGE */
    {
        .book = "Joshua",
        .chapter = 1,
        .verse_start = 9,
        .verse_end = 9,
        .text = "Have not I commanded thee? Be strong and of a good courage; be not afraid, neither be thou dismayed: for the LORD thy God is with thee whithersoever thou goest.",
        .topic = BIBLE_TOPIC_COURAGE
    },
    {
        .book = "Deuteronomy",
        .chapter = 31,
        .verse_start = 6,
        .verse_end = 6,
        .text = "Be strong and of a good courage, fear not, nor be afraid of them: for the LORD thy God, he it is that doth go with thee; he will not fail thee, nor forsake thee.",
        .topic = BIBLE_TOPIC_COURAGE
    },
    {
        .book = "Isaiah",
        .chapter = 41,
        .verse_start = 10,
        .verse_end = 10,
        .text = "Fear thou not; for I am with thee: be not dismayed; for I am thy God: I will strengthen thee; yea, I will help thee.",
        .topic = BIBLE_TOPIC_COURAGE
    },
    {
        .book = "Psalm",
        .chapter = 27,
        .verse_start = 1,
        .verse_end = 1,
        .text = "The LORD is my light and my salvation; whom shall I fear? the LORD is the strength of my life; of whom shall I be afraid?",
        .topic = BIBLE_TOPIC_COURAGE
    },
    {
        .book = "2 Timothy",
        .chapter = 1,
        .verse_start = 7,
        .verse_end = 7,
        .text = "For God hath not given us the spirit of fear; but of power, and of love, and of a sound mind.",
        .topic = BIBLE_TOPIC_COURAGE
    },

    /* KINDNESS */
    {
        .book = "Ephesians",
        .chapter = 4,
        .verse_start = 32,
        .verse_end = 32,
        .text = "And be ye kind one to another, tenderhearted, forgiving one another, even as God for Christ's sake hath forgiven you.",
        .topic = BIBLE_TOPIC_KINDNESS
    },
    {
        .book = "Proverbs",
        .chapter = 11,
        .verse_start = 17,
        .verse_end = 17,
        .text = "The merciful man doeth good to his own soul: but he that is cruel troubleth his own flesh.",
        .topic = BIBLE_TOPIC_KINDNESS
    },
    {
        .book = "Colossians",
        .chapter = 3,
        .verse_start = 12,
        .verse_end = 12,
        .text = "Put on therefore, as the elect of God, holy and beloved, bowels of mercies, kindness, humbleness of mind, meekness, longsuffering.",
        .topic = BIBLE_TOPIC_KINDNESS
    },
    {
        .book = "Galatians",
        .chapter = 5,
        .verse_start = 22,
        .verse_end = 23,
        .text = "But the fruit of the Spirit is love, joy, peace, longsuffering, gentleness, goodness, faith, Meekness, temperance: against such there is no law.",
        .topic = BIBLE_TOPIC_KINDNESS
    },
    {
        .book = "Luke",
        .chapter = 6,
        .verse_start = 31,
        .verse_end = 31,
        .text = "And as ye would that men should do to you, do ye also to them likewise.",
        .topic = BIBLE_TOPIC_KINDNESS
    },

    /* FAITH */
    {
        .book = "Hebrews",
        .chapter = 11,
        .verse_start = 1,
        .verse_end = 1,
        .text = "Now faith is the substance of things hoped for, the evidence of things not seen.",
        .topic = BIBLE_TOPIC_FAITH
    },
    {
        .book = "Romans",
        .chapter = 10,
        .verse_start = 17,
        .verse_end = 17,
        .text = "So then faith cometh by hearing, and hearing by the word of God.",
        .topic = BIBLE_TOPIC_FAITH
    },
    {
        .book = "Matthew",
        .chapter = 17,
        .verse_start = 20,
        .verse_end = 20,
        .text = "If ye have faith as a grain of mustard seed, ye shall say unto this mountain, Remove hence to yonder place; and it shall remove; and nothing shall be impossible unto you.",
        .topic = BIBLE_TOPIC_FAITH
    },
    {
        .book = "Mark",
        .chapter = 11,
        .verse_start = 22,
        .verse_end = 22,
        .text = "And Jesus answering saith unto them, Have faith in God.",
        .topic = BIBLE_TOPIC_FAITH
    },
    {
        .book = "James",
        .chapter = 2,
        .verse_start = 17,
        .verse_end = 17,
        .text = "Even so faith, if it hath not works, is dead, being alone.",
        .topic = BIBLE_TOPIC_FAITH
    },

    /* HOPE */
    {
        .book = "Jeremiah",
        .chapter = 29,
        .verse_start = 11,
        .verse_end = 11,
        .text = "For I know the thoughts that I think toward you, saith the LORD, thoughts of peace, and not of evil, to give you an expected end.",
        .topic = BIBLE_TOPIC_HOPE
    },
    {
        .book = "Romans",
        .chapter = 15,
        .verse_start = 13,
        .verse_end = 13,
        .text = "Now the God of hope fill you with all joy and peace in believing, that ye may abound in hope, through the power of the Holy Ghost.",
        .topic = BIBLE_TOPIC_HOPE
    },
    {
        .book = "Psalm",
        .chapter = 31,
        .verse_start = 24,
        .verse_end = 24,
        .text = "Be of good courage, and he shall strengthen your heart, all ye that hope in the LORD.",
        .topic = BIBLE_TOPIC_HOPE
    },
    {
        .book = "Romans",
        .chapter = 8,
        .verse_start = 28,
        .verse_end = 28,
        .text = "And we know that all things work together for good to them that love God, to them who are the called according to his purpose.",
        .topic = BIBLE_TOPIC_HOPE
    },
    {
        .book = "Lamentations",
        .chapter = 3,
        .verse_start = 22,
        .verse_end = 23,
        .text = "It is of the LORD's mercies that we are not consumed, because his compassions fail not. They are new every morning: great is thy faithfulness.",
        .topic = BIBLE_TOPIC_HOPE
    }
};

static const uint16_t VERSE_COUNT = sizeof(verses) / sizeof(verses[0]);

static bible_topic_t current_filter = BIBLE_TOPIC_ALL;
static uint16_t current_index = 0;

void bible_init(void)
{
    ESP_LOGI(TAG, "Bible module initialized with %d verses", VERSE_COUNT);
    current_filter = BIBLE_TOPIC_ALL;
    current_index = 0;
}

uint16_t bible_get_verse_count(void)
{
    return VERSE_COUNT;
}

uint16_t bible_get_topic_verse_count(bible_topic_t topic)
{
    if (topic == BIBLE_TOPIC_ALL) {
        return VERSE_COUNT;
    }

    uint16_t count = 0;
    for (uint16_t i = 0; i < VERSE_COUNT; i++) {
        if (verses[i].topic == topic) {
            count++;
        }
    }
    return count;
}

void bible_set_topic_filter(bible_topic_t topic)
{
    if (topic != current_filter) {
        current_filter = topic;
        current_index = 0;
        ESP_LOGI(TAG, "Topic filter set to: %s", bible_get_topic_name(topic));
    }
}

bible_topic_t bible_get_topic_filter(void)
{
    return current_filter;
}

const bible_verse_t *bible_get_current_verse(void)
{
    if (current_filter == BIBLE_TOPIC_ALL) {
        if (current_index < VERSE_COUNT) {
            return &verses[current_index];
        }
        return &verses[0];
    }

    /* Find verse matching filter */
    uint16_t match_count = 0;
    for (uint16_t i = 0; i < VERSE_COUNT; i++) {
        if (verses[i].topic == current_filter) {
            if (match_count == current_index) {
                return &verses[i];
            }
            match_count++;
        }
    }

    /* Wrap around */
    current_index = 0;
    for (uint16_t i = 0; i < VERSE_COUNT; i++) {
        if (verses[i].topic == current_filter) {
            return &verses[i];
        }
    }

    return &verses[0];
}

void bible_next_verse(void)
{
    uint16_t max_count = bible_get_topic_verse_count(current_filter);
    if (max_count > 0) {
        current_index = (current_index + 1) % max_count;
    }
}

void bible_prev_verse(void)
{
    uint16_t max_count = bible_get_topic_verse_count(current_filter);
    if (max_count > 0) {
        if (current_index == 0) {
            current_index = max_count - 1;
        } else {
            current_index--;
        }
    }
}

const bible_verse_t *bible_get_random_verse(void)
{
    if (current_filter == BIBLE_TOPIC_ALL) {
        current_index = esp_random() % VERSE_COUNT;
        return &verses[current_index];
    }

    uint16_t count = bible_get_topic_verse_count(current_filter);
    if (count == 0) {
        return &verses[0];
    }

    uint16_t target = esp_random() % count;
    uint16_t match_count = 0;

    for (uint16_t i = 0; i < VERSE_COUNT; i++) {
        if (verses[i].topic == current_filter) {
            if (match_count == target) {
                current_index = match_count;
                return &verses[i];
            }
            match_count++;
        }
    }

    return &verses[0];
}

const bible_verse_t *bible_get_verse_by_index(uint16_t index)
{
    if (index >= VERSE_COUNT) {
        return NULL;
    }
    return &verses[index];
}

const char *bible_get_topic_name(bible_topic_t topic)
{
    static const char *names[] = {
        "All Topics",
        "Love",
        "Wisdom",
        "Courage",
        "Kindness",
        "Faith",
        "Hope"
    };

    if (topic >= BIBLE_TOPIC_COUNT) {
        return "Unknown";
    }

    return names[topic];
}
