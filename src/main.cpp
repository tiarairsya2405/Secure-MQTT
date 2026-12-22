/*
 * Papan Kejadian Suara via MQTT (BROKER PRIVAT + AUTENTIKASI)
 * ESP32 + KY-037 + MAX7219
 * - PUBLISH kejadian suara ke topic .../suara
 * - SUBSCRIBE perintah LED di topic .../led (isi "STAR" atau "OFF")
 *
 * Sambungan:
 * KY-037  : DO -> GPIO21, VCC -> 3V3, GND -> GND
 * MAX7219 : DIN -> GPIO23, CLK -> GPIO18, CS -> GPIO5, VCC -> VIN(5V), GND -> GND
 */
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <LedControl.h>
#include "secrets.example.h"    // nama berkas secrets.h      

#define SOUND_PIN 21
LedControl lc = LedControl(23, 18, 5, 1); // DIN, CLK, CS, jumlah modul

// broker memakai IP laptop (dari secrets.h), bukan broker publik
const int PORT = 1883;

const char* TOPIC_SUARA = "polibatam/if316/3312501014/suara"; // ESP32 -> web
const char* TOPIC_LED   = "polibatam/if316/3312501014/led";   // web -> ESP32

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

byte bintang[8] = {
  0b10011001, 0b01011010, 0b00111100, 0b11111111,
  0b11111111, 0b00111100, 0b01011010, 0b10011001
};

volatile int nPulsa = 0;
volatile bool nyala = false;
bool manual = false;
int jumlah = 0;
unsigned long tNyala = 0;
const unsigned long LAMA_NYALA = 1000;

void IRAM_ATTR isrSuara() { if (!nyala) { nPulsa++; nyala = true; } }
void tampilBintang() { lc.shutdown(0, false); for (int b = 0; b < 8; b++) lc.setRow(0, b, bintang[b]); }
void padam() { lc.clearDisplay(0); lc.shutdown(0, true); }

void onPesan(char* topic, byte* payload, unsigned int len) {
  String pesan;
  for (unsigned int i = 0; i < len; i++) pesan += (char)payload[i];
  Serial.printf("Perintah masuk: %s\n", pesan.c_str());
  if (pesan == "STAR") { manual = true; tampilBintang(); }
  else if (pesan == "OFF") { manual = false; padam(); }
}

void konekMQTT() {
  while (!mqtt.connected()) {
    String id = "esp32-" + String(random(0xffff), HEX);
    if (mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS)) {
      mqtt.subscribe(TOPIC_LED);
      Serial.println("MQTT tersambung (terautentikasi)");
    } else {
      // state 5 = ditolak (user/password salah)
      Serial.printf("Gagal konek, kode=%d. Coba lagi...\n", mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SOUND_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SOUND_PIN), isrSuara, RISING);
  lc.setIntensity(0, 8); padam();

  WiFi.begin(WIFI_SSID, WIFI_PASS);       //nama variabel dari secrets.h
  Serial.print("Konek WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(400); Serial.print("."); }
  Serial.print("\nIP: "); Serial.println(WiFi.localIP());

  WiFi.config(WiFi.localIP(), WiFi.gatewayIP(), WiFi.subnetMask(),
              IPAddress(8, 8, 8, 8), IPAddress(1, 1, 1, 1));

  mqtt.setServer(BROKER_IP, PORT);       
  mqtt.setCallback(onPesan);
}

void loop() {
  if (!mqtt.connected()) konekMQTT();
  mqtt.loop();

  if (nPulsa != jumlah) {
    jumlah = nPulsa;
    tNyala = millis();
    tampilBintang();
    String body = "{\"suara\":true,\"jumlah\":" + String(jumlah) + "}";
    mqtt.publish(TOPIC_SUARA, body.c_str());
    Serial.printf("Publish -> %s\n", body.c_str());
  }
  if (nyala && nPulsa == jumlah && millis() - tNyala >= LAMA_NYALA) {
    if (!manual) padam();
    delay(200); nyala = false;
  }
}