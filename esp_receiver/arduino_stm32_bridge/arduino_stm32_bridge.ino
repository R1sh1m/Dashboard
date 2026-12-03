/*
 * Artemis STM32<->ESP32 UART Bridge (UART2)
 * Simple, robust version
 * 
 * Wiring (STM32 Black Pill → ESP32 NODEMCU):
 *   STM32 A11 (USART6_TX) → ESP32 GPIO16 (RX2)
 *   STM32 A12 (USART6_RX) ← ESP32 GPIO17 (TX2)
 *   STM32 GND             → ESP32 GND
 * 
 * Baud: 115200, 8N1
 */

#include <HardwareSerial.h>

HardwareSerial stm32Serial(2);

const int STM32_RX_PIN = GPIO_NUM_16;  // ESP32 RX2 ← STM32 TX (A11)
const int STM32_TX_PIN = GPIO_NUM_17;  // ESP32 TX2 → STM32 RX (A12)

unsigned long last_heartbeat = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  stm32Serial.begin(115200, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);
  
  Serial.println();
  Serial.println("========================================");
  Serial.println("  Artemis STM32<->ESP32 UART Bridge (UART2)");
  Serial.println("========================================");
  Serial.println("STM32 USART6 (A11/A12) -> ESP32 UART2 (GPIO16/17)");
  Serial.println("Baud: 115200, 8N1");
  Serial.println("Forwarding STM32 -> USB-CDC and USB-CDC -> STM32");
  Serial.println("========================================");
  Serial.println("Bridge ready.");
  Serial.println();
  
  last_heartbeat = millis();
}

void loop() {
  // Forward STM32 -> Laptop (USB-CDC) - non-blocking, one byte at a time
  if (stm32Serial.available()) {
    uint8_t c = stm32Serial.read();
    Serial.write(c);
  }
  
  // Forward Laptop -> STM32 - non-blocking, one byte at a time
  if (Serial.available()) {
    uint8_t c = Serial.read();
    stm32Serial.write(c);
  }
  
  // Heartbeat every 2 seconds
  if (millis() - last_heartbeat > 2000) {
    Serial.println("[HEARTBEAT] Bridge alive, UART2 listening...");
    last_heartbeat = millis();
  }
  
  delay(1);
}
