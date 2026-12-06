#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

const char* WIFI_SSID = "Satya__reddy_";
const char* WIFI_PASSWORD = "satya reddy";

// NodeMCU pin labels
#define DHT_PIN D4
#define DHT_TYPE DHT11
#define SOIL_PIN A0
#define RAIN_DO_PIN D5
#define I2C_SDA_PIN D2
#define I2C_SCL_PIN D1

// Adjust these after checking raw readings in Serial Monitor.
const int SOIL_DRY_RAW = 800;  // raw value in dry soil
const int SOIL_WET_RAW = 350;  // raw value in wet soil
const bool RAIN_ACTIVE_LOW = true;

DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
ESP8266WebServer server(80);

float temperatureC = NAN;
float humidityPct = NAN;
int soilRaw = 0;
int soilPct = 0;
bool raining = false;
String soilStatus = "Reading...";
String cropStatus = "Collecting readings";
unsigned long lastReadMs = 0;
const unsigned long READ_INTERVAL_MS = 2500;

const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#0b241b">
<title>AgriPulse | Crop Monitoring</title>
<style>
:root{--bg:#071710;--panel:#10271e;--panel2:#153328;--line:#284638;--text:#effaf2;--muted:#a2b9ab;--green:#63e69b;--lime:#b9f36a;--blue:#72c9ff;--amber:#ffd166;--red:#ff7777}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 15% 0%,#173c2b 0,transparent 38%),var(--bg);color:var(--text);font-family:Inter,ui-sans-serif,system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif}
.wrap{max-width:1180px;margin:auto;padding:24px 18px 38px}.top{display:flex;align-items:center;justify-content:space-between;gap:18px;margin-bottom:24px;flex-wrap:wrap}
.brand{display:flex;align-items:center;gap:13px}.logo{height:48px;width:48px;border-radius:16px;background:linear-gradient(135deg,#b9f36a,#43d58b);display:grid;place-items:center;color:#0b241b;font-size:25px;box-shadow:0 8px 28px #58dc8a2b}
.eyebrow{font-size:11px;letter-spacing:2px;text-transform:uppercase;color:var(--green);font-weight:800}.title{font-size:clamp(24px,4vw,34px);font-weight:800;letter-spacing:-1px;margin:3px 0}.sub{color:var(--muted);font-size:13px}
.statuspill{display:flex;align-items:center;gap:9px;padding:10px 14px;border:1px solid var(--line);border-radius:999px;background:#10271ebd;font-size:12px;color:var(--muted)}
.dot{width:8px;height:8px;background:var(--green);border-radius:50%;box-shadow:0 0 12px var(--green)}.dot.off{background:var(--red);box-shadow:none}
.hero{display:grid;grid-template-columns:1.4fr .8fr;gap:16px;margin-bottom:16px}
.heroMain,.heroSide,.card,.bottom{background:linear-gradient(145deg,#153629,#0d2119);border:1px solid var(--line);border-radius:22px;box-shadow:0 14px 35px #00000015}
.heroMain{padding:25px;position:relative;overflow:hidden}.heroMain:after{content:"";position:absolute;width:230px;height:230px;border-radius:50%;right:-65px;top:-100px;background:#64e69b0d;border:1px solid #64e69b16}
.heroLabel{color:var(--muted);font-size:13px}.heroValue{font-size:clamp(38px,6vw,62px);font-weight:850;letter-spacing:-3px;margin:10px 0 2px}.heroValue span{font-size:23px;color:var(--green);letter-spacing:0}.heroNote{font-size:13px;color:var(--muted);margin-top:10px}.heroSide{padding:23px;display:flex;flex-direction:column;justify-content:space-between;gap:20px}
.sideHead{font-size:12px;text-transform:uppercase;letter-spacing:1.5px;color:var(--muted)}.cropState{font-size:22px;font-weight:800;margin-top:9px}.stateDesc{font-size:12px;line-height:1.6;color:var(--muted);margin-top:8px}
.minirow{display:flex;justify-content:space-between;gap:12px;border-top:1px solid var(--line);padding-top:14px;font-size:12px;color:var(--muted)}.minirow b{color:var(--text)}
.grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px}.card{padding:19px;min-width:0}.cardTop{display:flex;justify-content:space-between;align-items:center;gap:8px}.icon{width:38px;height:38px;border-radius:13px;background:#203e30;display:grid;place-items:center;font-size:19px}.tag{font-size:10px;letter-spacing:.6px;text-transform:uppercase;padding:6px 8px;border-radius:999px;background:#254535;color:var(--green);white-space:nowrap}
.metric{font-size:32px;font-weight:800;letter-spacing:-1px;margin:18px 0 2px}.unit{font-size:14px;color:var(--muted);font-weight:600;letter-spacing:0}.label{font-size:13px;color:var(--muted)}.bar{height:7px;border-radius:99px;background:#294638;margin:17px 0 9px;overflow:hidden}.fill{height:100%;width:0;background:linear-gradient(90deg,var(--green),var(--lime));border-radius:99px;transition:width .5s}.cardFoot{display:flex;justify-content:space-between;gap:8px;font-size:11px;color:var(--muted)}.cardFoot strong{color:var(--text)}
.bottom{margin-top:16px;padding:22px}.sectionHead{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap;margin-bottom:14px}.sectionTitle{font-size:16px;font-weight:800}.sectionSub{font-size:12px;color:var(--muted);margin-top:4px}.readings{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}.reading{padding:14px;border:1px solid var(--line);border-radius:15px;background:#0b1e16}.readingTitle{font-size:11px;color:var(--muted);margin-bottom:7px}.readingValue{font-size:15px;font-weight:750}.alert{padding:13px 15px;border-radius:14px;background:#173b2a;border:1px solid #2e6748;color:#dfffe9;font-size:13px;line-height:1.5;margin-top:14px}.alert.warn{background:#3b2c16;border-color:#765a25;color:#ffe6a3}.alert.bad{background:#3a2020;border-color:#754040;color:#ffc6c6}
.footer{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;color:#829b8b;font-size:11px;margin-top:17px;padding:0 4px}.refresh{color:var(--green)}
@media(max-width:850px){.hero{grid-template-columns:1fr}.grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:480px){.wrap{padding:16px 12px 25px}.grid{gap:10px}.card{padding:14px}.metric{font-size:27px}.heroMain,.heroSide{padding:19px}.readings{grid-template-columns:1fr 1fr}.reading:last-child{grid-column:span 2}.statuspill{font-size:11px}}
</style>
</head>
<body>
<div class="wrap">
  <header class="top">
    <div class="brand"><div class="logo">🌱</div><div><div class="eyebrow">Smart Agriculture • IoT</div><div class="title">AgriPulse Dashboard</div><div class="sub">Live crop & field conditions</div></div></div>
    <div class="statuspill"><span id="dot" class="dot"></span><span id="connection">Connecting to device…</span></div>
  </header>
  <section class="hero">
    <div class="heroMain">
      <div class="heroLabel">Current field temperature</div>
      <div class="heroValue"><span id="temp">--</span><span> °C</span></div>
      <div class="heroNote">Air temperature monitored by the DHT11 sensor</div>
    </div>
    <div class="heroSide">
      <div><div class="sideHead">Field condition</div><div id="cropStatus" class="cropState">Waiting for readings</div><div id="cropDesc" class="stateDesc">Sensor information will appear here when the device connects.</div></div>
      <div class="minirow"><span>Last update</span><b id="updated">--</b></div>
      <div class="minirow"><span>Rain status</span><b id="rainMini">--</b></div>
    </div>
    
  </section>
  <section class="grid">
    <article class="card"><div class="cardTop"><div class="icon">💧</div><span class="tag">Air</span></div><div class="metric"><span id="humidity">--</span><span class="unit"> %</span></div><div class="label">Relative humidity</div><div class="bar"><div id="humidityBar" class="fill"></div></div><div class="cardFoot"><span>Moisture in air</span><strong id="humidityHint">--</strong></div></article>
    <article class="card"><div class="cardTop"><div class="icon">🌿</div><span id="soilTag" class="tag">Soil</span></div><div class="metric"><span id="soil">--</span><span class="unit"> %</span></div><div class="label">Estimated soil moisture</div><div class="bar"><div id="soilBar" class="fill"></div></div><div class="cardFoot"><span>Sensor raw value</span><strong id="soilRaw">--</strong></div></article>
    <article class="card"><div class="cardTop"><div class="icon">🌧️</div><span class="tag">Weather</span></div><div class="metric" id="rainMetric">--</div><div class="label">Rain sensor status</div><div class="bar"><div id="rainBar" class="fill"></div></div><div class="cardFoot"><span>Water detected</span><strong id="rainHint">--</strong></div></article>
    <article class="card"><div class="cardTop"><div class="icon">🌡️</div><span class="tag">Environment</span></div><div class="metric"><span id="tempSmall">--</span><span class="unit"> °C</span></div><div class="label">Temperature status</div><div class="bar"><div id="tempBar" class="fill"></div></div><div class="cardFoot"><span>Sensor</span><strong>DHT11</strong></div></article>
  </section>
  <section class="bottom">
    <div class="sectionHead"><div><div class="sectionTitle">Sensor diagnostics</div><div class="sectionSub">Raw values and interpretation from your connected hardware</div></div><div class="tag">Auto refresh • 2.5 sec</div></div>
    <div class="readings">
      <div class="reading"><div class="readingTitle">Soil sensor ADC</div><div id="diagRaw" class="readingValue">--</div></div>
      <div class="reading"><div class="readingTitle">Soil interpretation</div><div id="diagSoil" class="readingValue">--</div></div>
      <div class="reading"><div class="readingTitle">Rain digital input</div><div id="diagRain" class="readingValue">--</div></div>
    </div>
    <div id="alert" class="alert">Waiting for the first sensor update…</div>
  </section>
  <div class="footer"><span>AgriPulse • ESP8266 local web dashboard</span><span>Data refresh: <b class="refresh">2.5 seconds</b></span></div>
</div>
<script>
const $=id=>document.getElementById(id);
function setBar(id,value,max=100){$(id).style.width=Math.max(0,Math.min(100,(value/max)*100))+'%'}
function fmt(v,d=1){return v===null||v===undefined||Number.isNaN(Number(v))?'--':Number(v).toFixed(d)}
function update(d){
 $('dot').classList.remove('off');$('connection').textContent='Device connected';
 $('temp').textContent=fmt(d.temperature);$('tempSmall').textContent=fmt(d.temperature);
 $('humidity').textContent=fmt(d.humidity,0);$('soil').textContent=d.soilPct;
 $('soilRaw').textContent=d.soilRaw;$('diagRaw').textContent=d.soilRaw;
 $('diagSoil').textContent=d.soilStatus;$('soilTag').textContent=d.soilStatus;
 $('rainMetric').textContent=d.raining?'RAIN DETECTED':'NO RAIN';
 $('rainMini').textContent=d.raining?'Detected':'Not detected';
 $('rainHint').textContent=d.raining?'Water detected':'Plate dry';
 $('diagRain').textContent=d.rainDigital;
 $('cropStatus').textContent=d.cropStatus;$('cropDesc').textContent=d.cropDescription;
 $('updated').textContent=new Date().toLocaleTimeString();
 $('humidityHint').textContent=d.humidity>=70?'High':d.humidity>=40?'Moderate':'Low';
 setBar('humidityBar',d.humidity);setBar('soilBar',d.soilPct);
 setBar('rainBar',d.raining?100:0);setBar('tempBar',d.temperature,50);
 let a=$('alert');a.className='alert';
 if(d.raining){a.textContent='🌧️ Rain detected by the sensor. Check field drainage and avoid unnecessary irrigation.';a.classList.add('warn')}
 else if(d.soilPct<30){a.textContent='💧 Soil moisture is low. Check the soil and consider irrigation if suitable for your crop.';a.classList.add('warn')}
 else if(d.soilPct>85){a.textContent='⚠️ Soil moisture is very high. Check for waterlogging and drainage.';a.classList.add('warn')}
 else if(d.temperature>=35){a.textContent='🌡️ High temperature reading. Check crop-specific heat precautions and soil moisture.';a.classList.add('warn')}
 else{a.textContent='✅ Readings received. Conditions are being monitored; use crop-specific thresholds for farm decisions.'}
}
async function refresh(){
 try{const r=await fetch('/data',{cache:'no-store'});if(!r.ok)throw new Error('HTTP '+r.status);const d=await r.json();update(d)}
 catch(e){$('dot').classList.add('off');$('connection').textContent='Device offline';$('alert').className='alert bad';$('alert').textContent='Cannot reach the ESP8266. Check that this device and your browser are on the same Wi-Fi network.'}
}
refresh();setInterval(refresh,2500);
</script>
</body></html>
)rawliteral";

int getSoilPercent(int raw) {
  // Works whether raw value rises or falls as soil gets wetter.
  long pct = map(raw, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100);
  return constrain((int)pct, 0, 100);
}

void readSensors() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t)) temperatureC = t;
  if (!isnan(h)) humidityPct = h;

  soilRaw = analogRead(SOIL_PIN);
  soilPct = getSoilPercent(soilRaw);

  int rainDigital = digitalRead(RAIN_DO_PIN);
  raining = RAIN_ACTIVE_LOW ? (rainDigital == LOW) : (rainDigital == HIGH);

  if (soilPct < 30) soilStatus = "DRY";
  else if (soilPct < 65) soilStatus = "MODERATE";
  else soilStatus = "WET";

  if (raining) cropStatus = "Rain detected";
  else if (soilPct < 30) cropStatus = "Needs attention";
  else if (soilPct > 85) cropStatus = "Very wet soil";
  else cropStatus = "Monitoring normally";

  Serial.print("Temp C: "); Serial.print(temperatureC);
  Serial.print(" | Humidity: "); Serial.print(humidityPct);
  Serial.print(" | Soil raw: "); Serial.print(soilRaw);
  Serial.print(" | Soil %: "); Serial.print(soilPct);
  Serial.print(" | Rain digital: "); Serial.print(rainDigital);
  Serial.print(" | Rain: "); Serial.println(raining ? "YES" : "NO");
}

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (isnan(temperatureC) || isnan(humidityPct)) {
    lcd.print("DHT11 reading...");
  } else {
    lcd.print("T:");
    lcd.print(temperatureC, 0);
    lcd.print("C H:");
    lcd.print(humidityPct, 0);
    lcd.print("%");
  }

  lcd.setCursor(0, 1);
  lcd.print("S:");
  lcd.print(soilPct);
  lcd.print("% ");
  if (raining) lcd.print("RAIN");
  else lcd.print("NO RAIN");
}

String jsonNumber(float value, int decimals = 1) {
  if (isnan(value)) return "null";
  return String(value, decimals);
}

void handleData() {
  String desc;
  if (raining) desc = "Rain sensor has detected water on its plate.";
  else if (soilPct < 30) desc = "Soil reading is low; check whether irrigation is needed.";
  else if (soilPct > 85) desc = "Soil reading is high; check drainage and sensor calibration.";
  else desc = "No immediate threshold alert from the configured sensor readings.";

  int rainDigital = digitalRead(RAIN_DO_PIN);
  String json = "{";
  json += "\"temperature\":" + jsonNumber(temperatureC, 1) + ",";
  json += "\"humidity\":" + jsonNumber(humidityPct, 1) + ",";
  json += "\"soilRaw\":" + String(soilRaw) + ",";
  json += "\"soilPct\":" + String(soilPct) + ",";
  json += "\"soilStatus\":\"" + soilStatus + "\",";
  json += "\"raining\":" + String(raining ? "true" : "false") + ",";
  json += "\"rainDigital\":\"" + String(rainDigital == HIGH ? "HIGH" : "LOW") + "\",";
  json += "\"cropStatus\":\"" + cropStatus + "\",";
  json += "\"cropDescription\":\"" + desc + "\"";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(RAIN_DO_PIN, INPUT);
  dht.begin();

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("AgriPulse Crop");
  lcd.setCursor(0, 1);
  lcd.print("Starting WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Dashboard URL: http://");
    Serial.println(WiFi.localIP());
    lcd.clear();
    lcd.print("WiFi connected");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
  } else {
    // Local access point fallback if the router credentials fail.
    WiFi.mode(WIFI_AP);
    WiFi.softAP("AgriPulse-ESP8266", "CropMonitor26");
    Serial.println("Wi-Fi router not connected.");
    Serial.print("Connect to AP AgriPulse-ESP8266, then open http://");
    Serial.println(WiFi.softAPIP());
    lcd.clear();
    lcd.print("AP: AgriPulse");
    lcd.setCursor(0, 1);
    lcd.print("192.168.4.1");
  }

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", DASHBOARD_HTML);
  });
  server.on("/data", HTTP_GET, handleData);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found. Open the dashboard at /");
  });
  server.begin();

  readSensors();
  updateLCD();
  lastReadMs = millis();
}

void loop() {
  server.handleClient();

  if (millis() - lastReadMs >= READ_INTERVAL_MS) {
    lastReadMs = millis();
    readSensors();
    updateLCD();
  }
}