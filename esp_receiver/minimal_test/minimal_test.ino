/*
 * Minimal ESP32 serial test
 */
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32 MINIMAL TEST - Hello!");
  Serial.println("If you see this, serial output works.");
}

void loop() {
  Serial.println("Heartbeat: " + String(millis()));
  delay(2000);
}
