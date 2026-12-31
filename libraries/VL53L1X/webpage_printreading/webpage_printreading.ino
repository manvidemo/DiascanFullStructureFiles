#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <VL53L1X.h>

// Wi-Fi Access Point Credentials
const char* ssid = "DiaScan-Network";
const char* password = ""; // Open network

WebServer server(80);
VL53L1X sensor;

// Variable to store the latest distance reading
int currentDistanceMM = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Initialize I2C for your distance sensor (SDA = 21, SCL = 20 based on your board layout)
  Wire.begin(20, 21);

  sensor.setTimeout(500);
  if (!sensor.init()) {
    Serial.println("Failed to detect and initialize VL53L1X sensor!");
  } else {
    sensor.startContinuous(50); // Take a measurement every 50ms
    Serial.println("VL53L1X sensor initialized successfully!");
  }

  // Set up ESP32 as a local Wi-Fi Access Point
  Serial.println("Setting up Access Point...");
  WiFi.softAP(ssid, password);

  IPAddress local_ip(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(local_ip, gateway, subnet);

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  // Web server route
  server.on("/", handleRoot);
  server.begin();
  Serial.println("HTTP server started!");
}

void loop() {
  // Continuously read the sensor so we always have the latest value ready
  int distance = sensor.read();
  if (!sensor.timeoutOccurred()) {
    currentDistanceMM = distance;
  }

  // Handle incoming browser requests
  server.handleClient();
}

void handleRoot() {
  // Read distance in centimeters for cleaner UI reading
  float distanceCM = currentDistanceMM / 10.0;

  // Build the HTML response dynamically, inserting the live distance value
  String html = "<!DOCTYPE html>";
  html += "<html>";
  html += "<head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>DiaScan Dashboard</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; text-align: center; background-color: #f4f4f9; margin-top: 50px; }";
  html += "h1 { color: #333; }";
  html += ".card { background: white; padding: 20px; margin: 20px auto; width: 80%; max-width: 400px; border-radius: 10px; box-shadow: 0px 4px 8px rgba(0,0,0,0.1); }";
  html += ".metric { font-size: 32px; font-weight: bold; color: #007BFF; margin: 10px 0; }";
  html += ".btn { background-color: #28a745; color: white; padding: 12px 25px; font-size: 16px; border: none; border-radius: 8px; cursor: pointer; margin-top: 15px; }";
  html += ".btn:active { background-color: #218838; }";
  html += "</style>";
  html += "</head>";
  html += "<body>";
  html += "<h1>DiaScan Diagnostic Dashboard</h1>";
  
  html += "<div class='card'>";
  html += "<p>Live Target Distance</p>";
  html += "<div class='metric'>" + String(distanceCM) + " cm</div>";
  html += "<p style='color: gray; font-size: 14px;'>(" + String(currentDistanceMM) + " mm)</p>";
  html += "<button class='btn' onclick='location.reload()'>Refresh Reading</button>";
  html += "</div>";

  html += "</body>";
  html += "</html>";

  server.send(200, "text/html", html);
}
