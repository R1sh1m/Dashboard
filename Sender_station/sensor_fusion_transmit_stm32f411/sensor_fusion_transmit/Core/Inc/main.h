/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file (STM32F411CEU6 WeAct Black Pill V2.0)
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
#include "app_config.h"

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* Exported peripheral handles -----------------------------------------------*/
extern I2C_HandleTypeDef hi2c1;
extern SPI_HandleTypeDef hspi1;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
#if !DEBUG_CONSOLE_USB_CDC
extern UART_HandleTypeDef huart6;
#endif

/* WeAct Black Pill V2.0 Onboard LED (Active Low) & Key Button */
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define KEY_Pin GPIO_PIN_0
#define KEY_GPIO_Port GPIOA

/* LoRa SX1262 pin definitions for STM32F411CEU6 WeAct Black Pill V2.0 */
#define LORA_NSS_Pin GPIO_PIN_4
#define LORA_NSS_GPIO_Port GPIOA
#define LORA_NRST_Pin GPIO_PIN_0
#define LORA_NRST_GPIO_Port GPIOB
#define LORA_BUSY_Pin GPIO_PIN_1
#define LORA_BUSY_GPIO_Port GPIOB
#define LORA_DIO1_Pin GPIO_PIN_10
#define LORA_DIO1_GPIO_Port GPIOB
#define LORA_RXEN_Pin GPIO_PIN_12
#define LORA_RXEN_GPIO_Port GPIOB
#define LORA_TXEN_Pin GPIO_PIN_13
#define LORA_TXEN_GPIO_Port GPIOB

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
