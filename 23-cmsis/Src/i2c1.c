#include "i2c1.h"
#include "timebase.h"
#include "stm32f4xx.h"

#define I2C_TIMEOUT_MS 10
#define I2C1_SCL_PIN 8	// PB8
#define I2C1_SDA_PIN 9	// PB9

void i2c1_init(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN; 								// włączenie zegara dla I2C1

	GPIOB->MODER &= ~((3U << (2 * I2C1_SCL_PIN)) | (3U << (2 * I2C1_SDA_PIN))); 	// ustawienie trybu alternatywnego dla pinów PB8 i PB9
	GPIOB->MODER |=  ((2U << (2 * I2C1_SCL_PIN)) | (2U << (2 * I2C1_SDA_PIN)));
	GPIOB->AFR[1] &= ~(0xFU << (4 * (I2C1_SCL_PIN - 8)));
	GPIOB->AFR[1] |= (4U << (4 * (I2C1_SCL_PIN - 8))); 							// ustawienie funkcji alternatywnej AF4 (I2C1) dla pinu PB8
	GPIOB->AFR[1] &= ~(0xFU << (4 * (I2C1_SDA_PIN - 8)));
	GPIOB->AFR[1] |= (4U << (4 * (I2C1_SDA_PIN - 8))); 							// ustawienie funkcji alternatywnej AF4 (I2C1) dla pinu PB9
	GPIOB->OTYPER |= (1U << I2C1_SCL_PIN) | (1U << I2C1_SDA_PIN); 				// ustawienie typu wyjścia na open-drain dla pinów PB8 i PB9

	I2C1->CR2 = 16; 											// ustawienie częstotliwości zegara na 16 MHz
	I2C1->CCR = 80;											// ustawienie współczynnika podziału na 80, co daje prędkość transmisji 100 kHz
	I2C1->TRISE = 17;										// ustawienie maksymalnego czasu narastania na 1000 ns
	I2C1->CR1 |= I2C_CR1_PE;									// włączenie modułu I2C
}

static int wait_flag(volatile uint32_t *reg, uint32_t mask, uint32_t timeout_ms)		// funkcja oczekująca na ustawienie flagi w rejestrze z timeoutem
{
    uint32_t start = ms_ticks;
    while (!(*reg & mask)) {
        if (ms_ticks - start >= timeout_ms) {
            return 0;
        }
    }
    return 1;
}

static int wait_flag_clear(volatile uint32_t *reg, uint32_t mask, uint32_t timeout_ms)	// funkcja oczekująca na wyczyszczenie flagi w rejestrze z timeoutem
{
	uint32_t start = ms_ticks;
	while (*reg & mask) {
		if (ms_ticks - start >= timeout_ms) {
			return 0;
		}
	}
	return 1;
}

int i2c_write_reg(uint8_t dev, uint8_t reg, uint8_t val) {
	if (!wait_flag_clear(&I2C1->SR2, I2C_SR2_BUSY, I2C_TIMEOUT_MS)) return 0;		// czekanie na zakończenie poprzedniej transmisji
	I2C1->CR1 |= I2C_CR1_START;											// generowanie warunku START
	if (!wait_flag(&I2C1->SR1, I2C_SR1_SB, I2C_TIMEOUT_MS)) goto fail;			// czekanie na ustawienie flagi SB
	I2C1->DR = (dev << 1);											// wysłanie adresu urządzenia z bitem R/W = 0 (zapis)
	if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR, I2C_TIMEOUT_MS)) goto fail;			// czekanie na ustawienie flagi ADDR
	(void)I2C1->SR1;													// odczytanie rejestru SR1 w celu wyczyszczenia flagi ADDR
	(void)I2C1->SR2;													// odczytanie rejestru SR2 w celu wyczyszczenia flagi ADDR
	if (!wait_flag(&I2C1->SR1, I2C_SR1_TXE, I2C_TIMEOUT_MS)) goto fail;			// czekanie na ustawienie flagi TXE
	I2C1->DR = reg;													// wysłanie adresu rejestru, do którego chcemy zapisać dane
	if (!wait_flag(&I2C1->SR1, I2C_SR1_TXE, I2C_TIMEOUT_MS)) goto fail;			// czekanie na ustawienie flagi TXE
	I2C1->DR = val;													// wysłanie danych do zapisania w rejestrze
	if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF, I2C_TIMEOUT_MS)) goto fail;			// czekanie na ustawienie flagi BTF

	I2C1->CR1 |= I2C_CR1_STOP;											// generowanie warunku STOP
	return 1;

	fail:															// w przypadku błędu transmisji generowany jest warunek STOP i funkcja zwraca 0
	    I2C1->SR1 &= ~I2C_SR1_AF;
	    I2C1->CR1 |= I2C_CR1_STOP;
	    return 0;
}

