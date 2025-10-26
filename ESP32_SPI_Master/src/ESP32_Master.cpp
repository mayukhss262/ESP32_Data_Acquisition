//Master -- Collect 2 Pot, 2 Wss and 1 MPU and send on SPI

#include <Arduino.h>

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>

#define HSPI_MISO   12
#define HSPI_MOSI   13
#define HSPI_SCLK   14
#define HSPI_SS     15
#define LED 26

#define PULSE_CNT 6

Adafruit_MPU6050 mpu;

int16_t AcX, AcY, AcZ,GyX, GyY, GyZ;
int16_t accAngleX,accAngleY,gyroAngleX,gyroAngleY,gyroAngleZ;
uint8_t roll,pitch,yaw;

double AccErrorX,AccErrorY,GyroErrorX,GyroErrorY,GyroErrorZ;
double elapsedTime,currentTime,previousTime;

uint8_t pot_left_rear;
uint8_t pot_right_rear;

uint8_t count_left=0;
uint8_t count_right=0;
uint8_t rpm_rear_left = 0;
uint8_t rpm_rear_right = 0;
int64_t time_diff_rear_left=0;
int64_t time_diff_rear_right=0;
int64_t time_rear_left=0;
int64_t time_rear_right=0;

int c =0;
int cnt_0 = 0;
int cnt_1 = 0;
int x = 0;
int y = 0;

uint16_t data1 , data2;
static const int spiClk = 1000000; 
SPIClass * hspi = NULL;

hw_timer_t *timer_1 = NULL;
hw_timer_t *timer_2 = NULL;
hw_timer_t *timer_3 = NULL;

TaskHandle_t Task1;
TaskHandle_t Task2;

//void calc_IMU_error();
void Task1code(void*);
void Task2code(void*);
void test_core0();
void test_core1();
void get_mpu_data();
void send_spi(uint8_t);
void get_pot_data();
void handler();
void IRAM_ATTR wss_rear_left_isr();
void IRAM_ATTR wss_rear_right_isr();
void calc_rpm_rear_left();
void calc_rpm_rear_right();
void handler_1();
void handler_2();

void setup()
{
  pinMode(32,INPUT);
  pinMode(33,INPUT);
  pinMode(34,INPUT);
  pinMode(35,INPUT);
  pinMode(LED,OUTPUT);
  pinMode(22,OUTPUT);
  pinMode(HSPI_SS, OUTPUT);

  digitalWrite(LED,LOW);
  digitalWrite(22,LOW);

  hspi = new SPIClass(HSPI);
  hspi->begin();
 
  /*
  mpu.begin();
  mpu.setHighPassFilter(MPU6050_HIGHPASS_0_63_HZ);
  mpu.setMotionDetectionThreshold(1);
  mpu.setMotionDetectionDuration(20);
  mpu.setInterruptPinLatch(true);	// Keep it latched.  Will turn off when reinitialized.
  mpu.setInterruptPinPolarity(true);
  mpu.setMotionInterrupt(true);
 */


  //delay(1000);


  xTaskCreatePinnedToCore(Task1code,"Task1",10000,NULL,1,&Task1,0);
  delay(150);
  xTaskCreatePinnedToCore(Task2code,"Task2",10000,NULL,2,&Task2,1);
  delay(150);

  //calc_IMU_error();
  //delay(20);

  //interrupt for WSS
  //attachInterrupt(34, wss_rear_left_isr, RISING);
  //attachInterrupt(35, wss_rear_right_isr, RISING);

  //timer for wss rear left
  //esp_timer_early_init();

}

//Core 0 
//MPU Data collect --> Transfer

void Task1code(void *pvParameters)
{
  for(;;) 
  {
    if(cnt_0 == 0)
    {
      timer_1 = timerBegin(0, 80, true);
      timerAttachInterrupt(timer_1, &handler_1, true);
      timerAlarmWrite(timer_1, 2000000, true);
      timerAlarmEnable(timer_1);
      cnt_0 = 1;
    }
  }
}

//Core 1
//Pot + WSS Data collect --> Transfer

void Task2code(void *pvParameters)
{
  for(;;) 
  {
    if(cnt_1 == 0)
    {
      //const TickType_t xDelay = 1000 / portTICK_PERIOD_MS;
      //vTaskDelay( xDelay );
      timer_2 = timerBegin(1, 80, true);
      timerAttachInterrupt(timer_2, &handler_2, true);
      timerAlarmWrite(timer_2, 2000000, true);
      timerAlarmEnable(timer_2);
      cnt_1 = 1;
    }
  }
}
/*
void Task3code(void *pvParameters)
{
  for(;;)
  {
    if(cnt_1 == 0)
    {
      delay(1000);
      cnt_1 = 1;
    }
  }
}
*/

