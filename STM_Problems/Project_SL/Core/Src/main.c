#include "main.h"
#include "stdio.h"
#include "string.h"

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

I2C_HandleTypeDef hi2c1;

char cmdQueue[][256] = {
    "AT\r\n",
    "AT+MODE=TEST\r\n",
    "AT+TEST=RFCFG,866,SF12,125,12,15,14,ON,OFF,OFF\r\n",
    "AT+TEST=RXLRPKT\r\n"
};

char rxBuffer[256];
volatile uint16_t rxIndex = 0;
volatile uint8_t relay1_state = 0; // 0 for OFF, 1 for ON
volatile uint8_t relay2_state = 0;
volatile uint8_t relay3_state = 0;
volatile uint8_t relay4_state = 0;

/* Define the GPIO pins for the relay channels */
#define RELAY1_PIN GPIO_PIN_0
#define RELAY1_PORT GPIOB
#define RELAY2_PIN GPIO_PIN_1
#define RELAY2_PORT GPIOB
#define RELAY3_PIN GPIO_PIN_2
#define RELAY3_PORT GPIOB
#define RELAY4_PIN GPIO_PIN_3
#define RELAY4_PORT GPIOB

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart);
void TransmitCommand(uint8_t cmdIndex);
void ReceiveResponse(void);
void lora_config(void);

#define I2C_ADDRESS_LCD 0x27 << 1

void lcd_send_cmd(char cmd);
void lcd_send_data(char data);
void lcd_init(void);
void lcd_send_string(char *str);
void UpdateLCD(void);
/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART2_UART_Init();
    MX_USART1_UART_Init();
    lcd_init();
    HAL_Delay(1000);
    printf("--------Receiving Data through LoRA Module------\r\n");

    lora_config();

    while (1)
    {
        // Main loop does nothing, everything is handled in callbacks
    }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 9600;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // Initialize GPIO pins for relays
    GPIO_InitStruct.Pin = RELAY1_PIN | RELAY2_PIN | RELAY3_PIN | RELAY4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // Set all relays to off initially
    HAL_GPIO_WritePin(RELAY1_PORT, RELAY1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RELAY2_PORT, RELAY2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RELAY3_PORT, RELAY3_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RELAY4_PORT, RELAY4_PIN, GPIO_PIN_RESET);
}

static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}
/* USER CODE BEGIN 4 */

void TransmitCommand(uint8_t cmdIndex) {
    printf("Transmitting Command: %s", cmdQueue[cmdIndex]);  // Debug print for command
    HAL_UART_Transmit_IT(&huart1, (uint8_t *)cmdQueue[cmdIndex], strlen(cmdQueue[cmdIndex]));
}

void ReceiveResponse(void) {
    HAL_UART_Receive_IT(&huart1, (uint8_t *)&rxBuffer[rxIndex], 1);
}