int i2c_read_reg(uint8_t dev, uint8_t reg, uint8_t *out) {
	if (!wait_flag_clear(&I2C1->SR2, I2C_SR2_BUSY, I2C_TIMEOUT_MS)) return 0;	// czekanie na zakończenie poprzedniej transmisji
	I2C1->CR1 |= I2C_CR1_START;													// generowanie warunku START
	if (!wait_flag(&I2C1->SR1, I2C_SR1_SB, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi SB
	I2C1->DR = (dev << 1);													// wysłanie adresu urządzenia z bitem R/W = 0 (zapis)
	if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi ADDR
	(void)I2C1->SR1;															// odczytanie rejestru SR1 w celu wyczyszczenia flagi ADDR
	(void)I2C1->SR2;															// odczytanie rejestru SR2 w celu wyczyszczenia flagi ADDR
	if (!wait_flag(&I2C1->SR1, I2C_SR1_TXE, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi TXE
	I2C1->DR = reg;															// wysłanie adresu rejestru, z którego chcemy odczytać dane
	if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi BTF
	I2C1->CR1 |= I2C_CR1_START;													// generowanie warunku START ponownie
	if (!wait_flag(&I2C1->SR1, I2C_SR1_SB, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi SB
	I2C1->DR = (dev << 1) | 1;												// wysłanie adresu urządzenia z bitem R/W = 1 (odczyt)
	if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR, I2C_TIMEOUT_MS)) goto fail;		// czekanie na ustawienie flagi ADDR

	I2C1->CR1 &= ~I2C_CR1_ACK;												// wyłączenie potwierdzenia odbioru
	(void)I2C1->SR1;
	(void)I2C1->SR2;
	I2C1->CR1 |= I2C_CR1_STOP;													// generowanie warunku STOP
	if (!wait_flag(&I2C1->SR1, I2C_SR1_RXNE, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi RXNE

	*out = I2C1->DR;															// odczytanie danych z rejestru DR
	return 1;

	fail:																	// w przypadku błędu transmisji generowany jest warunek STOP i funkcja zwraca 0
	    I2C1->SR1 &= ~I2C_SR1_AF;
	    I2C1->CR1 |= I2C_CR1_STOP;
	    return 0;
}

int i2c_read_burst(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t n){
	if (n < 3) return 0;													// funkcja obsługuje tylko odczyt co najmniej 3 bajtów
	if (!wait_flag_clear(&I2C1->SR2, I2C_SR2_BUSY, I2C_TIMEOUT_MS)) return 0;				// czekanie na zakończenie poprzedeniej transmisji
	I2C1->CR1 |= I2C_CR1_START;													// generowanie warunku START
	if (!wait_flag(&I2C1->SR1, I2C_SR1_SB, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi SB
	I2C1->DR = (dev << 1);													// wysłanie adresu urządzenia z bitem R/W = 0 (zapis)
	if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi ADDR
	(void)I2C1->SR1;															// odczytanie rejestru SR1 w celu wyczyszczenia flagi ADDR
	(void)I2C1->SR2;															// odczytanie rejestru SR2 w celu wyczyszczenia flagi ADDR
	if (!wait_flag(&I2C1->SR1, I2C_SR1_TXE, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi TXE
	I2C1->DR = reg;															// wysłanie adresu rejestru, z którego chcemy odczytać dane
	if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi BTF

	I2C1->CR1 |= I2C_CR1_ACK;													// włącznie potwierdzenia odbioru
	I2C1->CR1 |= I2C_CR1_START;													// generowanie warunku START ponownie
	if (!wait_flag(&I2C1->SR1, I2C_SR1_SB, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi SB
	I2C1->DR = (dev << 1) | 1;												// wysłanie adresu urządzenia z bitem R/W = 1 (odczyt)
	if (!wait_flag(&I2C1->SR1, I2C_SR1_ADDR, I2C_TIMEOUT_MS)) goto fail;					// czekanie na ustawienie flagi ADDR
	(void)I2C1->SR1;
	(void)I2C1->SR2;
	for (uint8_t i=0; i < n - 3; i++) {
		if (!wait_flag(&I2C1->SR1, I2C_SR1_RXNE, I2C_TIMEOUT_MS)) goto fail;				// czekanie na ustawienie flagi RXNE
		buf[i] = I2C1->DR;													// odczytanie danych z rejestru DR
	}
	if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF, I2C_TIMEOUT_MS)) goto fail; 					// czekanie na ustawienie flagi BTF
	I2C1->CR1 &= ~I2C_CR1_ACK;												// wyłączenie potwierdzenia odbioru
	buf[n - 3] = I2C1->DR;													// odczytanie danych z rejestru DR
	if (!wait_flag(&I2C1->SR1, I2C_SR1_BTF, I2C_TIMEOUT_MS)) goto fail; 					// czekanie na ustawienie flagi BTF
	I2C1->CR1 |= I2C_CR1_STOP;													// generowanie warunku STOP
	buf[n - 2] = I2C1->DR;													// odczytanie danych z rejestru DR
	buf[n - 1] = I2C1->DR;													// odczytanie danych z rejestru DR
	return 1;

	fail:																	// w przypadku błędu transmisji generowany jest warunek STOP i funkcja zwraca 0
	    I2C1->SR1 &= ~I2C_SR1_AF;
	    I2C1->CR1 |= I2C_CR1_STOP;
	    return 0;
}
