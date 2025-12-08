#ifndef __ADS1241_H
#define __ADS1241_H

// ADS1241 SPI Commands
#define	ADS_CMD_RDATA  0x01  /**< Read data command, 0000 0001 (0x01) */
#define	ADS_CMD_RDATAC 0x03  /**< Read data continuously, 0000 0011 (0x03) */
#define	ADS_CMD_STOPC  0x0F  /**< Stop read data continuously, 0000 1111 (0x0F) */
#define ADS_CMD_RREG   0x10  /**< Read register command, 0001 rrrr (0x10) */
#define ADS_CMD_WREG   0x50  /**< Write register command, 0101 rrrr (0x50 */

// ADS1241 Register addresses
#define ADS_REG_SETUP	0x00
#define ADS_REG_MUX		0x01
#define ADS_REG_ACR		0x02
#define ADS_REG_ODAC	0x03
#define ADS_REG_DIO		0x04
#define ADS_REG_DIR		0x05
#define ADS_REG_IOCON	0x06
#define ADS_REG_OCR0	0x07
#define ADS_REG_OCR1	0x08
#define ADS_REG_OCR2	0x09
#define ADS_REG_FSR0	0x0A
#define ADS_REG_FSR1	0x0B
#define ADS_REG_FSR2	0x0C
#define ADS_REG_DOR2	0x0D
#define ADS_REG_DOR1	0x0E
#define ADS_REG_DOR0	0x0F

/**
 * @brief  Enables the burnout current sources to detect open- or short-circuit sensors.
 *
 * When the BOCS bit is set, the ADS1241 applies two 2 µA currents: one pulling
 * the positive input toward AVDD and one pulling the negative input toward GND.
 * An open sensor will therefore drive the ADC output to full-scale, allowing
 * simple fault detection.
 * 0x00 -> Disabled (default)
 * 0x08 -> Enabled
 */
#define ADS_BOCS	0x00

/**
 * @brief PGA gain setting (1–128).
 * Gain Selection
 * 0x00 = 1 (default)
 * 0x01 = 2
 * 0x02 = 4
 * 0x03 = 8
 * 0x04 = 16
 * 0x05 = 32
 * 0x06 = 64
 * 0x07 = 128
 */
#define ADS_PGA		0x05

/**
 * @brief MUX Multiplexer Control Register
 * Bit [7:4] positive channel, Bit [3:0] negative channel
 * 0x00 AIN0 (positive channel)
 * 0x10 AIN1
 * .
 * .
 * 0x08 COM (negative channel)
*/
#define ADS_CHANNEL_0 0x08
#define ADS_CHANNEL_1 0x18
#define ADS_CHANNEL_2 0x28
#define ADS_CHANNEL_3 0x38
#define ADS_CHANNEL_4 0x48
#define ADS_CHANNEL_5 0x58
#define ADS_CHANNEL_6 0x68
#define ADS_CHANNEL_7 0x78

/**
 * @brief ACR analog control register
 * Bit 7: DRDY (read only) dublicate of DRDY Pin
 * Bit 6: Data Format. 0 = Bipolar (default), 1 = Unipolar
 * Bit 5: Modular clock speed. 0 = f osc / 128(default), 1 = f osc / 256
 * Bit 4: Buffer Enable. 0 = Buffer disabled (default), 1 = Buffer enabled
 * Bit 3: Data output bit order. 0 = MSB first (default), 1 = LSB first
 * Bit 2: Range select. 0 = full scale input range Vref (default), 1 = Input range 1/2 Vref
 * Bit 1-0: Data rate. 00 = 15Hz(default), 01 = 7.5Hz, 10 = 3.75Hz, 11 = Reserved
 */
#define ADS_ACR		0x20

/**
 * @brief Offset DAC
 * Bit 7: 0 = positive, 1 = negative
 * Bit 6-0: offset
 */
#define ADS_ODAC	0x00

/**
 * #brief DRDY cycles
 * Wait number of cycles after register change to ensure that the retrieved data from the ADC is valid and complete.
 */
#define DRDY_CYCLES 5



void ADS_WriteRegisters(uint8_t startAddr, const uint8_t *data, uint8_t len);
void ADS_ReadRegisters(uint8_t startAddr, uint8_t *data, uint8_t len);
void ADS_WaitDRDY(void);
int16_t ADS_ReadRaw16(void);
void ADS_Init(void);

#endif
