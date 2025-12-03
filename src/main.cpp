#include <Arduino.h>
#include <SoftwareSerial.h>
#include <WiFiS3.h>
#include <TinyGPSPlus.h>

#define GPS_RX 4
#define GPS_TX 3

// Wi-Fi credentials
const char* ssid     = "<YOUR_SSID>";
const char* password = "<YOUR_PASSWORD>";
 
const char* host = "<YOUR_SERVER_URL>";
const int port   = 443; // HTTPS

TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);
WiFiSSLClient client;

// Forward declaration
void uploadGpsData(float longitude, float latitude);
void displayGPSInfo();

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600);

  while (!Serial) {
    ; // wait for Serial monitor
  }

  Serial.println("Connecting to WiFi...");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("WiFi status: ");
    Serial.println(WiFi.status());
    delay(500);
  }

  Serial.println("\n✅ Connected to WiFi!");
}

void loop() {
  // Feed GPS data into TinyGPS++
  while (gpsSerial.available()) {
    char c = gpsSerial.read();
    gps.encode(c);

    //see raw GPS data:
    Serial.write(c);
  }

  // Print updated info
  if (gps.location.isUpdated()) {
    displayGPSInfo();

    // Upload to backend
    uploadGpsData(gps.location.lng(), gps.location.lat());
  }

  delay(500);
}

void displayGPSInfo() {
  Serial.print(F("Location: "));
  if (gps.location.isValid()) {
    Serial.print(gps.location.lat(), 6);
    Serial.print(F(","));
    Serial.print(gps.location.lng(), 6);
  } else {
    Serial.print(F("INVALID"));
  }

  Serial.print(F("  Date/Time: "));
  if (gps.date.isValid()) {
    Serial.print(gps.date.month());
    Serial.print(F("/"));
    Serial.print(gps.date.day());
    Serial.print(F("/"));
    Serial.print(gps.date.year());
  } else {
    Serial.print(F("INVALID"));
  }

  Serial.print(F(" "));

  if (gps.time.isValid()) {
    if (gps.time.hour() < 10) Serial.print('0');
    Serial.print(gps.time.hour());
    Serial.print(':');

    if (gps.time.minute() < 10) Serial.print('0');
    Serial.print(gps.time.minute());
    Serial.print(':');

    if (gps.time.second() < 10) Serial.print('0');
    Serial.print(gps.time.second());
  } else {
    Serial.print(F("INVALID"));
  }

  Serial.println();
}

void uploadGpsData(float longitude, float latitude) {
  const char* endpoint = "/{SOME_ENDPOINT}";
  
  Serial.println("Uploading GPS data...");

  if (!client.connect(host, port)) {
    Serial.println("❌ Connection failed!");
    return;
  }

  String json = String("{\"lon\":") + longitude + ",\"lat\":" + latitude + "}";

  Serial.println("📡 Connecting to backend");

  if (client.connect(host, port)) {
    client.print(String("POST ") + endpoint + " HTTP/1.1\r\n");
    client.print(String("Host: ") + host + "\r\n");
    client.print("Content-Type: application/json\r\n");
    client.print(String("Content-Length: ") + json.length() + "\r\n");
    client.print("Connection: close\r\n\r\n");
    client.print(json);
  } else {
    Serial.println("❌ Connection failed!");
    return;
  }

  unsigned long timeout = millis();
  String response = "";

  while (client.connected() && millis() - timeout < 10000) {
    while (client.available()) {
      char c = client.read();
      response += c;
      timeout = millis();
    }
  }

  client.stop();

  Serial.println("📩 Full Server Response:");
  Serial.println("------------------------------------------------");
  Serial.println(response);
  Serial.println("------------------------------------------------");
  Serial.println("🔌 Disconnected.");
}