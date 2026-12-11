/**
 * @file clock_app.c
 * @brief HH:MM clock application.
 * @details The multiplex ISR never calls into this file. I2C runs only from
 *          ClockApp_Init, ClockApp_Process, and ClockApp_OnSet.
 */

#include "clock_app.h"

/* ==========================================================================
 * PRIVATE CONSTANTS
 * ======================================================================== */

#define CLOCK_APP_BLINK_PERIOD_MS 500U
#define CLOCK_APP_DIGIT_BLANK     10U
#define CLOCK_APP_HOUR_SPAN       24U
#define CLOCK_APP_MINUTE_SPAN     60U
#define CLOCK_APP_COLON_INDEX     2U

/* ==========================================================================
 * PRIVATE HELPER FUNCTIONS
 * ======================================================================== */

/**
 * @brief Wraps a field by one step inside a half-open range.
 * @param[in] value Current value. Values outside the span still wrap.
 * @param[in] span Number of legal values. Must be greater than 0.
 * @param[in] delta Step, typically 1 or -1.
 * @return Value in the range [0, span).
 */
static uint8_t clock_app_step(uint8_t value, uint8_t span, int8_t delta)
{
  int16_t next = (int16_t)value + (int16_t)delta;

  if (next < 0) {
    next = (int16_t)span - 1;
  } else if (next >= (int16_t)span) {
    next = 0;
  }

  return (uint8_t)next;
}

/**
 * @brief Checks wrap-around of hours and minutes.
 * @retval true The step helper matches the clock ranges.
 * @retval false The step helper is wrong.
 */
static bool clock_app_step_self_check(void)
{
  bool hours_down = (clock_app_step(0U, CLOCK_APP_HOUR_SPAN, -1) == 23U);
  bool hours_up = (clock_app_step(23U, CLOCK_APP_HOUR_SPAN, 1) == 0U);
  bool hours_mid = (clock_app_step(12U, CLOCK_APP_HOUR_SPAN, 1) == 13U);
  bool minutes_up = (clock_app_step(59U, CLOCK_APP_MINUTE_SPAN, 1) == 0U);
  bool minutes_down = (clock_app_step(0U, CLOCK_APP_MINUTE_SPAN, -1) == 59U);

  return (hours_down && hours_up && hours_mid && minutes_up && minutes_down);
}

/**
 * @brief Writes HH:MM into the digit buffer. The colon stays on.
 * @param[in,out] app Clock context. Display pointer must be valid.
 */
static void clock_app_render(ClockApp_t *app)
{
  const DS3231_DateTime *shown = (app->mode == CLOCK_APP_RUN) ? &app->now : &app->edit;
  uint8_t hour_tens = (uint8_t)(shown->hours / 10U);
  uint8_t hour_ones = (uint8_t)(shown->hours % 10U);
  uint8_t minute_tens = (uint8_t)(shown->minutes / 10U);
  uint8_t minute_ones = (uint8_t)(shown->minutes % 10U);

  if ((app->blink_blank != 0U) && (app->mode == CLOCK_APP_EDIT_HOURS)) {
    hour_tens = CLOCK_APP_DIGIT_BLANK;
    hour_ones = CLOCK_APP_DIGIT_BLANK;
  }
  if ((app->blink_blank != 0U) && (app->mode == CLOCK_APP_EDIT_MINUTES)) {
    minute_tens = CLOCK_APP_DIGIT_BLANK;
    minute_ones = CLOCK_APP_DIGIT_BLANK;
  }

  uint8_t digits[IV6_DIGITS_COUNT] = {
    minute_ones,
    minute_tens,
    hour_ones,
    hour_tens
  };

  IV6_SetDigits(app->display, digits);
  IV6_SetDot(app->display, CLOCK_APP_COLON_INDEX, true);
}

/**
 * @brief Steps the selected field and shows the new value immediately.
 * @param[in,out] app Clock context.
 * @param[in] delta +1 or -1.
 */
static void clock_app_adjust(ClockApp_t *app, int8_t delta)
{
  if (app->mode == CLOCK_APP_EDIT_HOURS) {
    app->edit.hours = clock_app_step(app->edit.hours, CLOCK_APP_HOUR_SPAN, delta);
  } else if (app->mode == CLOCK_APP_EDIT_MINUTES) {
    app->edit.minutes = clock_app_step(app->edit.minutes, CLOCK_APP_MINUTE_SPAN, delta);
  } else {
    return;
  }

  app->blink_blank = 0U;
  app->blink_tick = HAL_GetTick();
  clock_app_render(app);
}

/**
 * @brief Copies the live time into the edit buffer and opens the hours field.
 * @param[in,out] app Clock context.
 */
static void clock_app_enter_edit(ClockApp_t *app)
{
  app->edit = app->now;
  app->mode = CLOCK_APP_EDIT_HOURS;
  app->blink_blank = 0U;
  app->blink_tick = HAL_GetTick();
  clock_app_render(app);
}

