#include "main.h"
#include "ADS1241.h"
#include "stm32f3xx_hal.h"
#include "config.h"

extern UART_HandleTypeDef huart1;
extern SPI_HandleTypeDef hspi3;


/* --- Useful SPI-Helper --- */
static inline void ADS1_CS_LOW(void)  { HAL_GPIO_WritePin(ADS1_CS_GPIO, ADS1_CS_Pin, GPIO_PIN_RESET); }
static inline void ADS1_CS_HIGH(void) { HAL_GPIO_WritePin(ADS1_CS_GPIO, ADS1_CS_PIN, GPIO_PIN_SET); }

static inline void ADS_RESET_HIGH(void){ HAL_GPIO_WritePin(ADS_RESET_GPIO, ADS_RESET_PIN, GPIO_PIN_SET); }
static inline void ADS_RESET_LOW(void){ HAL_GPIO_WritePin(ADS_RESET_GPIO, ADS_RESET_PIN, GPIO_PIN_RESET); }

/* --- Variables for DRDY Interrupt --- */
volatile uint8_t drdy_cycle_count = 0;
volatile uint8_t drdy_ready = 0;

/**
 * @brief  Writes multiple consecutive registers to the ADC.
 *
 * This function sends a WREG command followed by a sequence of register values.
 * The WREG command consists of two bytes:
 *   - First byte: 0x40 ORed with the starting register address.
 *   - Second byte: (length - 1), indicating how many consecutive registers
 *     will be written.
 *
 * After issuing the command, the function transmits the specified number of
 * data bytes over SPI. Chip select is asserted low before transmission and
 * released afterward.
 *
 * @param startAddr  First register address to write.
 * @param data       Pointer to the data bytes to be written.
 * @param len        Number of registers (bytes) to write.
 */
void ADS_WriteRegisters(uint8_t startAddr, const uint8_t *data, uint8_t len)
{
    /* First byte = Bit [7:4] Write register command, Bit [3:0] Start register address
       Second byte = Bit [3:0]   (len - 1), gefolgt von len Datenbytes. */
    uint8_t cmd[2] = { (uint8_t)(ADS_CMD_WREG | (startAddr & 0x0F)), (uint8_t)((len - 1) & 0x0F) };

    ADS1_CS_LOW();

    HAL_Delay(3);

    HAL_SPI_Transmit(&hspi3, cmd, 2, HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi3, (uint8_t*)data, len, HAL_MAX_DELAY);

    ADS1_CS_HIGH();
}


/**
 * @brief  Reads one or more configuration registers from the ADS1241.
 *
 * This function sends a RREG command starting at the specified register
 * address and reads the requested number of bytes into the provided buffer.
 *
 * Note: When the ADC is in RDATAC mode, incoming data bytes can interfere
 *       with a register read cycle. In such cases, it may be necessary to
 *       issue an SDATAC command beforehand to disable continuous data output.
 *
 * @param  startAddr  First register address to read.
 * @param  data       Pointer to the buffer where the read bytes will be stored.
 * @param  len        Number of registers to read.
 */
void ADS_ReadRegisters(uint8_t startAddr, uint8_t *data, uint8_t len)
{
    uint8_t cmd[2] = { (uint8_t)(0x20 | (startAddr & 0x0F)), (uint8_t)((len - 1) & 0x0F) };
    ADS1_CS_LOW();
    HAL_Delay(3);
    HAL_SPI_Transmit(&hspi3, cmd, 2, HAL_MAX_DELAY);

    /* In RDATAC mode, RREG may be disrupted by incoming data; SDATAC may be required. */
    for(uint8_t i=0;i<len;i++){
        uint8_t nop = 0xFF;
        HAL_SPI_TransmitReceive(&hspi3, &nop, &data[i], 1, HAL_MAX_DELAY);
    }
    ADS1_CS_HIGH();
}


/**
 * @brief  Waits until the ADS1241 has completed a conversion.
 *
 * The DRDY pin of the ADS1241 goes LOW when a new conversion result is ready.
 * This function blocks until detected 5 cycles of DRDY pin getting low, ensuring that the following
 * SPI read operation retrieves valid and complete data from the ADC.
 */
