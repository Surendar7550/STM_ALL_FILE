#include "stm32f4xx_hal.h"
#include <string.h>
#include <stdlib.h>

UART_HandleTypeDef huart2;

void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_USART2_UART_Init(void);
void Error_Handler(void);

void ParseGPSData(char* nmeaSentence);
float ConvertToDegrees(char* coordinate, char* direction);


int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();

    char gpsData[100]; // Buffer to hold GPS data
    while (1)
    {
        // Receive NMEA sentence
        HAL_UART_Receive(&huart2, (uint8_t*)gpsData, 100, HAL_MAX_DELAY);

        // Parse the data
        if (strstr(gpsData, "$GPGGA") != NULL || strstr(gpsData, "$GPRMC") != NULL)
        {
            ParseGPSData(gpsData);
        }

        // Clear the buffer for next data
        memset(gpsData, 0, sizeof(gpsData));
    }
}

void SystemClock_Config(void)
{
    // Configure system clock (implementation-specific)
}

void MX_GPIO_Init(void)
{
    // Initialize GPIOs (if needed)
}

void MX_USART2_UART_Init(void)
{
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 9600; // Match with GPS module's output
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

void ParseGPSData(char* nmeaSentence)
{
    // Example parsing $GPGGA sentence
    // Example sentence: $GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47

    char* token;
    char* lat;
    char* lon;
    char* latDir;
    char* lonDir;

    token = strtok(nmeaSentence, ",");

    // Skip to latitude field (3rd field)
    for (int i = 0; i < 2; i++)
    {
        token = strtok(NULL, ",");
    }
    lat = token;
    latDir = strtok(NULL, ",");

    // Skip to longitude field (5th field)
    lon = strtok(NULL, ",");
    lonDir = strtok(NULL, ",");

    float latitude = ConvertToDegrees(lat, latDir);
    float longitude = ConvertToDegrees(lon, lonDir);

    // Print or use the latitude and longitude values
    printf("Latitude: %f\n", latitude);
    printf("Longitude: %f\n", longitude);
}

float ConvertToDegrees(char* coordinate, char* direction)
{
    float degrees = atof(coordinate) / 100.0f;
    int deg = (int)degrees;
    float min = (degrees - deg) * 100 / 60.0;

    degrees = deg + min;
    if (direction[0] == 'S' || direction[0] == 'W')
    {
        degrees = -degrees;
    }

    return degrees;
}

int _write(int file, char *ptr, int len)
{
  (void)file;
  int DataIdx;

  for (DataIdx = 0; DataIdx < len; DataIdx++)
  {
    //__io_putchar(*ptr++);
    ITM_SendChar(*ptr++);
  }
  return len;
}

void Error_Handler(void)
{
    // Implement error handling here
    while (1);
}
