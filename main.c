/*--------------------------------------------------------------
ENGTECH 2TA4 - Lab 4: Digital Thermometer with Fan Control
Student: Tajvir Bains
Student ID: 400529775
Board: STM32F429I-DISC1
---------------------------------------------------------------*/

#include "stm32f4xx_hal.h"
#include "lcd.h"

/* ---- Peripheral Handles ---- */
ADC_HandleTypeDef hadc1;
TIM_HandleTypeDef htim2;

/* ---- Function Prototypes ---- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);

/* ---- Global Variables ---- */
#define FAN_PWM_CHANNEL TIM_CHANNEL_1

uint32_t adcValue;
float temperature = 0.0;
float setpoint = 25.0;  // Default fan setpoint in °C
char lcdBuffer[16];

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_TIM2_Init();
    LCD_Init();

    HAL_TIM_PWM_Start(&htim2, FAN_PWM_CHANNEL);

    LCD_Clear();
    LCD_Set_Cursor(1, 1);
    LCD_Write_String("2TA4 - Lab 4");
    HAL_Delay(1000);
    LCD_Clear();

    while (1)
    {
        /* ---------- Read Temperature from LM35 ---------- */
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
        adcValue = HAL_ADC_GetValue(&hadc1);

        // Convert ADC value to °C (LM35 = 10 mV/°C, Vref = 3.3V)
        temperature = ((adcValue * 3.3f) / 4095.0f) * 100.0f;

        /* ---------- Button Input for Setpoint ---------- */
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_0) == GPIO_PIN_SET) // Increase
        {
            setpoint += 1.0f;
            HAL_Delay(200); // Debounce delay
        }

        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_1) == GPIO_PIN_SET) // Decrease
        {
            setpoint -= 1.0f;
            HAL_Delay(200); // Debounce delay
        }

        /* ---------- Fan Speed Control (Proportional PWM) ---------- */
        float duty = 0.0f;

        if (temperature > setpoint)
        {
            // Duty cycle increases as temperature exceeds setpoint
            duty = (temperature - setpoint) * 10.0f;
            if (duty > 100.0f) duty = 100.0f;
        }
        else
        {
            duty = 0.0f;
        }

        __HAL_TIM_SET_COMPARE(&htim2, FAN_PWM_CHANNEL, (uint32_t)(duty * (htim2.Init.Period / 100.0f)));

        /* ---------- LCD Display ---------- */
        LCD_Clear();
        LCD_Set_Cursor(1, 1);
        sprintf(lcdBuffer, "Temp: %.1f C", temperature);
        LCD_Write_String(lcdBuffer);

        LCD_Set_Cursor(2, 1);
        sprintf(lcdBuffer, "Set : %.1f C", setpoint);
        LCD_Write_String(lcdBuffer);

        HAL_Delay(500);
    }
}

/* ---------------------- ADC1 Configuration ---------------------- */
static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    HAL_ADC_Init(&hadc1);

    sConfig.Channel = ADC_CHANNEL_0; // LM35 connected to PA0
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

/* ---------------------- PWM (Fan) Configuration ---------------------- */
static void MX_TIM2_Init(void)
{
    TIM_OC_InitTypeDef sConfigOC = {0};

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 84 - 1;   // 1 MHz timer clock
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 1000 - 1;    // 1 kHz PWM frequency
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim2);

    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, FAN_PWM_CHANNEL);
}

/* ---------------------- GPIO Configuration ---------------------- */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    // Push buttons (PC0 = Increase, PC1 = Decrease)
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    // PWM output pin (PA5 = TIM2_CH1)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* ---------------------- Clock Configuration ---------------------- */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}