void lora_config()
{
    TransmitCommand(0); // AT command
    HAL_Delay(500);
    ReceiveResponse();

    TransmitCommand(1); // AT+MODE=TEST
    HAL_Delay(500);
    ReceiveResponse();

    TransmitCommand(2); // AT+TEST=RFCFG
    HAL_Delay(500);
    ReceiveResponse();

    TransmitCommand(3); // AT+TEST=RXLRPKT
    HAL_Delay(500);
    ReceiveResponse();
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        if (rxBuffer[rxIndex] == '\n') {
            rxBuffer[rxIndex + 1] = '\0'; // Null-terminate the buffer

            // Extract payload data
            char *payloadStart = strstr((char *)rxBuffer, "+TEST: RX \"");
            if (payloadStart) {
                payloadStart += strlen("+TEST: RX \"");

                // Extract the payload without quotes
                char extractedData[256];
                char *endQuote = strchr(payloadStart, '\"');
                if (endQuote) {
                    size_t length = endQuote - payloadStart;
                    strncpy(extractedData, payloadStart, length);
                    extractedData[length] = '\0'; // Null-terminate the extracted data

                    // Convert Hexadecimal to ASCII string
                    char asciiString[128];
                    size_t i, j;
                    for (i = 0, j = 0; i < length; i += 2) {
                        unsigned int hexValue;
                        sscanf(&extractedData[i], "%2x", &hexValue);
                        asciiString[j++] = (char)hexValue;
                    }
                    asciiString[j] = '\0'; // Null-terminate the ASCII string

                    // Print only the converted ASCII string
                    printf("Last Received Data: %s\n", asciiString);

                    // Control relays based on asciiString value
                    if (strcmp(asciiString, "sl1-on") == 0) {
                        HAL_GPIO_WritePin(RELAY1_PORT, RELAY1_PIN, GPIO_PIN_SET);
                        relay1_state = 1;
                    } else if (strcmp(asciiString, "sl1-off") == 0) {
                        HAL_GPIO_WritePin(RELAY1_PORT, RELAY1_PIN, GPIO_PIN_RESET);
                        relay1_state = 0;
                    } else if (strcmp(asciiString, "sl2-on") == 0) {
                        HAL_GPIO_WritePin(RELAY2_PORT, RELAY2_PIN, GPIO_PIN_SET);
                        relay2_state = 1;
                    } else if (strcmp(asciiString, "sl2-off") == 0) {
                        HAL_GPIO_WritePin(RELAY2_PORT, RELAY2_PIN, GPIO_PIN_RESET);
                        relay2_state = 0;
                    } else if (strcmp(asciiString, "sl3-on") == 0) {
                        HAL_GPIO_WritePin(RELAY3_PORT, RELAY3_PIN, GPIO_PIN_SET);
                        relay3_state = 1;
                    } else if (strcmp(asciiString, "sl3-off") == 0) {
                        HAL_GPIO_WritePin(RELAY3_PORT, RELAY3_PIN, GPIO_PIN_RESET);
                        relay3_state = 0;
                    } else if (strcmp(asciiString, "sl4-on") == 0) {
                        HAL_GPIO_WritePin(RELAY4_PORT, RELAY4_PIN, GPIO_PIN_SET);
                        relay4_state = 1;
                    } else if (strcmp(asciiString, "sl4-off") == 0) {
                        HAL_GPIO_WritePin(RELAY4_PORT, RELAY4_PIN, GPIO_PIN_RESET);
                        relay4_state = 0;
                    }

                    UpdateLCD();
                }
            }

            rxIndex = 0; // Reset buffer index for the next message
        } else {
            rxIndex++;
        }
        ReceiveResponse(); // Continue receiving
    }
}

void UpdateLCD(void) {
    char buffer[32];

    // Set cursor to the first line and print SL1 and SL2 states
    lcd_send_cmd(0x80);  // move cursor to the first line
    snprintf(buffer, sizeof(buffer), "SL1:%s  SL2:%s",
             relay1_state ? " on" : "off",
             relay2_state ? " on" : "off");
    lcd_send_string(buffer);

    // Set cursor to the second line and print SL3 and SL4 states
    lcd_send_cmd(0xC0);  // move cursor to the second line
    snprintf(buffer, sizeof(buffer), "SL3:%s  SL4:%s",
             relay3_state ? " on" : "off",
             relay4_state ? " on" : "off");
    lcd_send_string(buffer);
}

void lcd_send_cmd(char cmd)
{
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (cmd & 0xf0);
    data_l = ((cmd << 4) & 0xf0);
    data_t[0] = data_u | 0x0C;  // en=1, rs=0
    data_t[1] = data_u | 0x08;  // en=0, rs=0
    data_t[2] = data_l | 0x0C;  // en=1, rs=0
    data_t[3] = data_l | 0x08;  // en=0, rs=0
    HAL_I2C_Master_Transmit(&hi2c1, 0x27 << 1, (uint8_t *)data_t, 4, 100);
}
void lcd_send_data(char data)
{
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (data & 0xf0);
    data_l = ((data << 4) & 0xf0);
    data_t[0] = data_u | 0x0D;  // en=1, rs=1
    data_t[1] = data_u | 0x09;  // en=0, rs=1
    data_t[2] = data_l | 0x0D;  // en=1, rs=1
    data_t[3] = data_l | 0x09;  // en=0, rs=1
    HAL_I2C_Master_Transmit(&hi2c1, 0x27 << 1, (uint8_t *)data_t, 4, 100);
}
void lcd_init(void)
{
    lcd_send_cmd(0x02);  // initialize LCD in 4-bit mode
    lcd_send_cmd(0x28);  // 2 line, 5*7 matrix
    lcd_send_cmd(0x0c);  // display on, cursor off
    lcd_send_cmd(0x80);  // force cursor to beginning (1st line)
}

void lcd_send_string(char *str)
{
    while (*str) lcd_send_data(*str++);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    // Implement this function if needed to handle transmission complete interrupt
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

/* USER CODE END 4 */
