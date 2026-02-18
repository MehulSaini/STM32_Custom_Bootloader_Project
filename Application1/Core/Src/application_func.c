/**
 * @file application_func.c
 * @brief Application utility functions (TIM6 delay + main run loop).
 *
 * Provides TIM6 start, microsecond/millisecond delay helpers, and the main
 * application run function.
 *
 * @author Mehul_Saini
 * @date 2026-02-18
 */

#include "application_func.h"

/**
 * @brief Starts TIM6 base timer.
 *
 * @retval None
 */
void Start_TIM6(void){
	  HAL_TIM_Base_Start(&htim6);
}

/**
 * @brief Busy-wait delay in microseconds using TIM6 counter.
 *
 * @param micros Delay duration in microseconds.
 *
 * @retval None
 */
void Delay_us(uint16_t micros){
	TIM6->CNT = 0x0000;
	while(TIM6->CNT < micros);
}

/**
 * @brief Busy-wait delay in milliseconds.
 *
 * Uses @ref Delay_us in a loop (1000 us per iteration).
 *
 * @param millis Delay duration in milliseconds.
 *
 * @retval None
 */
void Delay_ms(uint16_t millis){
	int count = 0;
	while(count < millis){
		Delay_us(1000);
		count++;
	}
}

/**
 * @brief Runs the main application loop.
 *
 * Prints application start/version info and blinks the green LED forever.
 *
 * @retval None
 */
void App_Run(void){
	printf("Application has started!\n");
	printf("Version: %d.%d\n", VERSION_FIRST, VERSION_LAST);
	while(1){
		HAL_GPIO_TogglePin(Green_LED_GPIO_Port, Green_LED_Pin);
		Delay_ms(1000);
	}
}
