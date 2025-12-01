#include "main.h"
#include "stdio.h"
#include "string.h"
#include "cmsis_os.h"

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
I2C_HandleTypeDef hi2c1;

/* FreeRTOS queue handles */
QueueHandle_t loraTxQueue;
QueueHandle_t loraRxQueue;

/* Task Handles */
osThreadId loraTxTaskHandle;
osThreadId loraRxTaskHandle;
osThreadId lcdTaskHandle;


char cmdQueue[][256] = {
    "AT\r\n",
    "AT+MODE=TEST\r\n",
    "AT+TEST=RFCFG,866,SF12,125,12,15,14,ON,OFF,OFF\r\n",
    "AT+TEST=RXLRPKT\r\n"
};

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

#define I2C_ADDRESS_LCD 0x27 << 1

/* Function Prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);

void LoRaTxTask(void *argument);
void LoRaRxTask(void *argument);
void LCDTask(void *argument);


void TransmitCommand(const char *cmd);
void ProcessReceivedData(char *data);
void UpdateLCD(void);

void lcd_send_cmd(char cmd);
void lcd_send_data(char data);
void lcd_init(void);
void lcd_send_string(char *str);

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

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

    /* Create FreeRTOS queues */
    loraTxQueue = xQueueCreate(10, sizeof(char *));
    loraRxQueue = xQueueCreate(10, sizeof(char[256]));

    /* Create FreeRTOS tasks */
    osThreadDef(loraTxTask, LoRaTxTask, osPriorityAboveNormal, 0, 128);
    loraTxTaskHandle = osThreadCreate(osThread(loraTxTask), NULL);

    osThreadDef(loraRxTask, LoRaRxTask, osPriorityNormal, 0, 128);
    loraRxTaskHandle = osThreadCreate(osThread(loraRxTask), NULL);

    osThreadDef(lcdTask, LCDTask, osPriorityLow, 0, 128);
    lcdTaskHandle = osThreadCreate(osThread(lcdTask), NULL);


    /* Start scheduler */
    osKernelStart();

    while (1)
    {
        // Main loop does nothing, everything is handled in FreeRTOS tasks
    }
}

void LoRaTxTask(void *argument)
{
    for (int i = 0; i < 4; i++)
    {
        TransmitCommand(cmdQueue[i]);
        HAL_Delay(500);  // Allow time for the command to be processed
    }

    /* Transmit AT+TEST=RXLRPKT command in a loop */
    while (1)
    {
        TransmitCommand(cmdQueue[3]);
        HAL_Delay(500);  // Adjust this delay as needed
    }
}

void LoRaRxTask(void *argument)
{
    char receivedData[256];

    while (1)
    {
        /* Wait for data to be received from the LoRa module */
        if (xQueueReceive(loraRxQueue, &receivedData, portMAX_DELAY) == pdPASS)
        {
            ProcessReceivedData(receivedData);
            UpdateLCD();
        }
    }
}

void LCDTask(void *argument)
{
    while (1)
    {
        UpdateLCD();
        osDelay(1000);  // Update the LCD every second
    }
}

void TransmitCommand(const char *cmd)
{
    printf("Transmitting Command: %s", cmd);  // Debug print for command
    HAL_UART_Transmit_IT(&huart1, (uint8_t *)cmd, strlen(cmd));
}

void ProcessReceivedData(char *data)
{
    // Extract payload data
    char *payloadStart = strstr((char *)data, "+TEST: RX \"");
    if (payloadStart)
    {
        payloadStart += strlen("+TEST: RX \"");

        // Extract the payload without quotes
        char extractedData[256];
        char *endQuote = strchr(payloadStart, '\"');
        if (endQuote)
        {
            size_t length = endQuote - payloadStart;
            strncpy(extractedData, payloadStart, length);
            extractedData[length] = '\0';  // Null-terminate the extracted data

            // Convert Hexadecimal to ASCII string
            char asciiString[128];
            size_t i, j;
            for (i = 0, j = 0; i < length; i += 2)
            {
                unsigned int hexValue;
                sscanf(&extractedData[i], "%2x", &hexValue);
                asciiString[j++] = (char)hexValue;
            }
            asciiString[j] = '\0';  // Null-terminate the ASCII string

            // Print only the converted ASCII string
            printf("Last Received Data: %s\n", asciiString);

            // Control relays based on asciiString value
            if (strcmp(asciiString, "sl1-on") == 0)
            {
                HAL_GPIO_WritePin(RELAY1_PORT, RELAY1_PIN, GPIO_PIN_SET);
                relay1_state = 1;
            }
            else if (strcmp(asciiString, "sl1-off") == 0)
            {
                HAL_GPIO_WritePin(RELAY1_PORT, RELAY1_PIN, GPIO_PIN_RESET);
                relay1_state = 0;
            }
            else if (strcmp(asciiString, "sl2-on") == 0)
            {
                HAL_GPIO_WritePin(RELAY2_PORT, RELAY2_PIN, GPIO_PIN_SET);
                relay2_state = 1;
            }
            else if (strcmp(asciiString, "sl2-off") == 0)
            {
                HAL_GPIO_WritePin(RELAY2_PORT, RELAY2_PIN, GPIO_PIN_RESET);
                relay2_state = 0;
            }
            else if (strcmp(asciiString, "sl3-on") == 0)
            {
                HAL_GPIO_WritePin(RELAY3_PORT, RELAY3_PIN, GPIO_PIN_SET);
                relay3_state = 1;
            }
            else if (strcmp(asciiString, "sl3-off") == 0)
            {
                HAL_GPIO_WritePin(RELAY3_PORT, RELAY3_PIN, GPIO_PIN_RESET);
                relay3_state = 0;
            }
            else if (strcmp(asciiString, "sl4-on") == 0)
            {
                HAL_GPIO_WritePin(RELAY4_PORT, RELAY4_PIN, GPIO_PIN_SET);
                relay4_state = 1;
            }
            else if (strcmp(asciiString, "sl4-off") == 0)
            {
                HAL_GPIO_WritePin(RELAY4_PORT, RELAY4_PIN, GPIO_PIN_RESET);
                relay4_state = 0;
            }
        }
    }
}

