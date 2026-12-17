#include "gains_link.h"

#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFi.h>

#include "secrets.h"

// Topics, shared with gui/protocol.py
static const char* TOPIC_SET = "balancebot/pid/set";      // GUI -> robot (retained)
static const char* TOPIC_STATE = "balancebot/pid/state";  // robot -> GUI (retained)
static const char* TOPIC_STATUS = "balancebot/status";    // "online" / "offline"

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static Preferences prefs;  // flash storage, survives resets and power-off

static portMUX_TYPE gainsMux = portMUX_INITIALIZER_UNLOCKED;
static Gains latest = {0, 0, 0};
static bool fresh = false;

bool takeGains(Gains& out) {
  portENTER_CRITICAL(&gainsMux);
  bool isNew = fresh;
  if (isNew) out = latest;
  fresh = false;
  portEXIT_CRITICAL(&gainsMux);
  return isNew;
}

// Only the network task writes `latest`, so it can read it here without the lock.
static void publishState() {
  char msg[64];
  snprintf(msg, sizeof msg, "%.7g,%.7g,%.7g", latest.kp, latest.ki, latest.kd);
  mqtt.publish(TOPIC_STATE, msg, true);
}

static void onMessage(char* topic, byte* payload, unsigned int length) {
  char text[64];
  if (strcmp(topic, TOPIC_SET) != 0 || length >= sizeof text) return;
  memcpy(text, payload, length);
  text[length] = '\0';

  Gains g;
  if (!parseGains(text, g)) {
    Serial.printf("Ignored bad gains: %s\n", text);
    return;
  }
  // The broker resends its retained message on every connect, so only act on a change.
  if (!sameGains(g, latest)) {
    portENTER_CRITICAL(&gainsMux);
    latest = g;
    fresh = true;
    portEXIT_CRITICAL(&gainsMux);
    if (prefs.putBytes("gains", &g, sizeof g) != sizeof g) Serial.println("Could not save gains");
  }
  publishState();  // the GUI waits for this, changed or not
}

static void connectMqtt() {
  String id = "balancebot-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  // The last will makes the broker announce "offline" if the robot drops out.
  if (!mqtt.connect(id.c_str(), TOPIC_STATUS, 1, true, "offline")) {
    Serial.printf("MQTT connect failed, state %d\n", mqtt.state());
    return;
  }
  Serial.println("MQTT connected");
  mqtt.publish(TOPIC_STATUS, "online", true);
  publishState();
  mqtt.subscribe(TOPIC_SET, 1);
}

static void networkTask(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);

  uint32_t lastWifiTry = millis();
  uint32_t lastMqttTry = 0;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (millis() - lastWifiTry > 10000) {
        Serial.println("Waiting for Wi-Fi, retrying");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        lastWifiTry = millis();
      }
    } else {
      lastWifiTry = millis();
      if (!mqtt.connected() && millis() - lastMqttTry > 2000) {
        connectMqtt();
        lastMqttTry = millis();
      }
      mqtt.loop();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void startNetwork() {
  // Load before the network task exists, so loop() has gains without a broker.
  Gains stored;
  prefs.begin("pid");
  if (prefs.getBytes("gains", &stored, sizeof stored) == sizeof stored) {
    latest = stored;
    fresh = true;
  }
  // Core 0 runs the Wi-Fi stack; Arduino's loop() stays on core 1.
  xTaskCreatePinnedToCore(networkTask, "network", 6144, nullptr, 1, nullptr, 0);
}
