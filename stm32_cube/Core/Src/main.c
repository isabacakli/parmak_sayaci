#include "main.h"

void SystemClock_Config(void);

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

static void bekle(void) {
  for (volatile int i = 0; i < 50; i++) {}
}

static void pin(uint16_t p, int deger) {
  HAL_GPIO_WritePin(GPIOA, p, deger ? GPIO_PIN_SET : GPIO_PIN_RESET);
  bekle();  // sinyalin oturmasi icin
}

static void gonder(uint8_t adres, uint8_t veri) {
  uint16_t paket = (adres << 8) | veri;
  pin(GPIO_PIN_4, 0);                         // CS
  for (int i = 15; i >= 0; i--) {
    pin(GPIO_PIN_7, (paket >> i) & 1);        // DIN
    pin(GPIO_PIN_5, 1);                       // CLK
    pin(GPIO_PIN_5, 0);
  }
  pin(GPIO_PIN_4, 1);
}

static void goster(int n) {
  for (int i = 0; i < 8; i++) gonder(i + 1, RAKAM[n][i]);
}

static void pin_ayarla(void) {
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();

  g.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_7;      // CS, CLK, DIN
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &g);

  g.Pin = GPIO_PIN_2 | GPIO_PIN_3;                   // USART2 TX, RX
  g.Mode = GPIO_MODE_AF_PP;
  g.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &g);

  __HAL_RCC_USART2_CLK_ENABLE();
  USART2->BRR = (HAL_RCC_GetPCLK1Freq() + 57600) / 115200;
  USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

static char oku(void) {
  while (!(USART2->SR & USART_SR_RXNE)) {}
  return (char)USART2->DR;
}

static void yaz(char c) {
  while (!(USART2->SR & USART_SR_TXE)) {}
  USART2->DR = c;
}

int main(void) {
  HAL_Init();
  SystemClock_Config();
  pin_ayarla();
  pin(GPIO_PIN_4, 1);
  HAL_Delay(200);   // matrisin acilmasini bekle

  gonder(0x0F, 0);  // test modunu kapali tut
  gonder(0x0F, 0);
  gonder(0x0C, 1);  // ekran acik
  gonder(0x0B, 7);  // 8 satir
  gonder(0x09, 0);  // kod cozme yok
  gonder(0x0A, 3);  // parlaklik
  for (int i = 1; i <= 8; i++) gonder(i, 0x00);
  goster(0);

  char satir[16];
  int uzunluk = 0;

  while (1) {
    char c = oku();
    if (c == '\n') {
      satir[uzunluk] = '\0';
      int n = 0;
      for (int i = 0; satir[i] >= '0' && satir[i] <= '9'; i++) n = n * 10 + satir[i] - '0';
      if (uzunluk > 0 && n <= 10) {
        goster(n);
        yaz('O'); yaz('K'); yaz('\r'); yaz('\n');
      }
      uzunluk = 0;
    } else if (uzunluk < 15) {
      satir[uzunluk++] = c;
    }
  }
}

void SystemClock_Config(void) {
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  osc.HSIState = RCC_HSI_ON;
  osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  osc.PLL.PLLM = 16;
  osc.PLL.PLLN = 336;
  osc.PLL.PLLP = RCC_PLLP_DIV4;
  osc.PLL.PLLQ = 2;
  osc.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV2;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}

void Error_Handler(void) {
  __disable_irq();
  while (1) {}
}
