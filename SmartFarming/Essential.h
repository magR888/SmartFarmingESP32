#include <Config.h>

void LocalSystem(void* pvParameters);
void WateringCheck();
void GetConfig();
void PrintConfig();
String GetLocalTime();
String GetSoilMoisturePOSTData();
String GetWateringPOSTData(bool isAutomatic, bool isScheduled);
void DeserializeJSONConfig(String jsonConfig);
void UpdateSetting();
void UpdateSensorID(String data);
String GetSensorID();

void LocalSystem(void* pvParameters) {
  Serial.print("Sensor reading running on core ");
  Serial.println(xPortGetCoreID());

  for (;;) {
    int rawSoilMoisture = analogRead(MOISTURE_PIN);
    soilMoisture = (100 - ((rawSoilMoisture/4095.00) * 100));
    Serial.print("Sensor reading: ");
    Serial.println(soilMoisture);
    Serial.print("Pump State: ");
    Serial.println(pumpState);
    if (pumpState) {
      digitalWrite(RELAY_PIN, HIGH);
    }
    else {
      digitalWrite(RELAY_PIN, LOW);
    }
    delay(1000);
  } 
}

void WateringCheck() {
  if (wateringScheduleDays[today_day] == 1) {
    Serial.println("Watering day");
    bool wateringTime = false;
    for (int i = 0; i < 5; i++) {
      if (today_time[i] == wateringScheduleTimeStr[i]) {
        wateringTime = true;
      }
      else {
        wateringTime = false;
        break;
      }
    }
    if (wateringTime
      && !pumpState
      && soilMoisture < upperLimit
      && !isAutomaticPump) {
      Serial.println("Watering time start");
      pumpState = true;
      isManualPump = false;
      isAutomaticPump = false;
      wateringLastTime = millis();
      if (WiFi.status() == WL_CONNECTED) {
        String res = httpPOSTRequest(wateringPath, GetWateringPOSTData(false, true));
        Serial.println(res);
      }
    }
    if (pumpState && !isManualPump && !isAutomaticPump) {
      if ((millis() - wateringLastTime) > wateringDuration
        || soilMoisture >= upperLimit) {
        Serial.println("Watering time end");
        pumpState = false;
      }
    }
  }
  if (soilMoisture < lowerLimit
    && !pumpState) {
    Serial.println("Automatic watering time start");
    pumpState = true;
    isManualPump = false;
    isAutomaticPump = true;
    wateringLastTime = millis();
    if (WiFi.status() == WL_CONNECTED) {
      String res = httpPOSTRequest(wateringPath, GetWateringPOSTData(true, false));
      Serial.println(res);
    }
  }
  else if (pumpState
    && !isManualPump
    && isAutomaticPump) {
    if ((millis() - wateringLastTime) > wateringDuration
      || soilMoisture >= upperLimit) {
      Serial.println("Automatic watering time end");
      pumpState = false;
      isAutomaticPump = false;
    }
  }
  else if (soilMoisture >= upperLimit
    && pumpState) {
    pumpState = false;
    isAutomaticPump = false;
  }
}

void GetConfig() {
  //settings check
  sensorId = GetSensorID();
  upperLimit = EEPROM.read(UPPERLIMIT_ADDRESS);
  lowerLimit = EEPROM.read(LOWERLIMIT_ADDRESS);
  wateringDuration_hours = EEPROM.read(WATERING_DURATION_HOURS_ADDRESS);
  wateringDuration_minutes = EEPROM.read(WATERING_DURATION_MINUTES_ADDRESS);
  wateringDuration_seconds = EEPROM.read(WATERING_DURATION_SECONDS_ADDRESS);
  wateringDuration = ((wateringDuration_hours * 3600) + (wateringDuration_minutes * 60) + wateringDuration_seconds) * 1000;
  for (int i = 0; i < 7; i++) {
    wateringScheduleDays[i] = EEPROM.read(WATERING_SCHEDULE_DAYS_ADDRESS + i);
  }
  for (int i = 0; i < 3; i++) {
    wateringScheduleTime[i] = EEPROM.read(WATERING_SCHEDULE_TIME_ADDRESS + i);
    char buffer[4]; // Ensure the buffer is large enough
    sprintf(buffer, "%02d", wateringScheduleTime[i]); // Pads with zeroes to make it 2 digits
    wateringScheduleTimeStr += buffer;
    if (i < 2) {
      wateringScheduleTimeStr += ':';
    }
  }
}

