
#include <WiFi.h>
#include <WebServer.h>

// DIASCAN Wi-Fi network
const char* ssid = "DiaScan-Network";
const char* password = "";

WebServer server(80);

void handleTest() {
  Serial.println("REQUEST RECEIVED FROM WEBPAGE");

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", "DIASCAN CONNECTION SUCCESS");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Starting DIASCAN test...");

  WiFi.softAP(ssid, password);

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/test", HTTP_GET, handleTest);

  server.begin();

  Serial.println("HTTP server started!");
  Serial.println("Waiting for requests...");
}

void loop() {
  server.handleClient();
}
