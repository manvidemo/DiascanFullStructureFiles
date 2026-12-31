#include <Wire.h>
#include <VL53L1X.h>

VL53L1X sensor;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(20, 21);
  sensor.setTimeout(500);
  
  initializeSensor();
}

void loop() {
  int distance = sensor.read();
  
  if (sensor.timeoutOccurred()) {
    Serial.println("Sensor lost! Trying to reconnect...");
    
    // Try to re-initialize the sensor without restarting the ESP32
    if (sensor.init()) {
      sensor.startContinuous(50);
      Serial.println("Sensor reconnected successfully!");
    } else {
      Serial.println("Still disconnected... check wires.");
    }
  } else {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" mm");
  }
  
  delay(100);
}

// Helper function to handle initial setup
void initializeSensor() {
  while (!sensor.init()) {
    Serial.println("Waiting for sensor connection...");
    delay(1000);
  }
  sensor.startContinuous(50);
  Serial.println("VL53L1X sensor initialized successfully!");
}
