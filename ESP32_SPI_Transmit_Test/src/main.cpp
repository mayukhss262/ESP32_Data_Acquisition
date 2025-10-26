#include <Arduino.h>
#include <SPI.h>
#define HSPI_MISO   12
#define HSPI_MOSI   13
#define HSPI_SCLK   11
#define HSPI_SS     15
const uint8_t a_d = 0;
const uint8_t b_d = 1;
const uint8_t c_d = 2;
const uint8_t d_d = 3;
uint8_t a = 22;
   uint8_t b = 32;
   uint8_t c = 42;
   uint8_t d = 52;
static const int spiClk = 1000000; 
SPIClass * hspi = NULL;

void spi_send(uint8_t);
void setup() 
{
   Serial.begin(115200);
   hspi = new SPIClass(HSPI);
   hspi->begin();
   pinMode(HSPI_SS, OUTPUT); 
}
void loop()
{
  spi_send(a_d);
  delay(100);
  spi_send(a);
  delay(500);
  spi_send(b_d);
  delay(100);
  spi_send(b);
  delay(500);
   spi_send(c_d);
  delay(100);
  spi_send(c);
  delay(500);
   spi_send(d_d);
  delay(100);
  spi_send(d);
  delay(500);
}
void spi_send(uint8_t data)
{
   hspi->beginTransaction(SPISettings(spiClk, MSBFIRST, SPI_MODE0));
   digitalWrite(HSPI_SS, LOW);
   hspi->transfer(data);
   digitalWrite(HSPI_SS, HIGH);
   hspi->endTransaction();
   delay(100);
}