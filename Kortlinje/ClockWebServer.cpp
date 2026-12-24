#include "ClockWebServer.h"
#include <WiFi.h>

ClockWebServer::ClockWebServer(ClockSettings& settings)
  : settings_(settings) {}

static String escapeHtml(const String& s) {
  String r;
  for (size_t i = 0; i < s.length(); ++i) {
    switch (s[i]) {
      case '&': r += F("&amp;"); break;
      case '<': r += F("&lt;"); break;
      case '>': r += F("&gt;"); break;
      case '"': r += F("&quot;"); break;
      case '\'': r += F("&#39;"); break;
      default: r += s[i]; break;
    }
  }
  return r;
}

bool ClockWebServer::begin(const char* apPassword) {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP("KORTLINJE-SETUP", apPassword)) return false;
  server_.on("/", HTTP_GET, [this] {
    page();
  });
  server_.on("/save", HTTP_POST, [this] {
    save();
  });
  server_.onNotFound([this] {
    server_.sendHeader("Location", "/", true);
    server_.send(302);
  });
  server_.begin();
  return true;
}
void ClockWebServer::update() {
  server_.handleClient();
}
bool ClockWebServer::restartRequested() const {
  return restart_;
}

void ClockWebServer::page() {
  String html;
  html.reserve(6000);
  html = R"HTML(<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>KORTLINJE Setup</title>
<style>
:root{font-family:system-ui,Arial;color-scheme:dark}
body{margin:0;background:#111827;color:#f3f4f6;padding:22px}
main{max-width:440px;margin:auto;background:#1f2937;border-radius:18px;padding:24px;box-shadow:0 12px 40px #0005}
h1{margin:0;font-size:26px}h2{font-size:16px;margin:26px 0 12px;border-top:1px solid #374151;padding-top:20px}
p{color:#9ca3af;font-size:13px}label{display:block;margin:14px 0 5px;font-size:13px}
input,select{box-sizing:border-box;width:100%;border:1px solid #4b5563;border-radius:9px;padding:12px;background:#111827;color:white;font-size:16px}
.grid{display:grid;grid-template-columns:2fr 1fr;gap:12px}
button{width:100%;margin-top:24px;padding:14px;border:0;border-radius:10px;background:#60a5fa;color:#0b1220;font-weight:700;font-size:16px}
small{color:#9ca3af}.lang{display:flex;gap:16px}
.lang label{display:flex;gap:5px;align-items:center}.lang input{width:auto}
</style></head><body><main><h1>KORTLINJE</h1><p data-ru="Настройка часов" data-en="Clock configuration">Настройка часов</p>
<form action="/save" method="post">
<h2 data-ru="Сеть Wi-Fi" data-en="Wi-Fi network">Сеть Wi-Fi</h2>
<label>SSID</label><input name="ssid" maxlength="32" required value=")HTML";
  html += escapeHtml(settings_.ssid);
  html += R"HTML(">
<label data-ru="Пароль Wi-Fi (пусто = не менять)" data-en="Wi-Fi password (blank = unchanged)">Пароль Wi-Fi (пусто = не менять)</label>
<input name="password" type="password" maxlength="63" autocomplete="new-password" placeholder="••••••••">
<h2 data-ru="Время" data-en="Time">Время</h2>
<label data-ru="Часовой пояс" data-en="Time zone">Часовой пояс</label>
<select name="timezone">)HTML";
  const char* zones[] = { "Europe/Kaliningrad", "Europe/Moscow", "Europe/Helsinki", "UTC" };
  for (const char* z : zones) {
    html += "<option value=\"";
    html += z;
    html += "\"";
    if (settings_.timezone == z) html += " selected";
    html += ">";
    html += z;
    html += "</option>";
  }
  html += R"HTML(</select><p data-ru="Время синхронизируется по NTP при подключении к Wi-Fi." data-en="Time is synchronized via NTP when Wi-Fi is connected.">Время синхронизируется по NTP при подключении к Wi-Fi.</p>
<h2>OpenWeatherMap</h2><label>API Key <small data-ru="(пусто = не менять)" data-en="(blank = unchanged)">(пусто = не менять)</small></label>
<input name="apiKey" type="password" maxlength="128" autocomplete="new-password" placeholder="••••••••">
<div class="grid"><div><label>City</label><input name="city" maxlength="80" value=")HTML";
  html += escapeHtml(settings_.city);
  html += R"HTML("></div><div><label>Country Code</label><input name="countryCode" maxlength="2" value=")HTML";
  html += escapeHtml(settings_.countryCode);
  html += R"HTML("></div></div>
<h2 data-ru="Язык интерфейса" data-en="Interface language">Язык интерфейса</h2>
<div class="lang"><label><input type="radio" name="language" value="RU")HTML";
  if (settings_.language != "EN") html += " checked";
  html += R"HTML(> Русский</label><label><input type="radio" name="language" value="EN")HTML";
  if (settings_.language == "EN") html += " checked";
  html += R"HTML(> English</label></div>
<button type="submit" data-ru="Сохранить настройки" data-en="Save settings">Сохранить настройки</button>
</form></main><script>
function applyLang(){
 const en=document.querySelector('input[name="language"]:checked').value==='EN';
 document.documentElement.lang=en?'en':'ru';
 document.querySelectorAll('[data-ru]').forEach(e=>e.textContent=e.dataset[en?'en':'ru']);
}
document.querySelectorAll('input[name="language"]').forEach(e=>e.addEventListener('change',applyLang));
applyLang();
</script></body></html>)HTML";
  server_.send(200, "text/html; charset=utf-8", html);
}

void ClockWebServer::save() {
  if (!server_.hasArg("ssid") || !server_.hasArg("timezone")) {
    server_.send(400, "text/plain", "Missing required fields");
    return;
  }
  String ssid = server_.arg("ssid"), tz = server_.arg("timezone");
  if (ssid.isEmpty() || ssid.length() > 32) {
    server_.send(400, "text/plain", "Invalid SSID");
    return;
  }
  if (tz != "Europe/Kaliningrad" && tz != "Europe/Moscow" && tz != "Europe/Helsinki" && tz != "UTC") {
    server_.send(400, "text/plain", "Invalid timezone");
    return;
  }
  String lang = server_.arg("language");
  if (lang != "RU" && lang != "EN") {
    server_.send(400, "text/plain", "Invalid language");
    return;
  }
  String pw = server_.arg("password"), key = server_.arg("apiKey");
  if (pw.length() > 63 || key.length() > 128) {
    server_.send(400, "text/plain", "Invalid secret length");
    return;
  }
  String country = server_.arg("countryCode");
  country.trim();
  country.toUpperCase();
  if (country.length() != 2 || !isAlpha(country[0]) || !isAlpha(country[1])) {
    server_.send(400, "text/plain", "Country Code must be 2 letters");
    return;
  }
  settings_.ssid = ssid;
  if (!pw.isEmpty()) settings_.password = pw;
  settings_.timezone = tz;
  if (!key.isEmpty()) settings_.apiKey = key;
  settings_.city = server_.arg("city");
  settings_.countryCode = country;
  settings_.language = lang;
  settings_.save();
  server_.send(200, "text/html; charset=utf-8",
               lang == "RU" ? "<meta charset='utf-8'><h2>Настройки сохранены</h2><p>Часы перезагрузятся.</p>"
                            : "<meta charset='utf-8'><h2>Settings saved</h2><p>The clock will restart.</p>");
  restart_ = true;
}
