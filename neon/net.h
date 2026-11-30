// WiFi in a background task: on boot and every 30 minutes it connects, sets
// the clock, fetches the weather (Open-Meteo, no account needed) and switches
// the radio off again. Drawing never waits on it.
#pragma once
#include <HTTPClient.h>

struct Weather {
  bool ok = false;
  float temp = 0, tmax = 0, tmin = 0;
  int code = 0;          // WMO weather code
  bool isDay = true;
  uint32_t atMs = 0;     // millis() when fetched
};
Weather wx;              // written by the net task, read by the clock face
volatile bool netBusy = false;

static float jsonNum(const String &s, int from, const char *key) {
  int k = s.indexOf(key, from);
  if (k < 0) return NAN;
  k += strlen(key);
  while (k < (int)s.length() && (s[k] == ':' || s[k] == '[' || s[k] == ' ')) k++;
  return s.substring(k).toFloat();
}

static bool fetchWeather() {
  if (strlen(WEATHER_LAT) == 0) return false;
  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + WEATHER_LAT +
               "&longitude=" + WEATHER_LON +
               "&current=temperature_2m,weather_code,is_day"
               "&daily=temperature_2m_max,temperature_2m_min&forecast_days=1&timezone=auto";
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(url)) return false;
  int code = http.GET();
  if (code != 200) { Serial.printf("weather: HTTP %d\n", code); http.end(); return false; }
  String body = http.getString();
  http.end();
  int cur = body.indexOf("\"current\":{");
  int day = body.indexOf("\"daily\":{");
  if (cur < 0 || day < 0) return false;
  Weather w;
  w.temp = jsonNum(body, cur, "\"temperature_2m\"");
  w.code = (int)jsonNum(body, cur, "\"weather_code\"");
  w.isDay = jsonNum(body, cur, "\"is_day\"") > 0.5f;
  w.tmax = jsonNum(body, day, "\"temperature_2m_max\"");
  w.tmin = jsonNum(body, day, "\"temperature_2m_min\"");
  if (isnan(w.temp)) return false;
  w.ok = true; w.atMs = millis();
  wx = w;
  Serial.printf("weather: %.1fC code %d day %d (%.0f-%.0f)\n", w.temp, w.code, w.isDay, w.tmin, w.tmax);
  return true;
}

static void netTask(void *) {
  for (;;) {
    bool good = false;
    if (strlen(WIFI_SSID) > 0) {
      netBusy = true;
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      for (int i = 0; i < 150 && WiFi.status() != WL_CONNECTED; i++) vTaskDelay(pdMS_TO_TICKS(100));
      if (WiFi.status() == WL_CONNECTED) {
        configTzTime(TIME_ZONE, "pool.ntp.org", "time.google.com");
        for (int i = 0; i < 80 && time(nullptr) < 1700000000; i++) vTaskDelay(pdMS_TO_TICKS(100));
        if (time(nullptr) > 1700000000) { timeSynced = true; good = true; }
        fetchWeather();
      } else Serial.println("wifi: could not connect");
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      netBusy = false;
    }
    // every 30 minutes; sooner if that attempt failed
    vTaskDelay(pdMS_TO_TICKS(good ? 30 * 60000 : 3 * 60000));
  }
}

void netBegin() {
  xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);
}
