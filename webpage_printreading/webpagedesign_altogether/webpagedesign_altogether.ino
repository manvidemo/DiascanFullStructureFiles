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

  // Initialize I2C for your distance sensor (SDA = 21, SCL = 20)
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
  server.on("/camera-test", handleCameraTest);
  server.begin();
  Serial.println("HTTP server started!");
}

void loop() {
  // Continuously read the sensor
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

  // Build the HTML response
  String html = "<!DOCTYPE html>";
  html += "<html lang='en'>";
  html += "<head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Diascan Dashboard</title>";
  html += "<style>";
  html += "* { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif; }";
  html += "body { background-color: #f4f7f9; color: #1e293b; display: flex; flex-direction: column; min-height: 100vh; overflow-x: hidden; }";
  
  // Navbar with gradient
  html += ".navbar { width: 100%; height: 55px; background: linear-gradient(135deg, #3b82f6, #8b5cf6); display: flex; align-items: center; padding: 0 20px; }";
  html += ".navbar-title { color: #ffffff; font-size: 1.25rem; font-weight: 800; letter-spacing: 1px; }";
  
  // Main container
  html += ".app-container { flex: 1; width: 100%; background-color: #ffffff; display: flex; flex-direction: column; align-items: center; padding: 20px; position: relative; }";
  
  // Diagnosis banner
  html += ".diagnosis-banner { background-color: #eff6ff; border: 2px solid #3b82f6; border-radius: 30px; text-align: center; padding: 6px 24px; margin-bottom: 15px; font-weight: 800; font-size: 1.35rem; color: #1d4ed8; letter-spacing: 1.5px; width: fit-content; }";
  
  // Output box: 100% width on mobile, scales back to 50% on laptop screens (min-width: 768px)
  html += ".output-box-container { width: 100%; flex: 1; background-color: #eef2f7; border: 1px solid #cbd5e1; border-radius: 12px; display: flex; flex-direction: column; position: relative; overflow: hidden; margin-bottom: 20px; transition: all 0.25s ease-in-out; min-height: 300px; }";
  html += "@media (min-width: 768px) { .output-box-container { width: 50% !important; min-width: 320px; } }";
  
  // Maximized state (adapts for desktop vs mobile)
  html += ".output-box-container.maximized { position: fixed !important; top: 10px !important; bottom: 10px !important; left: 10px !important; right: 10px !important; width: auto !important; height: auto !important; max-width: none !important; z-index: 9999; box-shadow: 0 25px 50px rgba(0,0,0,0.3); }";
  html += "@media (min-width: 768px) { .output-box-container.maximized { left: 240px !important; right: 240px !important; } }";

  html += ".fullscreen-toggle { position: absolute; top: 10px; right: 15px; background: none; border: none; cursor: pointer; color: #64748b; font-size: 1.2rem; z-index: 2; }";
  html += ".fullscreen-toggle:hover { color: #1e293b; }";
  
  // Scrollable content area
  html += ".scrollable-content { flex: 1; overflow-y: auto; padding: 20px; display: flex; flex-direction: column; gap: 12px; }";
  
  html += ".sensor-card { background: white; border: 1px solid #cbd5e1; padding: 15px; border-radius: 8px; text-align: center; box-shadow: 0 1px 3px rgba(0,0,0,0.05); }";
  html += ".metric-value { font-size: 1.5rem; font-weight: bold; color: #2563eb; margin-top: 5px; }";
  html += "</style>";
  html += "</head>";
  html += "<body>";
  
  // Top navbar
  html += "<nav class='navbar'><div class='navbar-title'>DIASCAN</div></nav>";

  // Main app container
  html += "<div class='app-container'>";
  
  // Diagnosis banner
  html += "<div class='diagnosis-banner'>DIAGNOSIS</div>";
  
  // Output box with maximize toggle
  html += "<div class='output-box-container' id='outputBox'>";
  html += "<button class='fullscreen-toggle' title='Toggle Maximize' onclick='toggleMaximize()'>&#x26F6;</button>";
  
  html += "<div class='scrollable-content'>";
  // Live distance reading card
  html += "<div class='sensor-card'>";
  html += "<div>Live Distance Target</div>";
  html += "<div class='metric-value'>" + String(distanceCM) + " cm</div>";
  html += "<div style='color: #64748b; font-size: 0.85rem; margin-top: 4px;'>(" + String(currentDistanceMM) + " mm)</div>";
  html += "</div>";
  
  html += "</div>"; // End scrollable-content
  html += "</div>"; // End output-box-container
  html += "</div>"; // End app-container

  // JavaScript for maximize toggle
  html += "<script>";
  html += "function toggleMaximize() {";
  html += "  var box = document.getElementById('outputBox');";
  html += "  box.classList.toggle('maximized');";
  html += "}";
  html += "</script>";

  html += "</body>";
  html += "</html>";

  server.send(200, "text/html", html);
}

void handleCameraTest() {
  String html = "<!DOCTYPE html>";
  html += "<html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>DIASCAN Camera Test</title>";
  html += "</head><body>";

  html += "<h2>DIASCAN Camera Diagnostic</h2>";
  html += "<p id='secure'>Checking secure context...</p>";
  html += "<p id='api'>Checking camera API...</p>";
  html += "<p id='result'>Waiting for camera test...</p>";
  html += "<video id='video' autoplay playsinline style='width:100%; max-width:400px;'></video>";

  html += "<script>";
  html += "document.getElementById('secure').textContent = 'Secure context: ' + window.isSecureContext;";
  html += "document.getElementById('api').textContent = 'Camera API: ' + !!(navigator.mediaDevices && navigator.mediaDevices.getUserMedia);";

  html += "async function testCamera() {";
  html += "try {";
  html += "const stream = await navigator.mediaDevices.getUserMedia({video:true});";
  html += "document.getElementById('video').srcObject = stream;";
  html += "document.getElementById('result').textContent = 'Camera working!';";
  html += "} catch (error) {";
  html += "document.getElementById('result').textContent = 'Camera error: ' + error.name + ' - ' + error.message;";
  html += "}";
  html += "}";

  html += "if (navigator.mediaDevices && navigator.mediaDevices.getUserMedia) { testCamera(); }";
  html += "</script>";

  html += "</body></html>";

  server.send(200, "text/html", html);
}