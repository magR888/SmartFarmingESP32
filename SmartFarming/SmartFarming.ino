#include <Essential.h>

void setup() {
  Serial.begin(115200);
  analogSetAttenuation(ADC_11db);
  WiFi.begin(ssid, password);
  EEPROM.begin(EEPROM_SIZE);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  
  GetConfig();
  PrintConfig();
  delay(500);

  // Init and get the time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  xTaskCreatePinnedToCore(
    LocalSystem,   /* Task function. */
    "LocalSystem",     /* name of task. */
    10000,       /* Stack size of task */
    NULL,        /* parameter of the task */
    1,           /* priority of the task */
    &localSystem,      /* Task handle to keep track of created task */
    0);          /* pin task to core 0 */                  
  delay(500);
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n'); // Read command until newline
    if (command == "config") {
      PrintConfig();
    }
    else if (command.length() >= 36) {
      sensorId = command;
      UpdateSensorID(sensorId);
      Serial.print("EEPROM update, Sensor ID: ");
      Serial.println(sensorId);
    }
  }
  
  if ((millis() - lastTime) > timerDelay) {
    if (WiFi.status() == WL_CONNECTED){
      if (sensorId.length() >= 36) {
        configPath.replace("[SENSORID]", sensorId);
        DeserializeJSONConfig(httpGETRequest(configPath));
        UpdateSetting();
        String res = httpPOSTRequest(soilMoisturePath, GetSoilMoisturePOSTData());
        Serial.println(res);
      }
      else {
        Serial.println("Sensor ID not set");
      }
    }
    else {
      Serial.println("WiFi Disconnected");
    }
    WateringCheck();
    lastTime = millis();
  }
}