void IRAM_ATTR handler_1()
{
  /*
  if(mpu.getMotionInterruptStatus())
    {
      get_mpu_data();
      send_spi(pitch);
      send_spi(roll);
      send_spi(yaw);
    }
  else
  {
    send_spi(0);
    send_spi(0);
    send_spi(0);
  }
  */
  digitalWrite(LED,x);
  x = 1-x;
}

void IRAM_ATTR handler_2()
{
  /*
   get_pot_data();
    // calc_rpm_rear_left();
    // calc_rpm_rear_right();
    send_spi(pot_left_rear);
    send_spi(pot_right_rear);
    //send_spi(rpm_rear_left);
    //send_spi(rpm_rear_right);
    */
    digitalWrite(22,y);
    y = 1-y;
}

//Sending data on SPI

void send_spi(uint8_t data)
{
  hspi->beginTransaction(SPISettings(spiClk, MSBFIRST, SPI_MODE0));
  digitalWrite(HSPI_SS, LOW);
  hspi->transfer(data);
  digitalWrite(HSPI_SS, HIGH);
  hspi->endTransaction();
  delay(100);
}

void get_mpu_data()
{
  sensors_event_t acc, gy, temp;
  mpu.getEvent(&acc,&gy, &temp);

  AcX = acc.acceleration.x;
  AcY = acc.acceleration.y;
  AcZ = acc.acceleration.z;

  GyX = gy.gyro.x;
  GyY = gy.gyro.y;
  GyZ = gy.gyro.z;

  accAngleX = (atan(AcY/sqrt(pow(AcX,2)+pow(AcZ,2)))*180/PI);
  accAngleY = (atan(-1*AcX/sqrt(pow(AcY,2)+pow(AcZ,2)))*180/PI);

  previousTime = currentTime;
  currentTime = millis();
  elapsedTime = (currentTime-previousTime)/1000;

  gyroAngleX = gyroAngleX + GyX*elapsedTime;
  gyroAngleY = gyroAngleY + GyY*elapsedTime;

  yaw = yaw + ((uint8_t)(GyZ))*elapsedTime;
  roll = 0.96*gyroAngleX + 0.04*accAngleX;
  pitch = 0.96*gyroAngleY + 0.04*accAngleY;
}
/*
void calc_rpm_rear_left(){
  rpm_rear_left = (count_left/PULSE_CNT)/(time_diff_rear_left/1000000)*60; 
}

void calc_rpm_rear_right(){
  rpm_rear_right = (count_right/PULSE_CNT)/(time_diff_rear_right/1000000)*60; 
}
void calc_IMU_error()
{
  while(c<200)
  {
    Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);  // starting with register 0x3B (ACCEL_XOUT_H)
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, 1);
  AcX = (Wire.read() << 8 | Wire.read())/16384.0; 
  AcY = (Wire.read() << 8 | Wire.read())/16384.0; 
  AcZ = (Wire.read() << 8 | Wire.read())/16384.0;
  AccErrorX = AccErrorX + (atan(AcY/sqrt(pow(AcX,2)+pow(AcZ,2)))*180/PI);
  AccErrorY = AccErrorY + (atan(-1*AcX/sqrt(pow(AcY,2)+pow(AcZ,2)))*180/PI);
  c++;
  }
  AccErrorX = AccErrorX/200;
  AccErrorY = AccErrorY/200;
  c=0;
  while(c<200)
  {
    Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR,6,1);
  GyX = (Wire.read() << 8 | Wire.read())/131.0; 
  GyY = (Wire.read() << 8 | Wire.read())/131.0; 
  GyZ = (Wire.read() << 8 | Wire.read())/131.0;
  GyroErrorX = GyroErrorX + GyX;
  GyroErrorY = GyroErrorY + GyY;
  GyroErrorZ = GyroErrorZ + GyZ;
  }
  GyroErrorX = GyroErrorX/200;
  GyroErrorY = GyroErrorY/200;
  GyroErrorZ = GyroErrorZ/200;
}
*/

void get_pot_data()

{
  pot_left_rear = ((analogRead(32)) << 4 | (analogRead(32)));
  pot_right_rear = ((analogRead(33)) << 4 | (analogRead(33)));
}

//WSS rear left interrupt service routine

void IRAM_ATTR wss_rear_left_isr(){
  count_left++;
  time_diff_rear_left = esp_timer_get_time() - time_rear_left;
  time_rear_left = esp_timer_get_time();
}

void IRAM_ATTR wss_rear_right_isr(){
  count_right++;
  time_diff_rear_right = esp_timer_get_time() - time_rear_right;
  time_rear_right = esp_timer_get_time();
}

void test_core0()
{
  digitalWrite(LED,x);
  x = 1-x;
}

void test_core1()
{
  digitalWrite(22,y);
  y = 1-y;
}



void loop()
{
}