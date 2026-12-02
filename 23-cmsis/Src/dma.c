#include "dma.h"
#include "stm32f4xx.h"

void dma2_init(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN; 								// włączenie zegara dla DMA2
	DMA2_Stream3->FCR = 0; 										// wyczyszczenie rejestru kontrolnego strumienia 3
}

static void dma2_clear_flags(void) {
	DMA2->LIFCR = DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3; // wyczyszczenie flag TCIF3, HTIF3, TEIF3, DMEIF3, FEIF3
}

void dma2_spi1_tx_start(const uint8_t *buf, uint16_t len) {
	DMA2_Stream3->CR &= ~DMA_SxCR_EN;
	while (DMA2_Stream3->CR & DMA_SxCR_EN);
	dma2_clear_flags();
	DMA2_Stream3->PAR  = (uint32_t)&SPI1->DR;
	DMA2_Stream3->M0AR = (uint32_t)buf;
	DMA2_Stream3->NDTR = len;
	DMA2_Stream3->CR = DMA_SxCR_CHSEL_0 | DMA_SxCR_CHSEL_1 | DMA_SxCR_PL_1 | DMA_SxCR_MINC | DMA_SxCR_DIR_0;	// CH3, priorytet wysoki, MINC, mem->periph
	DMA2_Stream3->CR |= DMA_SxCR_EN;											// EN
}
void dma2_spi1_tx_wait(void) {
	while (!(DMA2->LISR & DMA_LISR_TCIF3));
	DMA2->LIFCR = DMA_LIFCR_CTCIF3;
}