void PrintConfig() {
  Serial.println("================================");
  Serial.println("=========== CONFIG =============");
  Serial.println("================================");
  Serial.print("Sensor ID: ");
  Serial.println(sensorId);
  Serial.print("Upper limit: ");
  Serial.println(upperLimit);
  Serial.print("Lower limit: ");
  Serial.println(lowerLimit);
  Serial.print("Watering duration (ms): ");
  Serial.println(wateringDuration);
  Serial.println("Watering schedule:");
  Serial.print("- Days: ");
  for (int i = 0; i < 7; i++) {
    Serial.print(wateringScheduleDays[i]);
    if (i < 6) {
      Serial.print(",");
    }
  }
  Serial.println("");
  Serial.print("- Time: ");
  Serial.println(wateringScheduleTimeStr);
  Serial.println("================================");
}

String GetLocalTime() {
  struct tm timeinfo;
  char buffer[80];
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return String("");
  }
  today_day = timeinfo.tm_wday;
  strftime(today_time, 10, "%H:%M:%S", &timeinfo);
  strftime(buffer, 80, "%Y-%m-%dT%H:%M:%S", &timeinfo);
  return String(buffer);
}

String GetSoilMoisturePOSTData() {
  String timeStamp = GetLocalTime();
  String sensorValue = String(soilMoisture);
  String postData = "{\"TimeStamp\":\"[TIMESTAMP]\",\"SensorID\":\"[SENSORID]\",\"Value\":[VALUE]}";
  postData.replace("[TIMESTAMP]", timeStamp);
  postData.replace("[SENSORID]", sensorId);
  postData.replace("[VALUE]", sensorValue);
  Serial.println(postData);
  return postData;
}

String GetWateringPOSTData(bool isAutomatic, bool isScheduled) {
  String timeStamp = GetLocalTime();
  int wateringDurationTemp = wateringDuration / 1000;
  String wateringDurationStr = String(wateringDurationTemp);
  String isAutomaticStr = "false";
  if (isAutomatic) {
    isAutomaticStr = "true";
  }
  String isScheduledStr = "false";
  if (isScheduled) {
    isScheduledStr = "true";
  }
  String postData = "{\"TimeStamp\":\"[TIMESTAMP]\",\"SensorID\":\"[SENSORID]\",\"WateringDuration\":[WATERING_DURATION],\"IsAutomatic\":[IS_AUTOMATIC],\"IsScheduled\":[IS_SCHEDULED],\"IsManual\":false,\"PumpState\":false}";
  postData.replace("[TIMESTAMP]", timeStamp);
  postData.replace("[SENSORID]", sensorId);
  postData.replace("[WATERING_DURATION]", wateringDurationStr);
  postData.replace("[IS_AUTOMATIC]", isAutomaticStr);
  postData.replace("[IS_SCHEDULED]", isScheduledStr);
  Serial.println(postData);
  return postData;
}

