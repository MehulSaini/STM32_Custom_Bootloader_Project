/**
 * @file bootloader_func.h
 * @brief Bootloader utility functions and configuration macros.
 *
 * Contains definitions, macros, enums, and function prototypes used in the
 * STM32 bootloader application.
 *
 * @note Update values mentioned in #define to linker for it to work.
 *
 * @author Mehul_Saini
 * @date 2026-02-18
 */

#ifndef INC_BOOTLOADER_FUNC_H_
#define INC_BOOTLOADER_FUNC_H_

#include "main.h"
#include "stm32f4xx_hal.h"
#include "tim.h"
#include "gpio.h"
#include "usart.h"
#include "ota_update.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>


/** @brief Application start address in Flash memory. */
#define APP_START 	0x08040000

/** @brief Application end address in Flash memory. */
#define APP_END 	0x08080000

/** @brief TIM6 frequency in kHz. */
#define FREQ 		1

/** @brief LED blink delay in milliseconds. */
#define LED_DELAY 	1000

/** @brief Initial time value for timeout window. */
#define WINDOW_INITIAL_TIME 	0

/** @brief Expiry time value for timeout window. */
#define WINDOW_EXPIRED_TIME 	10

/** @brief Version detail 1 */
#define VERSION_FIRST 		1

/** @brief Version detail 2 */
#define VERSION_LAST 		0

/** @brief Upload flag states for firmware transfer. */
typedef enum
{
    FLAG_INITIAL = 0,  ///< Initial state
    FLAG_SET     = 1,  ///< Flag set
    FLAG_EXPIRED = 2   ///< Timeout expired
} upload_flag;

/**
 * @brief Jumps execution to the application firmware.
 *
 * This function sets the MSP and jumps to the reset handler
 * of the user application located at @ref APP_START.
 */
void Jump_To_App(void);

/**
 * @brief Initializes bootloader peripherals and configuration.
 *
 * Sets up required peripherals before starting the boot process.
 */
void Initialize_Boot(void);

/**
 * @brief Starts TIM6 timer for bootloader timing operations.
 */
void Start_TIM6(void);

/**
 * @brief Handles user button interrupt and updates upload flag state.
 *
 * @param upflag Pointer to upload flag variable to be updated.
 *
 * @retval None
 */
void User_Button_Interrupt_Handler(upload_flag *upflag);

/**
 * @brief Handles timer update interrupt and manages upload timeout window.
 *
 * Updates the upload window counter and modifies the upload flag when the
 * timeout expires.
 *
 * @param upflag Pointer to upload flag variable.
 * @param upwin  Pointer to upload window counter variable.
 *
 * @retval None
 */
void Timer_Update_Interrupt_Handler(upload_flag *upflag, int *upwin);

/**
 * @brief Executes actions after upload window decision.
 *
 * If upload is triggered, performs OTA download and flashing.
 * Otherwise, jumps directly to the existing application.
 *
 * @param upflag Pointer to upload flag state.
 *
 * @retval None
 */
void Post_Application_Upload(upload_flag *upflag);

#endif /* INC_BOOTLOADER_FUNC_H_ */
