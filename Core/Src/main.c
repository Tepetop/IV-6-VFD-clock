/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "74hc595.h"
#include "iv6.h"
#include "button_debounce.h"
#include "clock_app.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define APP_BUTTON_DEBOUNCE_MS   30U
#define APP_BUTTON_LONG_PRESS_MS 200U
#define APP_BUTTON_REPEAT_MS     150U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static HC595_t shift_reg;
static IV6_t vfd_display;
static IV6_t *mux_display = NULL;
static ClockApp_t clock_app;
static Button_t btn_set;
static Button_t btn_dec;
static Button_t btn_inc;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void app_bind_buttons(void);
static void app_on_set(void);
static void app_on_increment(void);
static void app_on_decrement(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief Attaches the three front-panel keys to the clock editor.
 */
static void app_bind_buttons(void)
{
  ButtonInitKey(&btn_set, SET_BUTTON_GPIO_Port, SET_BUTTON_Pin,
                APP_BUTTON_DEBOUNCE_MS, APP_BUTTON_LONG_PRESS_MS, APP_BUTTON_REPEAT_MS,
                BUTTON_MODE_POLLING);
  ButtonRegisterPressCallback(&btn_set, app_on_set);

  ButtonInitKey(&btn_inc, INC_BUTTON_GPIO_Port, INC_BUTTON_Pin,
                APP_BUTTON_DEBOUNCE_MS, APP_BUTTON_LONG_PRESS_MS, APP_BUTTON_REPEAT_MS,
                BUTTON_MODE_POLLING);
  ButtonRegisterPressCallback(&btn_inc, app_on_increment);
  ButtonRegisterLongPressCallback(&btn_inc, app_on_increment);
  ButtonRegisterRepeatCallback(&btn_inc, app_on_increment);

  ButtonInitKey(&btn_dec, DEC_BUTTON_GPIO_Port, DEC_BUTTON_Pin,
                APP_BUTTON_DEBOUNCE_MS, APP_BUTTON_LONG_PRESS_MS, APP_BUTTON_REPEAT_MS,
                BUTTON_MODE_POLLING);
  ButtonRegisterPressCallback(&btn_dec, app_on_decrement);
  ButtonRegisterLongPressCallback(&btn_dec, app_on_decrement);
  ButtonRegisterRepeatCallback(&btn_dec, app_on_decrement);
}

/**
 * @brief SET press callback. Enters edit, switches the field, or saves.
 */
static void app_on_set(void)
{
  ClockApp_OnSet(&clock_app);
}

/**
 * @brief Plus-key callback. Steps the edited field up, including key repeat.
 */
static void app_on_increment(void)
{
  ClockApp_OnIncrement(&clock_app);
}

/**
 * @brief Minus-key callback. Steps the edited field down, including key repeat.
 */
static void app_on_decrement(void)
{
  ClockApp_OnDecrement(&clock_app);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  HC595_Init(&shift_reg, SER_GPIO_Port, SER_Pin, SRCLK_Pin, SRCLEAR_Pin, RCLK_Pin, OE_Pin);
  HC595_SetOutputEnable(&shift_reg, true);
  HC595_SetShiftClear(&shift_reg, false);

  IV6_Init(&vfd_display, &shift_reg);
  mux_display = &vfd_display;

  if (ClockApp_Init(&clock_app, &hi2c1, &vfd_display, SQW_IN_GPIO_Port, SQW_IN_Pin) != DS3231_OK) {
    Error_Handler();
  }

  app_bind_buttons();

  if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    ClockApp_Process(&clock_app, HAL_GetTick());
    ButtonTask(&btn_set);
    ButtonTask(&btn_dec);
    ButtonTask(&btn_inc);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
 * @brief Multiplex tick. Refreshes one IV-6 lamp and returns.
 * @param[in] htim Timer that elapsed.
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim == &htim2) {
    IV6_RefreshStep(mux_display);
  }
}

/**
 * @brief Latches the DS3231 1 Hz edge. The time is read later in the main loop.
 * @param[in] gpio_pin Pin that triggered EXTI.
 */
void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
  if (gpio_pin == SQW_IN_Pin) {
    ClockApp_OnSqwEdge(&clock_app);
  }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  HC595_SetOutputEnable(&shift_reg, false);
  HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_SET);
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