/**
 * @brief Forces calendar fields into the range accepted by DS3231_SetDateTime.
 * @param[in,out] dt Time about to be written. Hours and minutes are clamped too,
 *                   because the editor is the only way to repair a blank chip.
 */
static void clock_app_sanitize(DS3231_DateTime *dt)
{
  if (dt->hours >= CLOCK_APP_HOUR_SPAN) {
    dt->hours = 0U;
  }
  if (dt->minutes >= CLOCK_APP_MINUTE_SPAN) {
    dt->minutes = 0U;
  }
  if (dt->seconds >= CLOCK_APP_MINUTE_SPAN) {
    dt->seconds = 0U;
  }
  if ((dt->day < 1U) || (dt->day > 7U)) {
    dt->day = 1U;
  }
  if ((dt->date < 1U) || (dt->date > 31U)) {
    dt->date = 1U;
  }
  if ((dt->month < 1U) || (dt->month > 12U)) {
    dt->month = 1U;
  }
  if (dt->year > 99U) {
    dt->year = 0U;
  }
}

/**
 * @brief Stores the edited time with seconds cleared, then returns to run mode.
 * @param[in,out] app Clock context.
 * @note A failed write leaves the editor open so the edited value is not dropped.
 */
static void clock_app_commit(ClockApp_t *app)
{
  app->edit.seconds = 0U;
  app->edit.format = DS3231_FORMAT_24H;
  clock_app_sanitize(&app->edit);

  if (DS3231_SetDateTime(&app->rtc, &app->edit) != DS3231_OK) {
    return;
  }

  app->now = app->edit;
  app->mode = CLOCK_APP_RUN;
  app->blink_blank = 0U;
  clock_app_render(app);
}

/* ==========================================================================
 * PUBLIC API
 * ======================================================================== */

/**
 * @copydoc ClockApp_Init
 */
DS3231_Status ClockApp_Init(ClockApp_t *app, I2C_HandleTypeDef *hi2c, IV6_t *display,
                            GPIO_TypeDef *sqw_port, uint16_t sqw_pin)
{
  DS3231_Status status;

  if ((NULL == app) || (NULL == hi2c) || (NULL == display) || (NULL == sqw_port)) {
    return DS3231_ERR_PARAM;
  }
  if (clock_app_step_self_check() == false) {
    return DS3231_ERR_PARAM;
  }

  app->display = display;
  app->sqw_pending = 0U;
  app->mode = CLOCK_APP_RUN;
  app->blink_tick = 0U;
  app->blink_blank = 0U;

  status = DS3231_Init(&app->rtc, hi2c, sqw_port, sqw_pin, DS3231_I2C_ADDR, DS3231_FORMAT_24H);
  if (status != DS3231_OK) {
    return status;
  }

  status = DS3231_GetDateTime(&app->rtc, &app->now);
  if (status != DS3231_OK) {
    return status;
  }

  status = DS3231_EnableSQW(&app->rtc, DS3231_SQW_1HZ);
  if (status != DS3231_OK) {
    return status;
  }

  clock_app_render(app);
  return DS3231_OK;
}

/**
 * @copydoc ClockApp_OnSqwEdge
 */
void ClockApp_OnSqwEdge(ClockApp_t *app)
{
  if (NULL == app) {
    return;
  }

  app->sqw_pending = 1U;
}

/**
 * @copydoc ClockApp_OnSet
 */
void ClockApp_OnSet(ClockApp_t *app)
{
  if (NULL == app) {
    return;
  }

  if (app->mode == CLOCK_APP_RUN) {
    clock_app_enter_edit(app);
  } else if (app->mode == CLOCK_APP_EDIT_HOURS) {
    app->mode = CLOCK_APP_EDIT_MINUTES;
    app->blink_blank = 0U;
    app->blink_tick = HAL_GetTick();
    clock_app_render(app);
  } else {
    clock_app_commit(app);
  }
}

/**
 * @copydoc ClockApp_OnIncrement
 */
void ClockApp_OnIncrement(ClockApp_t *app)
{
  if (NULL == app) {
    return;
  }

  clock_app_adjust(app, 1);
}

/**
 * @copydoc ClockApp_OnDecrement
 */
void ClockApp_OnDecrement(ClockApp_t *app)
{
  if (NULL == app) {
    return;
  }

  clock_app_adjust(app, -1);
}

/**
 * @copydoc ClockApp_Process
 */
void ClockApp_Process(ClockApp_t *app, uint32_t now_tick)
{
  if (NULL == app) {
    return;
  }

  if (app->sqw_pending != 0U) {
    app->sqw_pending = 0U;
    if (app->mode == CLOCK_APP_RUN) {
      if (DS3231_GetDateTime(&app->rtc, &app->now) == DS3231_OK) {
        clock_app_render(app);
      }
    }
  }

  if (app->mode != CLOCK_APP_RUN) {
    if ((uint32_t)(now_tick - app->blink_tick) >= CLOCK_APP_BLINK_PERIOD_MS) {
      app->blink_tick = now_tick;
      app->blink_blank = (app->blink_blank == 0U) ? 1U : 0U;
      clock_app_render(app);
    }
  }
}
