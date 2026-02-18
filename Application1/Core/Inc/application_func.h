/**
 * @file application_func.h
 * @brief Application utility function declarations.
 *
 * Contains function prototypes and version macros used by the application.
 *
 * @author Mehul_Saini
 * @date 2026-02-18
 */

#ifndef INC_APPLICATION_FUNC_H_
#define INC_APPLICATION_FUNC_H_

#include "main.h"
#include "gpio.h"
#include "tim.h"

#include <stdio.h>

/** @brief Application major version number. */
#define VERSION_FIRST 1

/** @brief Application minor version number. */
#define VERSION_LAST 0

/**
 * @brief Starts TIM6 base timer.
 * @retval None
 */
void Start_TIM6(void);

/**
 * @brief Busy-wait delay in microseconds using TIM6.
 * @param micros Delay duration in microseconds.
 * @retval None
 */
void Delay_us(uint16_t micros);

/**
 * @brief Busy-wait delay in milliseconds.
 * @param millis Delay duration in milliseconds.
 * @retval None
 */
void Delay_ms(uint16_t millis);

/**
 * @brief Runs the main application loop.
 * @retval None
 */
void App_Run(void);

#endif /* INC_APPLICATION_FUNC_H_ */