void DeserializeJSONConfig(String jsonConfig) {
  if (jsonConfig == "{}") {
    return;
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, jsonConfig);
  if (error) {
    Serial.print("deserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }
  upperLimit = doc["upperLimit"];
  lowerLimit = doc["lowerLimit"];
  int wateringDurationTemp = doc["wateringDuration"];
  wateringDuration = wateringDurationTemp * 1000;
  wateringDuration_hours = wateringDurationTemp / 3600;
  wateringDurationTemp = wateringDurationTemp % 3600;
  wateringDuration_minutes = wateringDurationTemp / 60;
  wateringDuration_seconds = wateringDurationTemp % 60;
  for (int i = 0; i < 7; i++) {
    wateringScheduleDays[i] = doc["wateringScheduleDays"][i];
  }

  // split wateringScheduleTime
  const char* wateringScheduleTimeTemp = doc["wateringScheduleTime"];
  wateringScheduleTimeStr = wateringScheduleTimeTemp;
  char delimiter = ':';
  int startIndex = 0;
  int endIndex = 0;
  int partIndex = 0;
  String temp;
  while ((endIndex = wateringScheduleTimeStr.indexOf(delimiter, startIndex)) != -1) {
    temp = wateringScheduleTimeStr.substring(startIndex, endIndex);
    wateringScheduleTime[partIndex] = temp.toInt();
    startIndex = endIndex + 1;
    partIndex++;
  }
  temp = wateringScheduleTimeStr.substring(startIndex); // Add the last part
  wateringScheduleTime[partIndex] = temp.toInt();

  int pumpStateTemp = doc["manualPumpState"];
  if (pumpStateTemp != -1) {
    isManualPump = true;
    if (pumpStateTemp == 1) {
      pumpState = true; 
    }
    else if (pumpStateTemp == 0) {
      pumpState = false; 
    }
  }
  else {
    isManualPump = false;
  }
}

void UpdateSetting() {
  if (upperLimit != EEPROM.read(UPPERLIMIT_ADDRESS)) {
    EEPROM.write(UPPERLIMIT_ADDRESS, upperLimit);
    EEPROM.commit();
    Serial.print("EEPROM update, upper limit: ");
    Serial.println(upperLimit);
  }
  if (lowerLimit != EEPROM.read(LOWERLIMIT_ADDRESS)) {
    EEPROM.write(LOWERLIMIT_ADDRESS, lowerLimit);
    EEPROM.commit();
    Serial.print("EEPROM update, lower limit: ");
    Serial.println(lowerLimit);
  }
  if (wateringDuration_hours != EEPROM.read(WATERING_DURATION_HOURS_ADDRESS)) {
    EEPROM.write(WATERING_DURATION_HOURS_ADDRESS, wateringDuration_hours);
    EEPROM.commit();
    Serial.print("EEPROM update, watering duration hours: ");
    Serial.println(wateringDuration_hours);
  }
  if (wateringDuration_minutes != EEPROM.read(WATERING_DURATION_MINUTES_ADDRESS)) {
    EEPROM.write(WATERING_DURATION_MINUTES_ADDRESS, wateringDuration_minutes);
    EEPROM.commit();
    Serial.print("EEPROM update, watering duration minutes: ");
    Serial.println(wateringDuration_minutes);
  }
  if (wateringDuration_seconds != EEPROM.read(WATERING_DURATION_SECONDS_ADDRESS)) {
    EEPROM.write(WATERING_DURATION_SECONDS_ADDRESS, wateringDuration_seconds);
    EEPROM.commit();
    Serial.print("EEPROM update, watering duration seconds: ");
    Serial.println(wateringDuration_seconds);
  }
  for (int i = 0; i < 7; i++) {
    int wsdAddress = WATERING_SCHEDULE_DAYS_ADDRESS + i;
    if (wateringScheduleDays[i] != EEPROM.read(wsdAddress)) {
      EEPROM.write(wsdAddress, wateringScheduleDays[i]);
      EEPROM.commit();
      Serial.print("EEPROM update, watering schedule days ");
      Serial.print(i);
      Serial.print(": ");
      Serial.println(wateringScheduleDays[i]);
    }
  }
  for (int i = 0; i < 3; i++) {
    int wstAddress = WATERING_SCHEDULE_TIME_ADDRESS + i;
    if (wateringScheduleTime[i] != EEPROM.read(wstAddress)) {
      EEPROM.write(wstAddress, wateringScheduleTime[i]);
      EEPROM.commit();
      Serial.print("EEPROM update, watering schedule time ");
      Serial.print(i);
      Serial.print(": ");
      Serial.println(wateringScheduleTime[i]);
    }
  }
}

void UpdateSensorID(String data) {
  int _size = data.length() + 1;
  int i;
  EEPROM.write(SENSOR_ID_ADDRESS, 1);
  for (i = 1; i < _size; i++)
  {
    EEPROM.write(SENSOR_ID_ADDRESS + i, data[i - 1]);
  }
  EEPROM.write(SENSOR_ID_ADDRESS + _size, '\0'); //Add termination null character for String Data
  EEPROM.commit();
}

String GetSensorID() {
  int i, _size = EEPROM_SIZE + 1;
  char data[_size]; //Max 40 Bytes
  int len = 0;
  unsigned char k;
  k = EEPROM.read(SENSOR_ID_ADDRESS);
  if (k != 1) {
    return String("");
  }
  len++;
  while (k != '\0' && len < _size) //Read until null character
  {
    k = EEPROM.read(SENSOR_ID_ADDRESS + len);
    data[len - 1] = k;
    len++;
  }
  data[len - 1] = '\0';
  return String(data);
}
