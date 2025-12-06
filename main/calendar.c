/**
 * @file calendar.c
 * @brief Calendar module implementation
 */

#include "calendar.h"
#include "lvgl.h"
#include "esp_log.h"
#include <time.h>
#include <string.h>

static const char *TAG = "calendar";

/* Sample events for demonstration */
static const calendar_event_t sample_events[] = {
    { .day = 1, .month = 1, .year = 2025, .type = EVENT_HOLIDAY, .description = "New Year's Day" },
    { .day = 15, .month = 1, .year = 2025, .type = EVENT_TANK, .description = "Clean snake tank" },
    { .day = 20, .month = 1, .year = 2025, .type = EVENT_TEST, .description = "Math test" },
    { .day = 5, .month = 2, .year = 2025, .type = EVENT_TANK, .description = "Feed Slinky" },
    { .day = 14, .month = 2, .year = 2025, .type = EVENT_HOLIDAY, .description = "Valentine's Day" },
    { .day = 28, .month = 2, .year = 2025, .type = EVENT_PROJECT, .description = "Science project due" },
    { .day = 17, .month = 3, .year = 2025, .type = EVENT_HOLIDAY, .description = "St. Patrick's Day" },
    { .day = 1, .month = 4, .year = 2025, .type = EVENT_TANK, .description = "Snake vet checkup" },
    { .day = 20, .month = 4, .year = 2025, .type = EVENT_HOLIDAY, .description = "Easter" },
    { .day = 5, .month = 5, .year = 2025, .type = EVENT_TEST, .description = "History test" },
    { .day = 11, .month = 5, .year = 2025, .type = EVENT_HOLIDAY, .description = "Mother's Day" },
    { .day = 26, .month = 5, .year = 2025, .type = EVENT_HOLIDAY, .description = "Memorial Day" },
    { .day = 15, .month = 6, .year = 2025, .type = EVENT_BIRTHDAY, .description = "Karissa's Birthday!" },
    { .day = 4, .month = 7, .year = 2025, .type = EVENT_HOLIDAY, .description = "Independence Day" },
    { .day = 1, .month = 9, .year = 2025, .type = EVENT_HOLIDAY, .description = "Labor Day" },
    { .day = 3, .month = 9, .year = 2025, .type = EVENT_PROJECT, .description = "First day of school" },
    { .day = 31, .month = 10, .year = 2025, .type = EVENT_HOLIDAY, .description = "Halloween" },
    { .day = 27, .month = 11, .year = 2025, .type = EVENT_HOLIDAY, .description = "Thanksgiving" },
    { .day = 25, .month = 12, .year = 2025, .type = EVENT_HOLIDAY, .description = "Christmas" },
    { .day = 31, .month = 12, .year = 2025, .type = EVENT_HOLIDAY, .description = "New Year's Eve" },
};

static const uint16_t SAMPLE_EVENT_COUNT = sizeof(sample_events) / sizeof(sample_events[0]);

static const char *month_names[] = {
    "", "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

void calendar_init(void)
{
    ESP_LOGI(TAG, "Calendar initialized with %d events", SAMPLE_EVENT_COUNT);
}

uint8_t calendar_get_days_in_month(uint8_t month, uint16_t year)
{
    static const uint8_t days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12) return 0;

    if (month == 2) {
        /* Leap year check */
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        return leap ? 29 : 28;
    }

    return days[month];
}

uint8_t calendar_get_first_day_of_week(uint8_t month, uint16_t year)
{
    /* Zeller's congruence for Gregorian calendar */
    if (month < 3) {
        month += 12;
        year--;
    }

    int q = 1;  /* First day of month */
    int m = month;
    int k = year % 100;
    int j = year / 100;

    int h = (q + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 - 2 * j) % 7;

    /* Convert to Sunday = 0 format */
    int day = ((h + 6) % 7);
    return (uint8_t)day;
}

const char *calendar_get_month_name(uint8_t month)
{
    if (month < 1 || month > 12) {
        return "Unknown";
    }
    return month_names[month];
}

bool calendar_is_today(uint8_t day, uint8_t month, uint16_t year)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    return (t->tm_mday == day &&
            (t->tm_mon + 1) == month &&
            (t->tm_year + 1900) == year);
}

uint8_t calendar_get_events(uint8_t day, uint8_t month, uint16_t year,
                            const calendar_event_t **events, uint8_t max_events)
{
    if (events == NULL || max_events == 0) {
        return 0;
    }

    uint8_t found = 0;

    for (uint16_t i = 0; i < SAMPLE_EVENT_COUNT && found < max_events; i++) {
        if (sample_events[i].day == day &&
            sample_events[i].month == month &&
            sample_events[i].year == year) {
            events[found++] = &sample_events[i];
        }
    }

    return found;
}

const char *calendar_get_event_icon(calendar_event_type_t type)
{
    switch (type) {
        case EVENT_TANK:     return LV_SYMBOL_EYE_OPEN;
        case EVENT_TEST:     return LV_SYMBOL_EDIT;
        case EVENT_PROJECT:  return LV_SYMBOL_SETTINGS;
        case EVENT_BIRTHDAY: return LV_SYMBOL_OK;
        case EVENT_HOLIDAY:  return LV_SYMBOL_HOME;
        default:             return LV_SYMBOL_DUMMY;
    }
}

const char *calendar_get_event_type_name(calendar_event_type_t type)
{
    static const char *names[] = {
        "None",
        "Tank Care",
        "Test",
        "Project",
        "Birthday",
        "Holiday"
    };

    if (type >= EVENT_COUNT) {
        return "Unknown";
    }

    return names[type];
}

void calendar_get_current_date(uint8_t *day, uint8_t *month, uint16_t *year)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    if (day) *day = t->tm_mday;
    if (month) *month = t->tm_mon + 1;
    if (year) *year = t->tm_year + 1900;
}
