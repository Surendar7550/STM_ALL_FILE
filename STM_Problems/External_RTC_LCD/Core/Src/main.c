#include "stm32f4xx_hal.h"
#include "stdio.h"

// I2C and GPIO handles
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart2;
GPIO_InitTypeDef GPIO_InitStruct = {0};

// LCD control pins
#define LCD_RS GPIO_PIN_0
#define LCD_EN GPIO_PIN_1
#define LCD_D4 GPIO_PIN_4
#define LCD_D5 GPIO_PIN_5
#define LCD_D6 GPIO_PIN_6
#define LCD_D7 GPIO_PIN_7
#define LCD_GPIO_PORT GPIOA

// DS1307 I2C address
#define DS1307_ADDRESS (0x68 << 1)

// Function prototypes
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
void DS1307_ReadTime(uint8_t *buffer);
void LCD_Init(void);
void LCD_Command(uint8_t cmd);
void LCD_Data(uint8_t data);
void LCD_String(char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART2_UART_Init();

    uint8_t time[9];  // Array to hold time data: seconds, minutes, hours, day, date, month, year, AM/PM

    // Initialize LCD
    LCD_Init();

    while (1) {
        // Read the current time and date from DS1307
        DS1307_ReadTime(time);

        // Set cursor and display the time
        LCD_SetCursor(0, 0);
        char timeStr[12];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d %cM", time[2], time[1], time[0], time[8]);
        LCD_String(timeStr);

        // Set cursor and display the date
        LCD_SetCursor(1, 0);
        char dateStr[11];
        snprintf(dateStr, sizeof(dateStr), "%02d-%02d-%02d", time[4], time[5], time[6]);
        LCD_String(dateStr);

        HAL_Delay(1000);  // Update every second
    }
}

static void MX_I2C1_Init(void) {
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART2_UART_Init(void) {
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = LCD_RS | LCD_EN | LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LCD_GPIO_PORT, &GPIO_InitStruct);
}

void DS1307_ReadTime(uint8_t *buffer) {
    uint8_t reg = 0x00;  // Start register address
    HAL_I2C_Master_Transmit(&hi2c1, DS1307_ADDRESS, &reg, 1, HAL_MAX_DELAY);
    HAL_I2C_Master_Receive(&hi2c1, DS1307_ADDRESS, buffer, 7, HAL_MAX_DELAY);

    // Convert BCD to binary
    for (int i = 0; i < 7; i++) {
        buffer[i] = ((buffer[i] >> 4) * 10) + (buffer[i] & 0x0F);
    }

    // Convert 24-hour to 12-hour format
    uint8_t hours = buffer[2];
    if (hours > 12) {
        hours -= 12;
    } else if (hours == 0) {
        hours = 12;
    }
    buffer[2] = hours;

    // Determine AM/PM
    buffer[8] = (buffer[2] < 12) ? 'A' : 'P';
    if (buffer[2] == 12) buffer[8] = 'P'; // 12 PM is noon
    if (buffer[2] == 0) buffer[8] = 'A'; // Midnight is 12 AM
}

void LCD_Init(void) {
    HAL_Delay(15);  // Wait for LCD to power up

    LCD_Command(0x03);
    HAL_Delay(5);
    LCD_Command(0x03);
    HAL_Delay(1);
    LCD_Command(0x03);

    LCD_Command(0x02);  // Initialize in 4-bit mode
    LCD_Command(0x28);  // 2 lines, 5x7 matrix
    LCD_Command(0x0C);  // Display on, cursor off
    LCD_Command(0x06);  // Increment cursor
    LCD_Command(0x01);  // Clear display
    HAL_Delay(2);
}

void LCD_Command(uint8_t cmd) {
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_RS, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D4, (cmd >> 4) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D5, (cmd >> 5) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D6, (cmd >> 6) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D7, (cmd >> 7) & 0x01);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D4, cmd & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D5, (cmd >> 1) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D6, (cmd >> 2) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D7, (cmd >> 3) & 0x01);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_RESET);
    HAL_Delay(1);
}

void LCD_Data(uint8_t data) {
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_RS, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D4, (data >> 4) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D5, (data >> 5) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D6, (data >> 6) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D7, (data >> 7) & 0x01);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D4, data & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D5, (data >> 1) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D6, (data >> 2) & 0x01);
    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_D7, (data >> 3) & 0x01);

    HAL_GPIO_WritePin(LCD_GPIO_PORT, LCD_EN, GPIO_PIN_RESET);
    HAL_Delay(1);
}

void LCD_String(char *str) {
    while (*str) {
        LCD_Data(*str++);
    }
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t address;

    switch (row) {
        case 0:
            address = 0x00 + col;
            break;
        case 1:
            address = 0x40 + col;
            break;
        case 2:
            address = 0x14 + col;
            break;
        case 3:
            address = 0x54 + col;
            break;
        default:
            address = 0x00 + col;
            break;
    }

    LCD_Command(0x80 | address);
}

void LCD_Clear(void) {
    LCD_Command(0x01);  // Clear display
    HAL_Delay(2);
}

void SystemClock_Config(void) {
    // System Clock Configuration goes here.
}

void Error_Handler(void) {
    while(1) {
        // Error handling code goes here.
    }
}
