#ifndef CLOCK_APP_H
#define CLOCK_APP_H

/**
 * @file clock_app.h
 * @brief HH:MM clock application: DS3231 readout and IV-6 field editing.
 * @details Time is taken only from the DS3231. The 1 Hz SQW edge sets a flag;
 *          the main loop reads the chip and writes the digit buffer. SET walks
 *          run -> hours -> minutes -> save. Plus and minus edit a RAM copy.
 */

#include "ds3231.h"
#include "iv6.h"

/**
 * @brief Active clock screen.
 */
typedef enum {
  CLOCK_APP_RUN = 0,          /**< Live time from the DS3231. */
  CLOCK_APP_EDIT_HOURS,       /**< Hours field is being edited. */
  CLOCK_APP_EDIT_MINUTES      /**< Minutes field is being edited. */
} ClockApp_Mode_t;

/**
 * @brief Runtime state of the clock application.
 */
typedef struct {
  DS3231_t rtc;                 /**< Bound DS3231 instance. */
  IV6_t *display;               /**< Digit buffer written by the main loop. */
  DS3231_DateTime now;          /**< Last time read from the chip. */
  DS3231_DateTime edit;         /**< RAM copy used while a field is selected. */
  volatile uint8_t sqw_pending; /**< Set from EXTI, cleared in the main loop. */
  ClockApp_Mode_t mode;         /**< Current screen. */
  uint32_t blink_tick;          /**< Tick of the last edit-field blink edge. */
  uint8_t blink_blank;          /**< 1U blanks the field currently being edited. */
} ClockApp_t;

/**
 * @brief Binds the RTC and display, enables the 1 Hz square wave, and shows the time.
 * @param[in,out] app Clock context. Must not be NULL.
 * @param[in] hi2c Initialized I2C handle used by the DS3231.
 * @param[in,out] display Initialized IV-6 context.
 * @param[in] sqw_port GPIO port of the DS3231 SQW/INT pin.
 * @param[in] sqw_pin GPIO pin mask of the DS3231 SQW/INT pin.
 * @return DS3231_OK when the chip answered and the first time was shown.
 */
DS3231_Status ClockApp_Init(ClockApp_t *app, I2C_HandleTypeDef *hi2c, IV6_t *display,
                            GPIO_TypeDef *sqw_port, uint16_t sqw_pin);

/**
 * @brief Latches a 1 Hz SQW edge. Call only from the EXTI callback.
 * @param[in,out] app Clock context.
 */
void ClockApp_OnSqwEdge(ClockApp_t *app);

/**
 * @brief Handles one short SET press: enter hours, switch to minutes, or save.
 * @param[in,out] app Clock context.
 */
void ClockApp_OnSet(ClockApp_t *app);

/**
 * @brief Increments the field currently being edited. No effect in run mode.
 * @param[in,out] app Clock context.
 */
void ClockApp_OnIncrement(ClockApp_t *app);

/**
 * @brief Decrements the field currently being edited. No effect in run mode.
 * @param[in,out] app Clock context.
 */
void ClockApp_OnDecrement(ClockApp_t *app);

/**
 * @brief Applies a pending SQW readout and blinks the edited field.
 * @param[in,out] app Clock context.
 * @param[in] now_tick Current HAL tick, in milliseconds.
 */
void ClockApp_Process(ClockApp_t *app, uint32_t now_tick);

#endif /* CLOCK_APP_H */
