#include "spi1.h"
#include "stm32f4xx.h"

#define OLED_SCK_PIN  3		// PB3
#define OLED_MOSI_PIN 5		// PB5

void spi1_init(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;		// włączenie zegara dla SPI1

	GPIOB->MODER &= ~((3U << (2 * OLED_SCK_PIN)) | (3U << (2 * OLED_MOSI_PIN)));	// ustawienie trybu alternatywnego dla pinów PB3 i PB5
	GPIOB->MODER |=  ((2U << (2 * OLED_SCK_PIN)) | (2U << (2 * OLED_MOSI_PIN)));	// ustawienie trybu alternatywnego dla pinów PB3 i PB5
	GPIOB->AFR[0] &= ~(0xFU << (4 * OLED_SCK_PIN));	// ustawienie funkcji alternatywnej AF5 (SPI1) dla pinu PB3
	GPIOB->AFR[0] |= (5U << (4 * OLED_SCK_PIN));		// ustawienie funkcji alternatywnej AF5 (SPI1) dla pinu PB3
	GPIOB->AFR[0] &= ~(0xFU << (4 * OLED_MOSI_PIN));	// ustawienie funkcji alternatywnej AF5 (SPI1) dla pinu PB5
	GPIOB->AFR[0] |= (5U << (4 * OLED_MOSI_PIN));		// ustawienie funkcji alternatywnej AF5 (SPI1) dla pinu PB5

	SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_1 | SPI_CR1_SSM | SPI_CR1_SSI;	// master, f/8, SSM, SSI
	SPI1->CR1 |= SPI_CR1_SPE;										// SPE na końcu
}

void spi1_send(uint8_t data) {
    while (!(SPI1->SR & SPI_SR_TXE));		// TXE: bufor pusty
    SPI1->DR = data;						// wysłanie danych do rejestru DR
    while (!(SPI1->SR & SPI_SR_TXE));		// TXE: bajt przeniesiony do rejestru przesuwnego
    while (SPI1->SR & SPI_SR_BSY);		// BSY = 0: transmisja zakończona
}

void spi1_write_fast(const uint8_t *data, uint16_t length) {
	for (uint16_t i = 0; i < length; i++) {
		while (!(SPI1->SR & SPI_SR_TXE));		// TXE: bufor pusty
		SPI1->DR = data[i];					// wysłanie danych do rejestru DR
	}
}

void spi1_dma_enable(void)  { SPI1->CR2 |=  SPI_CR2_TXDMAEN; }
void spi1_dma_disable(void) { SPI1->CR2 &= ~SPI_CR2_TXDMAEN; }
void spi1_wait_idle(void)   { while (!(SPI1->SR & SPI_SR_TXE)); while (SPI1->SR & SPI_SR_BSY); }
