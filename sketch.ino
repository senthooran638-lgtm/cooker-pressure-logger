#include <WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include <time.h>

const int SENSOR = 4, BUZZER = 5, LED = 6;
const float ALARM_BAR = 2.05;
const int HOLD_SEC = 30;
const char* TOPIC = "evm_ngl_7391/telemetry";

WiFiClient net;
PubSubClient mqtt(net);
int held = 0, count = 0;
size_t pos = 0;
bool netOn = true;
unsigned long lastRun = 0, lastSend = 0, lastTry = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  LittleFS.begin(true);
  WiFi.begin("Wokwi-GUEST", "", 6);
  configTime(19800, 0, "pool.ntp.org");
  mqtt.setServer("broker.hivemq.com", 1883);
  mqtt.setBufferSize(512);
}

void save(const char* m) {
  File f = LittleFS.open("/q.txt", FILE_APPEND);
  if (f && f.size() < 200000) { f.println(m); Serial.println("SAVED"); }
  else Serial.println("MEMORY FULL / ERROR");
  if (f) f.close();
}

void sendStored() {
  if (!LittleFS.exists("/q.txt")) return;
  File f = LittleFS.open("/q.txt", FILE_READ);
  f.seek(pos);
  String line = f.readStringUntil('\n');
  size_t next = f.position(), size = f.size();
  f.close();
  line.trim();
  if (mqtt.publish(TOPIC, line.c_str())) {
    Serial.println("SENT old");
    pos = next;
    if (pos >= size) { LittleFS.remove("/q.txt"); pos = 0; }
  }
}

void loop() {
  if (Serial.available()) {     // f = net cut, n = net on, r = new batch
    char k = Serial.read();
    if (k == 'f') { netOn = false; mqtt.disconnect(); Serial.println("NET CUT"); }
    if (k == 'n') { netOn = true; Serial.println("NET ON"); }
    if (k == 'r') { held = 0; Serial.println("NEW BATCH"); }
  }
  if (netOn && WiFi.status() == WL_CONNECTED && !mqtt.connected()
      && millis() - lastTry > 5000) {
    lastTry = millis();
    String id = "cooker_" + String(esp_random());
    mqtt.connect(id.c_str());
  }
  mqtt.loop();
  if (mqtt.connected() && millis() - lastSend > 300) { lastSend = millis(); sendStored(); }

  if (millis() - lastRun < 1000) return;
  lastRun = millis();

  float v = analogReadMilliVolts(SENSOR) / 1000.0;
  bool fault = v < 0.5;
  float bar = fault ? 0 : max((v - 0.66) / 2.64 * 10.0, 0.0);
  bool alarm = !fault && bar > ALARM_BAR;
  if (!fault && !alarm && bar >= 1.9 && held < HOLD_SEC) held++;
  bool done = held >= HOLD_SEC;

  digitalWrite(LED, alarm || done);
  if (alarm) tone(BUZZER, 1000);
  else if (done && millis() % 4000 < 2000) tone(BUZZER, 500);
  else noTone(BUZZER);

  if (++count < 5) return;
  count = 0;
  char when[30] = "";
  time_t now = time(nullptr);
  if (now > 1700000000) strftime(when, sizeof(when), "%Y-%m-%dT%H:%M:%S+05:30", localtime(&now));

  const char* status = fault ? "SENSOR_FAULT" : alarm ? "OVER_PRESSURE"
                     : done ? "HOLD_COMPLETE" : "RUNNING";
  char msg[320];
  snprintf(msg, sizeof(msg),
    "{\"device_id\":\"EDGE-COOKER-01\",\"machine_type\":\"STEAM_COOKER\","
    "\"timestamp\":\"%s\",\"status\":\"%s\",\"timer_set_sec\":%d,"
    "\"timer_remaining_sec\":%d,\"metrics\":{\"pressure_bar\":%.2f}}",
    when, status, HOLD_SEC, HOLD_SEC - held, bar);
  Serial.println(msg);
  if (LittleFS.exists("/q.txt") || !mqtt.connected() || !mqtt.publish(TOPIC, msg))
    save(msg);
}