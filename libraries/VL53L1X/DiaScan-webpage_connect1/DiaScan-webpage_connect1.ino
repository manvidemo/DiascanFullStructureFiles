#include <WiFi.h>

const char* ssid = "DiaScan-Network";
const char* password = "password123";

WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("\n--- Starting DiaScan Access Point ---");
  
  // Start Access Point with default 192.168.4.1
  WiFi.softAP(ssid, password);

  Serial.print("Server active at IP: ");
  Serial.println(WiFi.softAPIP());

  server.begin();
  Serial.println("HTTP Server is listening on Port 80!");
}

void loop() {
  WiFiClient client = server.available();

  if (client) {
    Serial.println("\n*** NEW CLIENT CONNECTED! ***");
    
    // Send HTTP Headers
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    
    // Send Dashboard Page
    client.println("<!DOCTYPE html><html>");
    client.println("<head><title>DiaScan Dashboard</title></head>");
    client.println("<body style='text-align:center; font-family:sans-serif;'>");
    client.println("<h1>DiaScan Prototype Dashboard</h1>");
    client.println("<p style='color:green;'><b>Status: Connected Successfully!</b></p>");
    client.println("</body></html>");
    
    delay(10);
    client.stop();
    Serial.println("Client disconnected.");
  }
}