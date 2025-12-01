#include "main.h"

/* Private function prototypes */
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
void controlRelays(uint8_t input_value);
void setBulbIntensity(uint8_t intensity);

TIM_HandleTypeDef htim3;

int main(void) {
    /* Initialize the HAL Library */
    HAL_Init();

    /* Configure the system clock */
    SystemClock_Config();

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_TIM3_Init();  // Initialize Timer 3

    /* Start PWM for Relay 2 (Bulb Control) */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);  // Start PWM on TIM3 Channel 4

    uint8_t input_value = 0;
    uint8_t intensity = 50;  // Example intensity (50%)

    /* Main loop */
    while (1) {
        /* Example of setting the input_value for testing */
        input_value = 2;  // Set to 1, 2, 3, or 4 for testing

        /* Control relays based on the input_value */
        controlRelays(input_value);

        /* Adjust the bulb intensity */
        setBulbIntensity(intensity);  // Set intensity (0-100%)

        HAL_Delay(1000);  // Delay for 1 second before checking again
    }
}

/* Function to control relays based on input_value */
void controlRelays(uint8_t input_value) {
    switch (input_value) {
        case 1:
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);  // Relay 1 ON
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0);     // Relay 2 OFF
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);  // Other Relays OFF
            break;
        case 2:
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);  // Other Relays OFF
            //setBulbIntensity(intensity);// The intensity will be controlled by setBulbIntensity()
            break;
        case 3:
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);  // Relay 3 ON
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0);     // Relay 2 OFF
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_3, GPIO_PIN_RESET);  // Other Relays OFF
            break;
        case 4:
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);  // Relay 4 ON
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0);     // Relay 2 OFF
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, GPIO_PIN_RESET);  // Other Relays OFF
            break;
        default:
            // Turn off all relays
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0);     // Relay 2 OFF
            break;
    }
}

/* Function to set the bulb intensity */
void setBulbIntensity(uint8_t intensity) {
    // Ensure intensity is between 0 and 100
    if (intensity > 100) {
        intensity = 100;
    }

    // Set PWM duty cycle based on intensity
    uint32_t pulse = (htim3.Init.Period * intensity) / 100;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, pulse);
}

/* Timer 3 Initialization Function */
static void MX_TIM3_Init(void) {
    TIM_OC_InitTypeDef sConfigOC = {0};

    /* Configure Timer */
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 79;  // Adjust prescaler to set the frequency
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 100;  // 100 steps for 0-100% duty cycle
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) {
        Error_Handler();
    }

    /* Configure PWM Channel 4 */
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 50;  // Start with 50% duty cycle
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK) {
        Error_Handler();
    }

    HAL_TIM_MspPostInit(&htim3);
}

/* GPIO Initialization Function */
static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Configure GPIO pin Output Level for LED */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

    /* Configure GPIO pin Output Level for Relays */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);

    /* Initialize GPIO pin for LED (PA5) */
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* Initialize GPIO pins for Relays (PB0 to PB3) */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* Initialize GPIO pin for PWM Relay 2 (PB1) */
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;  // Set to Alternate Function for PWM
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;  // Assign PWM to the pin (TIM3_CH4)
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

/* System Clock Configuration */
void SystemClock_Config(void) {
    // Your system clock configuration code
}

/* Error Handler */
void Error_Handler(void) {
    __disable_irq();
    while (1) {
    }
}
