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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32f4xx.h"
#include "timebase.h"
#include "i2c.h"
#include "uart.h"
#include "mpu6050.h"
#include "ringbuf.h"
#include "adc.h"
#include "inputs.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define REPORT_PERIOD_MS  1000U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static bool logging_enabled = true;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  /* USER CODE BEGIN 2 */
  RingBuf_t dataBuf;
  TimeBase_Init();
  UART2_init();
  Button_Init();
  UART2_EnableRxInterrupt();
  ADC1_init();
  UART2_WriteString("BOOT OK\r\n");
  I2C_init();
  I2C_Status_t status=MPU6050_init();
  char msg[50];
  if(status!=I2C_OK){
	  snprintf(msg,sizeof(msg),"[Err] MPU6050 initiation Failed \r\n");
	  UART2_WriteString(msg);
  }
  RingBuf_Init(&dataBuf);
  MPU6050_Accel_t accel;
  uint16_t rawData;
  uint32_t lastReport=millis();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	  //inputs (button & UART commands)
	  if(button_event==true){
		  button_event=false;
		  logging_enabled = !logging_enabled ;
		  if(logging_enabled){
			  GPIOC->BSRR = GPIO_BSRR_BS13;
			  snprintf(msg,sizeof(msg),"[LOG] STARTED\r\n");
			  UART2_WriteString(msg);
		  }
		  else{
			  GPIOC->BSRR = GPIO_BSRR_BS13;
			  snprintf(msg,sizeof(msg),"[LOG] PAUSED\r\n");
			  UART2_WriteString(msg);
		  }
	  }

	  if(rx_flag==true){
		  rx_flag=false;
		  uint8_t a=rx_byte;
		  if(a=='S'){
			  logging_enabled=true;
			  GPIOC->BSRR = GPIO_BSRR_BR13;
			  snprintf(msg,sizeof(msg),"[LOG] STARTED\r\n");
			  UART2_WriteString(msg);
		  }
		  else if(a=='P'){
			  logging_enabled=false;
			  GPIOC->BSRR = GPIO_BSRR_BS13;
			  snprintf(msg,sizeof(msg),"[LOG] PAUSED\r\n");
			  UART2_WriteString(msg);
		  }
		  else if(a=='?'){
			  snprintf(msg,sizeof(msg),"Dropped values: %d Overrun count : %d \r\n",dataBuf.dropped,rx_overrun_count);
			  UART2_WriteString(msg);
		  }
		  else{
			  snprintf(msg,sizeof(msg),"[CMD] unknown\r\n");
			  UART2_WriteString(msg);
		  }
	  }
	  /* ---- A. producer ---- */
	  if (logging_enabled){
		  if(sample_flag==true){
			  sample_flag=false;
			  if(MPU6050_ReadAccel(&accel)==I2C_OK){
				  Sample_t s;
				  s.ms=millis();
				  s.x=accel.x;
				  s.y=accel.y;
				  s.z=accel.z;
				  if(ADC1_Read(&rawData)==ADC_OK){
					  s.temp_x10 = ADC_RawToTempX10(rawData);
					  s.temp_ok=true;
				  }
				  else{
					  s.temp_x10 = 0;
					  s.temp_ok = false;
					  snprintf(msg,sizeof(msg),"[Err] Temp read \r\n");
					  UART2_WriteString(msg);
				  }
				  RingBuf_Push(&dataBuf,&s);
			  }
			  else{
				  snprintf(msg,sizeof(msg),"[Err] accel read \r\n");
				  UART2_WriteString(msg);
			  }
		  }
	  }
	  else{
		  sample_flag=false;
	  }
	  /* ---- B. consumer ---- */
	  Sample_t out;
	  if(RingBuf_Pop(&dataBuf,&out)){
		  UART2_WriteString("Ms:");
		  UART2_WriteInt(out.ms);
		  UART2_WriteString(" X:");
		  UART2_WriteSignedInt(out.x);   // Use signed for accel!
		  UART2_WriteString(" Y:");
		  UART2_WriteSignedInt(out.y);
		  UART2_WriteString(" Z:");
		  UART2_WriteSignedInt(out.z);
		  UART2_WriteString(" T:");
		  if(out.temp_ok){
			  int32_t t=out.temp_x10;
			  if(t<0){
				  UART2_WriteString("-");
				  t=-t;
			  }
			  UART2_WriteInt((uint32_t)(t/10));
			  UART2_WriteString(".");
			  UART2_WriteInt((uint32_t)(t%10));
		  }
		  else{
			  UART2_WriteString("--");
		  }
		  UART2_WriteString("\r\n");
	  }
	  /* ---- C. once per second ---- */
	  if(millis()-lastReport>=REPORT_PERIOD_MS){
		  lastReport += REPORT_PERIOD_MS;
		  UART2_WriteString("dropped values: ");
		  UART2_WriteInt(dataBuf.dropped);
		  UART2_WriteString("\r\n");
	  }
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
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
