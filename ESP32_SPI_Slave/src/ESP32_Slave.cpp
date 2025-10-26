#include <Arduino.h>

#include <ESP32SPISlave.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
ESP32SPISlave slave;
#define HSPI_MISO   12
#define HSPI_MOSI   13
#define HSPI_SCLK   11
#define HSPI_SS     15
File file;
static constexpr uint32_t BUFFER_SIZE {1};
uint8_t spi_slave_tx_buf[BUFFER_SIZE];
uint8_t spi_slave_rx_buf[BUFFER_SIZE];

class data_frame
{
  public:
    uint32_t* arr = (uint32_t*)calloc(10, sizeof(uint32_t));
    int current = 0;
    int size = 10;

    void add(uint32_t data)
    {
      if(this->current==(this->size)-1)
      {
        this->arr = (uint32_t*)realloc(this->arr, ((this->size)+1)*sizeof(uint32_t));
        (this->size)++;
      }
      arr[this->current] = data;
      (this->current)++;
    }

    void clear()
    {
      this->arr = (uint32_t*)calloc(10, sizeof(uint32_t));
      current = 0;
    }

    void update_through_spi_in()
    {
      slave.wait(spi_slave_rx_buf, spi_slave_tx_buf, BUFFER_SIZE);
      this->add(spi_slave_rx_buf[0]);
      slave.pop();
    }

    void writeToSD(fs::FS &fs, const char * path)
    {
      file = fs.open(path, FILE_WRITE);
      String msg = "";
      for(int i = 0; i<current-1; i++)
      {
        msg += this->arr[i];
        msg += ' ';
      }
      msg += arr[current-1];
      file.println(msg);
      Serial.println("Ok Written");
      file.close();
    }
};

data_frame a;

void setup()
{
  Serial.begin(115200);
  slave.setDataMode(SPI_MODE0);
  slave.begin();
  memset(spi_slave_tx_buf, 0, BUFFER_SIZE);
  memset(spi_slave_rx_buf, 0, BUFFER_SIZE);
  if(!SD.begin(5)){
    Serial.println("Card Mount Failed");
    return;
  }
  uint8_t cardType = SD.cardType();

  if(cardType == CARD_NONE){
    Serial.println("No SD card attached");
    return;
  }

}
void loop()
{
  int points = 8;
  while(points--)
  {
    Serial.print("Waiting");
    a.update_through_spi_in();
  }

  a.writeToSD(SD, "/TKDAQ.txt");
}