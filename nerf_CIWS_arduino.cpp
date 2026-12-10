// Minimal ESP32 test sketch for the CIWS sender app.
// No motors, no MOSFET: only the board's built-in LED stands in for "fire".
//
// Protocol (UDP, port 4210):
//   phone -> ESP32 : "H\n"                      heartbeat; we reply "PONG\n"
//   phone -> ESP32 : "T,<pan>,<tilt>,<fire>\n"  pan/tilt -1..1, fire 0/1

#include <WiFi.h>
#include <WiFiUdp.h>

const char* WIFI_SSID = "YOUR_HOTSPOT_NAME";
const char* WIFI_PASS = "YOUR_HOTSPOT_PASSWORD";
const uint16_t UDP_PORT = 4210;
const int LED_PIN = 2;               // built-in LED on most ESP32 dev boards
const unsigned long FAILSAFE_MS = 500;

WiFiUDP udp;
unsigned long lastPacketMs = 0;
bool timedOut = true;

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());   // type this into the app
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  connectWifi();
  udp.begin(UDP_PORT);
  Serial.printf("Listening on UDP %u\n", UDP_PORT);
}

void loop() {
  // Reconnect if the WiFi drops
  if (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, LOW);
    connectWifi();
    udp.begin(UDP_PORT);
  }

  int size = udp.parsePacket();
  if (size > 0) {
    char buf[64];
    int len = udp.read(buf, sizeof(buf) - 1);
    if (len < 0) len = 0;
    buf[len] = 0;
    lastPacketMs = millis();
    timedOut = false;

    if (buf[0] == 'H') {
      udp.beginPacket(udp.remoteIP(), udp.remotePort());
      udp.print("PONG\n");
      udp.endPacket();
    } else if (buf[0] == 'T') {
      float pan, tilt;
      int fire;
      if (sscanf(buf, "T,%f,%f,%d", &pan, &tilt, &fire) == 3) {
        digitalWrite(LED_PIN, fire ? HIGH : LOW);
        Serial.printf("pan=%.3f tilt=%.3f fire=%d\n", pan, tilt, fire);
      }
    }
  }

  // Failsafe: no packets for 500 ms -> everything off
  if (!timedOut && millis() - lastPacketMs > FAILSAFE_MS) {
    timedOut = true;
    digitalWrite(LED_PIN, LOW);
    Serial.println("FAILSAFE: no packets, outputs off");
  }
}