void ADS_WaitDRDY(void)
{
	for (int i = 0; i < 4; i++)
	{
	    while (HAL_GPIO_ReadPin(ADS1_DRDY_GPIO, ADS1_DRDY_PIN) != GPIO_PIN_RESET) {
	        /* wait until DRDY is low */
	    }
	    while (HAL_GPIO_ReadPin(ADS1_DRDY_GPIO, ADS1_DRDY_PIN) != GPIO_PIN_SET) {
	        /* wait until DRDY is high */
	    }
	}
}


/**
 * @brief  Reads a 24-bit raw conversion value from the ADS1241.
 *
 * This function waits for DRDY to go low, then clocks three bytes out of the
 * ADC via SPI. The ADS1241 always outputs 24-bit conversion data in MSB-first
 * order. The three bytes are combined into a 32-bit integer and returned
 * without sign extension or scaling.
 *
 * Note: If signed conversion data is required, the returned 24-bit value
 *       must be sign-extended before further processing.
 *
 * @return 24-bit raw ADC data (packed into a 32-bit integer).
 */
int32_t ADS_ReadRawData(void)
{
    uint8_t rx[3] = {0};
    uint8_t nop = 0xFF;

    ADS_WaitDRDY();       // wait for DRDY to go low

    ADS1_CS_LOW();

    HAL_SPI_TransmitReceive(&hspi3, &nop, &rx[0], 1, HAL_MAX_DELAY);
    HAL_SPI_TransmitReceive(&hspi3, &nop, &rx[1], 1, HAL_MAX_DELAY);
    HAL_SPI_TransmitReceive(&hspi3, &nop, &rx[2], 1, HAL_MAX_DELAY);

    ADS1_CS_HIGH();

    int32_t ads_raw_data = ((int32_t)rx[0] << 16) | ((int32_t)rx[1] << 8) | rx[2];
    return ads_raw_data;
}


/**
 * @brief Initializes the ADS1241 for thermocouple measurements.
 *
 * Configures the essential ADS1241 registers for low-noise operation on a
 * thermocouple input. The function sets the burnout current sources and PGA
 * gain (SETUP), selects the desired analog input channel pair (MUX), configures
 * the analog control register including data rate and modulator options (ACR),
 * and applies the offset DAC setting (ODAC). After initialization, the device
 * is ready for calibration and conversion.
 */
void ADS_Init(void)
{

    /* SETUP: Burnout current source, PGA gain */
    uint8_t setup = ADS_BOCS | ADS_PGA;
    ADS_WriteRegisters(ADS_REG_SETUP, &setup, 1);

    /* MUX: Multiplexer control register
     * MUX configuartion (AIN0,AIN1...) */
    uint8_t mux = ADS_CHANNEL_0;
    ADS_WriteRegisters(ADS_REG_MUX, &mux, 1);

    /* ACR analog control register*/
    uint8_t acr = ADS_ACR;
    ADS_WriteRegisters(ADS_REG_ACR, &acr, 1);

    /* ODAC Offset DAC */
    uint8_t odac = ADS_ODAC;
    ADS_WriteRegisters(ADS_REG_ODAC, &odac, 1);

}

/**
 * @brief DRDY interrupt handler for the ADS1241.
 *
 * This callback is triggered on each falling edge of the ADS1241 DRDY pin,
 * indicating that a new conversion result is available. Each interrupt counts
 * as one DRDY cycle. After the configured number of cycles (DRDY_CYCLES) has
 * been reached, the function sets the drdy_ready flag to signal that the ADC
 * output has fully settled and is ready to be read. The cycle counter is then
 * reset for the next measurement sequence.
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == ADS1_DRDY_PIN)
    {
        drdy_cycle_count++;
        if (drdy_cycle_count >= DRDY_CYCLES)
        {
            drdy_ready = 1;
            drdy_cycle_count = 0;
        }
    }
}


/**
 * @brief  Non-blocking wait for 5 DRDY cycles.
 *
 * Sets drdy_ready = 1 when 5 conversion cycles have been completed.
 * Returns immediately if not ready; can be polled in main loop.
 */
uint8_t ADS_CheckDRDYReady(void)
{
    return drdy_ready;   // 0 = not ready, 1 = ready
}


/**
 * @brief  Call this after processing the data to reset the ready flag.
 */
void ADS_ClearDRDYFlag(void)
{
    drdy_ready = 0;
}
