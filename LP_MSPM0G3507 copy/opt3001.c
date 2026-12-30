#include "opt3001.h"
void InitializeOpt3001Sensor(I2C_Regs *i2c)
{
uint8_t buffer[3] = {CONFIGURATION_REGISTER_ADDRESS,0,0};
uint16_t ConfigurationValue = 0;
// First, configure the sensor.
ConfigurationValue = (RANGE_NUMBER(12) + LATCH + MODE_CONVERSION_EQUALS_3);
// Now, create a buffer of bytes to send to the sensor.
buffer[1] = (uint8_t) ((ConfigurationValue >> 8) & 0xFF);
buffer[2] = (uint8_t) (ConfigurationValue & 0xFF);
I2C_Send(i2c,OPT3001_ADDRESS, (uint8_t *) buffer,3);
}
uint16_t sensorOpt3001Read(I2C_Regs *i2c,uint8_t SensorRegisterAddress)
{
uint16_t SensorReturnValue = 0;
uint8_t buffer[2] = {SensorRegisterAddress,0};
// Use I2C to send the address of the register to read.
// The sensor keeps this as its register pointer for the read that follows.
I2C_Send(i2c,OPT3001_ADDRESS,buffer,1);
// Then use I2C to receive the register contents as 2 bytes.
// The OPT3001 sends the most significant byte first.
I2C_Receive(i2c,OPT3001_ADDRESS,buffer,2);
// Finally, assign the 2 bytes to the return value as a 16-bit unsigned integer
SensorReturnValue = (uint16_t) (((uint16_t) buffer[0] << 8) | buffer[1]);
return SensorReturnValue;
}
float sensorOpt3001Convert(uint16_t rawData)
{
float convertedLux = 0.0;
// Use the transfer function equation from the OPT3001 datasheet to convert
// the sensor reading to an equivalent value in units of lux.
//
// Result register (datasheet section 7.6.1.1.1):
// bits 15:12 E[3:0] exponent
// bits 11:0 R[11:0] mantissa (fractional result)
// lux = 0.01 * 2^E * R (Equation 3)
uint16_t exponent = (rawData >> 12) & 0x000F;
uint16_t mantissa = rawData & 0x0FFF;
// 2^E as a shift: E is at most 11 (0Bh), so 1 << E fits easily, and this
// avoids pulling in pow() from the math library.
convertedLux = 0.01f * (float) (1UL << exponent) * (float) mantissa;
return convertedLux;
}