void UpdateLCD(void)
{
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

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        static char rx_buffer[256];
        static int rx_index = 0;
        uint8_t rx_byte;

        // Read the received byte
        HAL_UART_Receive(&huart1, &rx_byte, 1, HAL_MAX_DELAY);

        // If newline character is received, process the command
        if (rx_byte == '\n')
        {
            rx_buffer[rx_index] = '\0';  // Null-terminate the buffer
            rx_index = 0;

            // Queue the received data for processing
            xQueueSendFromISR(loraRxQueue, &rx_buffer, NULL);
        }
        else
        {
            // Store the received byte in the buffer
            rx_buffer[rx_index++] = rx_byte;
        }

        // Restart the UART reception process
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}

void lcd_send_cmd(char cmd)
{
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (cmd & 0xf0);
    data_l = ((cmd << 4) & 0xf0);
    data_t[0] = data_u | 0x04; //en=1, rs=0
    data_t[1] = data_u;
    data_t[2] = data_l | 0x04; //en=1, rs=0
    data_t[3] = data_l;
    HAL_I2C_Master_Transmit(&hi2c1, I2C_ADDRESS_LCD, (uint8_t *)data_t, 4, 100);
}

void lcd_send_data(char data)
{
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (data & 0xf0);
    data_l = ((data << 4) & 0xf0);
    data_t[0] = data_u | 0x05; //en=1, rs=1
    data_t[1] = data_u | 0x01; //en=0, rs=1
    data_t[2] = data_l | 0x05; //en=1, rs=1
    data_t[3] = data_l | 0x01; //en=0, rs=1
    HAL_I2C_Master_Transmit(&hi2c1, I2C_ADDRESS_LCD, (uint8_t *)data_t, 4, 100);
}

void lcd_init(void)
{
    // 4 bit initialisation
    HAL_Delay(50); // wait for >40ms
    lcd_send_cmd(0x30);
    HAL_Delay(5); // wait for >4.1ms
    lcd_send_cmd(0x30);
    HAL_Delay(1); // wait for >100us
    lcd_send_cmd(0x30);
    HAL_Delay(10);
    lcd_send_cmd(0x20); // 4bit mode
    HAL_Delay(10);

    // dislay initialisation
    lcd_send_cmd(0x28); // Function set --> DL = 0 (4-bit mode), N = 1 (2-line display), F = 0 (5x8 characters)
    HAL_Delay(1);
    lcd_send_cmd(0x08); // Display on/off control --> D = 0, C = 0, B = 0  ---> display off
    HAL_Delay(1);
    lcd_send_cmd(0x01); // clear display
    HAL_Delay(1);
    HAL_Delay(1);
    lcd_send_cmd(0x06); // Entry mode set --> I/D = 1 (increment cursor), S = 0 (no shift)
    HAL_Delay(1);
    lcd_send_cmd(0x0C); // Display on/off control --> D = 1, C = 0, B = 0  ---> display on, cursor off
}

void lcd_send_string(char *str)
{
    while (*str) lcd_send_data(*str++);
}

/* Peripheral Initialization Functions */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOB, RELAY1_PIN | RELAY2_PIN | RELAY3_PIN | RELAY4_PIN, GPIO_PIN_RESET);

    /* Configure GPIO pins for the relay channels */
    GPIO_InitStruct.Pin = RELAY1_PIN | RELAY2_PIN | RELAY3_PIN | RELAY4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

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

    // Start UART receive in interrupt mode
    uint8_t dummy;
    HAL_UART_Receive_IT(&huart1, &dummy, 1);
}

static void MX_I2C1_Init(void)
{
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
}

/* Error Handler */
void Error_Handler(void)
{
    while (1)
    {
        // Stay in loop if error occurs
    }
}

/* System Clock Configuration */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Configure the main PLL */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSIState = RCC_HSI_OFF;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 8;  // Example value
    RCC_OscInitStruct.PLL.PLLN = 336; // Example value
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 7;  // Example value
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /* Configure the SYSCLK, HCLK, PCLK1 and PCLK2 clocks */
    RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                                   RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }
}

