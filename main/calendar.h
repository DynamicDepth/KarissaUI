/**
 * @file calendar.h
 * @brief Calendar module for Karissa UI
 */

#ifndef CALENDAR_H
#define CALENDAR_H

#include "karissa_types.h"

/**
 * @brief Initialize calendar module
 */
void calendar_init(void);

/**
 * @brief Get number of days in a month
 * @param month Month (1-12)
 * @param year Year
 * @return Number of days
 */
uint8_t calendar_get_days_in_month(uint8_t month, uint16_t year);

/**
 * @brief Get day of week for first day of month
 * @param month Month (1-12)
 * @param year Year
 * @return Day of week (0=Sunday, 6=Saturday)
 */
uint8_t calendar_get_first_day_of_week(uint8_t month, uint16_t year);

/**
 * @brief Get month name
 * @param month Month (1-12)
 * @return Month name string
 */
const char *calendar_get_month_name(uint8_t month);

/**
 * @brief Check if date is today
 * @param day Day
 * @param month Month
 * @param year Year
 * @return true if date is today
 */
bool calendar_is_today(uint8_t day, uint8_t month, uint16_t year);

/**
 * @brief Get events for a specific date
 * @param day Day
 * @param month Month
 * @param year Year
 * @param events Output array for events
 * @param max_events Maximum events to return
 * @return Number of events found
 */
uint8_t calendar_get_events(uint8_t day, uint8_t month, uint16_t year,
                            const calendar_event_t **events, uint8_t max_events);

/**
 * @brief Get event type icon symbol
 * @param type Event type
 * @return LVGL symbol string
 */
const char *calendar_get_event_icon(calendar_event_type_t type);

/**
 * @brief Get event type name
 * @param type Event type
 * @return Event type name string
 */
const char *calendar_get_event_type_name(calendar_event_type_t type);

/**
 * @brief Get current date
 * @param day Output day
 * @param month Output month
 * @param year Output year
 */
void calendar_get_current_date(uint8_t *day, uint8_t *month, uint16_t *year);

#endif /* CALENDAR_H */
