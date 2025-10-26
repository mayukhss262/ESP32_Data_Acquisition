#include <Arduino.h>
#include <esp_timer.h>

void setup()
{
  Serial.println(115200);
  
  esp_timer_early_init();
}

void loop()
{
  Serial.println(esp_timer_get_time());
  delay(1000);
}