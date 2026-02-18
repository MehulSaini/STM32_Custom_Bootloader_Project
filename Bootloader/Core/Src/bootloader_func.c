/**
 * @file bootloader_func.c
 * @brief Bootloader helper function implementations.
 *
 * Contains functions used by the STM32 bootloader such as timer start,
 * boot initialization messages, and jumping to the application.
 *
 * @author Mehul_Saini
 * @date 2026-02-18
 */

#include "bootloader_func.h"

/**
 * @brief Starts TIM6 in interrupt mode.
 *
 * Enables TIM6 base timer with interrupts for bootloader timing operations.
 */
void Start_TIM6(void){
	  HAL_TIM_Base_Start_IT(&htim6);
}

/**
 * @brief Jumps execution to the user application.
 *
 * Reads the reset handler address from the application vector table located
 * at @ref APP_START, then jumps to it.
 *
 * @note MSP should be set before jumping to application for proper execution.
 */
void Jump_To_App(void){
	printf("Initializing Application...\n");
	void (* AppResetHandler) (void) = (void*) (*(volatile uint32_t*) (APP_START + 4));
	HAL_GPIO_WritePin(Blue_LED_GPIO_Port, Blue_LED_Pin, GPIO_PIN_RESET);
	AppResetHandler();
}

/**
 * @brief Initializes bootloader startup procedure.
 *
 * Prints bootloader initialization messages and version information.
 */
void Initialize_Boot(void){
	printf("Initialized Bootloader...\n");
	printf("Version: %d.%d\n",VERSION_FIRST, VERSION_LAST);
	printf("Press user button within 10s to start uploading new application\n");
}

/**
 * @brief Handles user button interrupt and starts firmware upload procedure.
 *
 * If the current upload flag is @ref FLAG_INITIAL, this function sets it to
 * @ref FLAG_SET, enables the LED indication, and stops TIM6 timeout interrupt.
 *
 * @param upflag Pointer to upload flag variable.
 *
 * @retval None
 */
void User_Button_Interrupt_Handler(upload_flag *upflag){
	if( *upflag == FLAG_INITIAL ){
		*upflag = FLAG_SET;
		printf("Downloading Application..\n");
		HAL_GPIO_WritePin(Blue_LED_GPIO_Port, Blue_LED_Pin, GPIO_PIN_SET);
		HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
		HAL_TIM_Base_Stop_IT(&htim6);
	}
}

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
void Timer_Update_Interrupt_Handler(upload_flag *upflag, int *upwin){
	if( *upflag == FLAG_INITIAL || *upwin >= WINDOW_EXPIRED_TIME ){
		HAL_GPIO_TogglePin(Blue_LED_GPIO_Port, Blue_LED_Pin);
		if( *upwin < WINDOW_EXPIRED_TIME ){
			*upwin += 1;
			printf("%d seconds left\n", WINDOW_EXPIRED_TIME - *upwin);
		}
		else{
			*upflag = FLAG_EXPIRED;
		}
	}
}

/**
 * @brief Performs post-upload actions based on upload flag state.
 *
 * If upload flag is @ref FLAG_SET, this function triggers OTA firmware download
 * and flashing. On success or failure, it jumps to the application.
 *
 * If upload flag is @ref FLAG_EXPIRED, it directly jumps to the existing
 * application.
 *
 * @param upflag Pointer to upload flag variable.
 *
 * @retval None
 */
void Post_Application_Upload(upload_flag *upflag){
	if(*upflag == FLAG_SET){
		OTA_EX_ ok = Ota_Download_And_Flash();
		if(ok == OTA_EX_OK){
			printf("Update successful :)\n");
			printf("Loading new Application..\n");
			Jump_To_App();
		}
		else{
			printf("Update Failed :(\n");
			printf("Loading previous Application..\n");
			Jump_To_App();
		}
	}
	else if(*upflag == FLAG_EXPIRED){
		printf("Loading Application..\n");
		Jump_To_App();
	}
}
