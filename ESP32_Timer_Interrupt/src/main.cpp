#include <Arduino.h>

hw_timer_t *timer_1 = NULL;

void onTimer();

void setup()
{
  pinMode(LED_BUILTIN,OUTPUT);
  
  timer_1 = timerBegin(0,80,true);
  timerAttachInterrupt(timer_1, &onTimer, true);
  timerAlarmWrite(timer_1, 1000000, true);
  timerAlarmEnable(timer_1);
}

void IRAM_ATTR onTimer()
{
  digitalWrite(LED_BUILTIN,!(digitalRead(LED_BUILTIN)));
}

void loop()
{
}