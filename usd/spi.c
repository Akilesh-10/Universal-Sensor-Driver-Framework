/**
   * @file spi.c
   * @brief SPI driver implementation for STM32F407
   */

  #include "spi.h"
  #include "systick.h"
  #include <stddef.h>
  /* SPI base addresses */
  static SPI_TypeDef* const spi_bases[] = {SPI1, SPI2, SPI3};

  /* SPI clock info */
  #define SPI1_CLK_FREQ  84000000UL  /* On APB2 (84MHz) */
  #define SPI2_CLK_FREQ  42000000UL  /* On APB1 (42MHz) */
  #define SPI3_CLK_FREQ  42000000UL  /* On APB1 (42MHz) */

  static const uint32_t spi_clock_freqs[] = {SPI1_CLK_FREQ, SPI2_CLK_FREQ, SPI3_CLK_FREQ};

  /* Private variables */
  static bool spi_initialized[3] = {false, false, false};
  static bool spi_irq_enabled[3] = {false, false, false};
  static uint32_t spi_timeouts[3];
  static bool spi_master_mode[3];

  /* Private helper functions */
  static bool is_valid_spi(spi_num_t spi)
  {
      return (spi <= SPI_3);
  }

  static SPI_TypeDef* get_spi_reg(spi_num_t spi)
  {
      if (!is_valid_spi(spi)) {
          return NULL;
      }
      return spi_bases[spi];
  }

  static void spi_enable_clock(spi_num_t spi)
  {
      switch(spi) {
          case SPI_1:
              RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
              break;
          case SPI_2:
              RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
              break;
          case SPI_3:
              RCC->APB1ENR |= RCC_APB1ENR_SPI3EN;
              break;
          default:
              break;
      }

      __asm__("nop");
      __asm__("nop");
      __asm__("nop");
  }

  static void spi_disable_clock(spi_num_t spi)
  {
      switch(spi) {
          case SPI_1:
              RCC->APB2ENR &= ~RCC_APB2ENR_SPI1EN;
              break;
          case SPI_2:
              RCC->APB1ENR &= ~RCC_APB1ENR_SPI2EN;
              break;
          case SPI_3:
              RCC->APB1ENR &= ~RCC_APB1ENR_SPI3EN;
              break;
          default:
              break;
      }
  }

  static IRQn_Type get_spi_irqn(spi_num_t spi)
  {
      switch(spi) {
          case SPI_1: return SPI1_IRQn;
          case SPI_2: return SPI2_IRQn;
          case SPI_3: return SPI3_IRQn;
          default:    return (IRQn_Type)0;
      }
  }

  static void spi_configure_pins(spi_num_t spi)
  {
      /* Configure SPI pins for alternate function mode
       * Typical pin assignments:
       * SPI1: PA5 (SCK), PA6 (MISO), PA7 (MOSI), PA4 (NSS) or software CS
       * SPI2: PB13 (SCK), PB14 (MISO), PB15 (MOSI), PB12 (NSS) or software CS
       * SPI3: PC10 (SCK), PC11 (MISO), PC12 (MOSI), PC9 (NSS) or software CS
       */
  }

  static uint32_t get_spi_br_value(spi_clock_div_t div)
  {
      switch(div) {
          case SPI_CLOCK_DIV_2:   return SPI_CR1_BR_0;
          case SPI_CLOCK_DIV_4:   return SPI_CR1_BR_1;
          case SPI_CLOCK_DIV_8:   return SPI_CR1_BR_1 | SPI_CR1_BR_0;
          case SPI_CLOCK_DIV_16:  return SPI_CR1_BR_2;
          case SPI_CLOCK_DIV_32:  return SPI_CR1_BR_2 | SPI_CR1_BR_0;
          case SPI_CLOCK_DIV_64:  return SPI_CR1_BR_2 | SPI_CR1_BR_1;
          case SPI_CLOCK_DIV_128: return SPI_CR1_BR_2 | SPI_CR1_BR_1 | SPI_CR1_BR_0;
          default:                return SPI_CR1_BR_0;
      }
  }

  static spi_result_t spi_wait_for_flag(SPI_TypeDef *spi_reg, uint32_t flag, uint32_t
  timeout_ms)
  {
      uint32_t start_time = systick_get_ms();

      while (!(spi_reg->SR & flag)) {
          if (systick_is_timeout(start_time, timeout_ms)) {
              return SPI_ERROR_TIMEOUT;
          }
      }

      return SPI_OK;
  }

  spi_result_t spi_init(spi_num_t spi, const spi_config_t *config)
  {
      if (!is_valid_spi(spi) || config == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      if (spi_reg == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      spi_enable_clock(spi);
      spi_configure_pins(spi);
      spi_reg->CR1 &= ~SPI_CR1_SPE;

      uint32_t timeout = 1000;
      while ((spi_reg->SR & SPI_SR_BSY) && timeout--) {
          if (timeout == 0) {
              return SPI_ERROR_BUSY;
          }
      }

      if (config->master_mode) {
          spi_reg->CR1 |= SPI_CR1_MSTR;
      } else {
          spi_reg->CR1 &= ~SPI_CR1_MSTR;
      }

      switch (config->mode) {
          case SPI_MODE_0:
              spi_reg->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);
              break;
          case SPI_MODE_1:
              spi_reg->CR1 &= ~SPI_CR1_CPOL;
              spi_reg->CR1 |= SPI_CR1_CPHA;
              break;
          case SPI_MODE_2:
              spi_reg->CR1 |= SPI_CR1_CPOL;
              spi_reg->CR1 &= ~SPI_CR1_CPHA;
              break;
          case SPI_MODE_3:
              spi_reg->CR1 |= SPI_CR1_CPOL | SPI_CR1_CPHA;
              break;
          default:
              break;
      }

      if (config->data_size == SPI_DATA_SIZE_16BIT) {
          spi_reg->CR1 |= SPI_CR1_DFF;
      } else {
          spi_reg->CR1 &= ~SPI_CR1_DFF;
      }

      if (config->bit_order == SPI_BIT_ORDER_LSB_FIRST) {
          spi_reg->CR1 |= SPI_CR1_LSBFIRST;
      } else {
          spi_reg->CR1 &= ~SPI_CR1_LSBFIRST;
      }

      spi_reg->CR1 &= ~(SPI_CR1_BR_2 | SPI_CR1_BR_1 | SPI_CR1_BR_0);
      spi_reg->CR1 |= get_spi_br_value(config->clock_div);

      if (config->master_mode) {
          if (config->enable_nss) {
              spi_reg->CR2 &= ~SPI_CR2_SSOE;
              spi_reg->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;
          } else {
              spi_reg->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;
          }
      }

      spi_reg->CR1 &= ~SPI_CR1_CRCEN;

      spi_master_mode[spi] = config->master_mode;
      spi_timeouts[spi] = 1000;

      if (config->enable_irq) {
          NVIC_SetPriority(get_spi_irqn(spi), 10);
          NVIC_EnableIRQ(get_spi_irqn(spi));
          spi_reg->CR2 |= SPI_CR2_RXNEIE | SPI_CR2_ERRIE;
          spi_irq_enabled[spi] = true;
      }

      spi_reg->CR1 |= SPI_CR1_SPE;
      spi_initialized[spi] = true;

      return SPI_OK;
  }

  spi_result_t spi_deinit(spi_num_t spi)
  {
      if (!is_valid_spi(spi)) {
          return SPI_ERROR_INVALID_PARAM;
      }

      if (!spi_initialized[spi]) {
          return SPI_ERROR_NOT_INITIALIZED;
      }

      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      if (spi_reg == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      spi_reg->CR1 &= ~SPI_CR1_SPE;

      uint32_t timeout = 1000;
      while (spi_reg->SR & SPI_SR_BSY) {
          if (timeout-- == 0) {
              break;
          }
      }

      if (spi_irq_enabled[spi]) {
          NVIC_DisableIRQ(get_spi_irqn(spi));
          spi_irq_enabled[spi] = false;
      }

      spi_reg->CR1 = 0;
      spi_reg->CR2 = 0;
      spi_disable_clock(spi);
      spi_initialized[spi] = false;

      return SPI_OK;
  }

  spi_result_t spi_transmit_byte(spi_num_t spi, uint8_t data, uint32_t timeout_ms)
  {
      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      if (spi_reg == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      spi_result_t result = spi_wait_for_flag(spi_reg, SPI_SR_TXE, timeout_ms);
      if (result != SPI_OK) {
          return result;
      }

      spi_reg->DR = data;

      result = spi_wait_for_flag(spi_reg, SPI_SR_TXE, timeout_ms);
      if (result != SPI_OK) {
          return result;
      }

      if (spi_reg->SR & SPI_SR_RXNE) {
          (void)spi_reg->DR;
      }

      return SPI_OK;
  }

  spi_result_t spi_receive_byte(spi_num_t spi, uint8_t *data, uint32_t timeout_ms)
  {
      if (data == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      if (spi_reg == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      spi_result_t result = spi_wait_for_flag(spi_reg, SPI_SR_RXNE, timeout_ms);
      if (result != SPI_OK) {
          return result;
      }

      *data = (uint8_t)spi_reg->DR;
      return SPI_OK;
  }

  spi_result_t spi_transfer(spi_num_t spi, const uint8_t *tx_data, uint8_t *rx_data, uint16_t len, uint32_t timeout_ms)
  {
      if (tx_data == NULL && rx_data == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      if (spi_reg == NULL) {
          return SPI_ERROR_INVALID_PARAM;
      }

      spi_result_t result;

      for (uint16_t i = 0; i < len; i++) {
          result = spi_wait_for_flag(spi_reg, SPI_SR_TXE, timeout_ms);
          if (result != SPI_OK) {
              return result;
          }

          spi_reg->DR = (tx_data != NULL) ? tx_data[i] : 0xFF;

          result = spi_wait_for_flag(spi_reg, SPI_SR_RXNE, timeout_ms);
          if (result != SPI_OK) {
              return result;
          }

          uint8_t received = (uint8_t)spi_reg->DR;
          if (rx_data != NULL) {
              rx_data[i] = received;
          }
      }

      return spi_wait_for_flag(spi_reg, ~SPI_SR_BSY, timeout_ms);
  }

  spi_result_t spi_transmit_buffer(spi_num_t spi, const uint8_t *data, uint16_t len, uint32_t timeout_ms)
  {
      return spi_transfer(spi, data, NULL, len, timeout_ms);
  }

  spi_result_t spi_receive_buffer(spi_num_t spi, uint8_t *data, uint16_t len, uint32_t timeout_ms)
  {
      return spi_transfer(spi, NULL, data, len, timeout_ms);
  }

  void spi_cs_control(spi_num_t spi, bool assert)
  {
      (void)spi;
      (void)assert;
  }

  bool spi_is_busy(spi_num_t spi)
  {
      if (!is_valid_spi(spi) || !spi_initialized[spi]) {
          return true;
      }

      SPI_TypeDef *spi_reg = get_spi_reg(spi);
      return (spi_reg == NULL) ? true : ((spi_reg->SR & SPI_SR_BSY) != 0);
  }

  void SPI1_IRQHandler(void)
  {
      SPI_TypeDef *spi_reg = SPI1;

      if (spi_reg->SR & SPI_SR_RXNE) {
          (void)spi_reg->DR;
      }

      if (spi_reg->SR & SPI_SR_TXE) {
      }

      if (spi_reg->SR & (SPI_SR_OVR | SPI_SR_MODF | SPI_SR_CRCERR)) {
          (void)spi_reg->DR;
          (void)spi_reg->SR;
      }
  }

  void SPI2_IRQHandler(void)
  {
      SPI_TypeDef *spi_reg = SPI2;

      if (spi_reg->SR & SPI_SR_RXNE) {
          (void)spi_reg->DR;
      }

      if (spi_reg->SR & SPI_SR_TXE) {
      }

      if (spi_reg->SR & (SPI_SR_OVR | SPI_SR_MODF | SPI_SR_CRCERR)) {
          (void)spi_reg->DR;
          (void)spi_reg->SR;
      }
  }

  void SPI3_IRQHandler(void)
  {
      SPI_TypeDef *spi_reg = SPI3;

      if (spi_reg->SR & SPI_SR_RXNE) {
          (void)spi_reg->DR;
      }

      if (spi_reg->SR & SPI_SR_TXE) {
      }

      if (spi_reg->SR & (SPI_SR_OVR | SPI_SR_MODF | SPI_SR_CRCERR)) {
          (void)spi_reg->DR;
          (void)spi_reg->SR;
      }
  }
