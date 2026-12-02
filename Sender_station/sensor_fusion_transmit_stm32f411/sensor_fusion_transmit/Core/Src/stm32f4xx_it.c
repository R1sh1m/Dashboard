/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines for STM32F411CEU6.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "stm32f4xx_it.h"

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
#if DEBUG_CONSOLE_USB_CDC
extern PCD_HandleTypeDef hpcd_USB_OTG_FS;
#else
extern UART_HandleTypeDef huart6;
#endif

void NMI_Handler(void)
{
  while (1) {}
}

void HardFault_Handler(void)
{
  while (1) {}
}

void MemManage_Handler(void)
{
  while (1) {}
}

void BusFault_Handler(void)
{
  while (1) {}
}

void UsageFault_Handler(void)
{
  while (1) {}
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}

void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart1);
}

void USART2_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart2);
}

#if DEBUG_CONSOLE_USB_CDC
void OTG_FS_IRQHandler(void)
{
  HAL_PCD_IRQHandler(&hpcd_USB_OTG_FS);
}
#else
void USART6_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart6);
}
#endif

void EXTI15_10_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(LORA_DIO1_Pin);
}
