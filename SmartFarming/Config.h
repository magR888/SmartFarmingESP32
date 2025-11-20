#include <EEPROM.h>
#include "time.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <HTTPRequest.h>

#define EEPROM_SIZE 54
#define SENSOR_ID_ADDRESS 0
#define UPPERLIMIT_ADDRESS 38
#define LOWERLIMIT_ADDRESS 39
#define WATERING_DURATION_HOURS_ADDRESS 40
#define WATERING_DURATION_MINUTES_ADDRESS 41
#define WATERING_DURATION_SECONDS_ADDRESS 42
#define WATERING_SCHEDULE_DAYS_ADDRESS 43
#define WATERING_SCHEDULE_TIME_ADDRESS 50
#define MOISTURE_PIN 34
#define RELAY_PIN 18

const char* ssid = "Wifiann";
const char* password = "puntenmangga";
String configPath = "https://pntnmagr.net/api/Sensor/Config/[SENSORID]";
String soilMoisturePath = "https://pntnmagr.net/api/SoilMoistureHistory";
String wateringPath = "https://pntnmagr.net/api/WateringHistory";
unsigned long lastTime = 0, wateringLastTime = 0;
unsigned long timerDelay = 5000;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;
int today_day = 0;
char today_time[10];

TaskHandle_t localSystem;
unsigned int upperLimit = 0, lowerLimit = 0, soilMoisture = 0, wateringSchedule = 0;
unsigned int wateringDuration = 0, wateringDuration_hours = 0, wateringDuration_minutes = 0, wateringDuration_seconds = 0;
unsigned int wateringScheduleDays[7] = {0, 0, 0, 0, 0, 0, 0}, wateringScheduleTime[3] = {0, 0, 0};
String sensorId = "", wateringScheduleTimeStr = "";
bool pumpState = false, lastPumpState = false, isManualPump = false, isAutomaticPump = false;
