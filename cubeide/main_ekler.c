/* CubeIDE'nin urettigi main.c icine, ayni adli USER CODE bloklarina yapistir.
   Nucleo-64: huart2  |  Blue Pill (USART1): huart2 yerine huart1 yaz */

/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* USER CODE BEGIN 0 */
const uint8_t RAKAM[11][8] = {
  {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 0
  {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 1
  {0x3C,0x66,0x06,0x0C,0x30,0x60,0x7E,0x00}, // 2
  {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 3
  {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, // 4
  {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 5
  {0x3C,0x60,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 6
  {0x7E,0x66,0x0C,0x18,0x18,0x18,0x18,0x00}, // 7
  {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 8
  {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}, // 9
  {0x4E,0xD1,0x51,0x51,0x51,0x51,0xEE,0x00}  // 10
};

static void gonder(uint8_t adres, uint8_t veri) {
  uint16_t paket = (adres << 8) | veri;
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);   // CS
  for (int i = 15; i >= 0; i--) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, (paket >> i) & 1 ? GPIO_PIN_SET : GPIO_PIN_RESET); // DIN
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);   // CLK
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
  }
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

static void goster(int n) {
  for (int i = 0; i < 8; i++) gonder(i + 1, RAKAM[n][i]);
}
/* USER CODE END 0 */

/* USER CODE BEGIN 2 */
  gonder(0x0F, 0);
  gonder(0x0C, 1);
  gonder(0x0B, 7);
  gonder(0x09, 0);
  gonder(0x0A, 3);
  goster(0);

  char satir[16], cevap[16], c;
  int uzunluk = 0;
/* USER CODE END 2 */

/* USER CODE BEGIN 3 */
    if (HAL_UART_Receive(&huart2, (uint8_t *)&c, 1, HAL_MAX_DELAY) == HAL_OK) {
      if (c == '\n') {
        satir[uzunluk] = '\0';
        int n = atoi(satir);
        if (uzunluk > 0 && n >= 0 && n <= 10) {
          goster(n);
          int boy = sprintf(cevap, "OK %d\r\n", n);
          HAL_UART_Transmit(&huart2, (uint8_t *)cevap, boy, 100);
        }
        uzunluk = 0;
      } else if (uzunluk < 15) {
        satir[uzunluk++] = c;
      }
    }
/* USER CODE END 3 */
