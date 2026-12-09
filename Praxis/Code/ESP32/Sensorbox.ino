#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME680.h>
#include <Adafruit_ADXL345_U.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <driver/i2s_std.h>
#include <esp_system.h>
#include <math.h>
#include "dashboard.h"

// Arduino-ESP32 3.3.11 / ESP32-C6; all numbers are GPIO numbers.
constexpr int SDA_PIN=19, SCL_PIN=20, ONE_WIRE_PIN=3, BAT_PIN=0;
constexpr float BAT_DIVIDER=2.0f, BAT_CALIBRATION=1.0f;
constexpr uint32_t AP_LIFETIME=600000, CONNECT_TIMEOUT=20000;
WebServer server(80);
DNSServer dns;
Preferences prefs;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
Adafruit_BME680 bme(&Wire);
Adafruit_ADXL345_Unified adxl(345);
OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature ds(&oneWire);
DeviceAddress dsAddress;
i2s_chan_handle_t mic=nullptr;
bool oledOK=false,bmeOK=false,adxlOK=false,dsOK=false,micOK=false;
bool apActive=false,trying=false,candidate=false;
bool apExpired=false;
uint32_t connectAt=0,apAt=0,disconnectAt=0,closeAPAt=0;
String apName,apPassword,csrf,portalMessage="WLAN-Zugangsdaten eingeben.";
struct Credentials { char ssid[33]; char password[64]; } saved={},pending={};
void connectTo(const Credentials &c,bool trial);
float temperature=NAN,humidity=NAN,pressure=NAN,gas=NAN;
float ax=NAN,ay=NAN,az=NAN,vibration=NAN,micDB=NAN,battery=NAN;
uint32_t tempAt=0,bmeAt=0,accelAt=0,audioAt=0,batteryAt=0;
uint32_t sampleAt=0,slowAt=0,dsRequestAt=0,bmeStartAt=0;
bool dsPending=false,bmePending=false;
double accelSum[3]={},accelSq=0,audioSum=0,audioSq=0;
uint32_t accelN=0,audioN=0,audioClipped=0,lastClipped=0;

String randomHex() { char b[17]; snprintf(b,sizeof(b),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random()); return String(b); }
bool due(uint32_t now,uint32_t then,uint32_t interval) {return uint32_t(now-then)>=interval;}
String number(float v) { return isfinite(v)?String(v,3):String("null"); }
void headers() {
 server.sendHeader("Cache-Control","no-store");
 server.sendHeader("X-Content-Type-Options","nosniff");
 server.sendHeader("X-Frame-Options","DENY");
 server.sendHeader("Referrer-Policy","no-referrer");
 server.sendHeader("Content-Security-Policy","default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
}
bool fromAP() {return apActive && server.client().localIP()==WiFi.softAPIP();}
void stopAP() {dns.stop(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); apActive=false; closeAPAt=0; apPassword="";}
void startAP() {
 if(apActive) return;
 apPassword=randomHex().substring(0,12); csrf=randomHex();
 apName="Sensorbox-"+WiFi.macAddress().substring(12); apName.replace(":","");
 WiFi.mode(WIFI_AP_STA);
 if(!WiFi.softAP(apName.c_str(),apPassword.c_str(),1,false,2)) {Serial.println("AP-Start fehlgeschlagen");return;}
 apActive=true;apAt=millis();
 dns.start(53,"*",WiFi.softAPIP());
 Serial.printf("Einrichtung: SSID %s | Passwort %s | http://192.168.4.1\n",apName.c_str(),apPassword.c_str());
}
void connectTo(const Credentials &c,bool trial) {
 WiFi.disconnect(false,false);
 WiFi.begin(c.ssid,c.password);
 trying=true;candidate=trial;connectAt=millis();
}
void networkTick() {
 uint32_t now=millis();
 if(trying) {
  if(WiFi.status()==WL_CONNECTED) {
   trying=false;disconnectAt=0;
   if(candidate) {
    if(prefs.putBytes("wifi",&pending,sizeof(pending))==sizeof(pending)) {saved=pending;portalMessage="Verbunden und gespeichert. IP: "+WiFi.localIP().toString();}
    else {portalMessage="Verbunden, aber Speicherung fehlgeschlagen. Bitte erneut einrichten.";}
    memset(&pending,0,sizeof(pending));candidate=false;
   }
   Serial.println("Dashboard: http://"+WiFi.localIP().toString());
   if(apActive) closeAPAt=now+8000;
  } else if(due(now,connectAt,CONNECT_TIMEOUT)) {
   trying=false;WiFi.disconnect(false,false);
   portalMessage="Verbindung fehlgeschlagen. SSID, Passwort und 2,4-GHz-WLAN pruefen.";
   memset(&pending,0,sizeof(pending));
   bool wasCandidate=candidate;candidate=false;if(!apExpired)startAP();
   if(wasCandidate && saved.ssid[0]) connectTo(saved,false);
  }
 }
 if(WiFi.status()!=WL_CONNECTED && !trying) {
  if(!disconnectAt) disconnectAt=now;
  if(due(now,disconnectAt,30000)) {
   if(!apExpired)startAP();disconnectAt=now;
   if(saved.ssid[0]) connectTo(saved,false);
  }
 } else if(WiFi.status()==WL_CONNECTED) disconnectAt=0;
 if(apActive && closeAPAt && int32_t(now-closeAPAt)>=0) stopAP();
 if(apActive && due(now,apAt,AP_LIFETIME)) {
  stopAP();apExpired=true;Serial.println("Einrichtungsnetz nach 10 Minuten geschlossen. Seriell p zum Oeffnen.");
  // Prevent immediately reopening an expired AP while offline.
  disconnectAt=now;
 }
}
void setupPage() {
 if(!fromAP()) {headers();server.send(403,"text/plain","Einrichtung nur im Einrichtungs-WLAN.");return;}
 String p=R"PAGE(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Sensorbox einrichten</title><style>body{font:16px system-ui;background:#101b29;color:#eef6ff;margin:0;padding:24px}main{max-width:440px;margin:6vh auto}input,button{box-sizing:border-box;width:100%;padding:14px;margin:8px 0 20px;border-radius:10px;border:1px solid #537086;font:inherit}button{background:#66edcc;color:#08221c;cursor:pointer}p{line-height:1.6}</style><main><h1>Sensorbox verbinden</h1><p>WPA/WPA2-Personal im 2,4-GHz-Band. Die Daten werden erst nach erfolgreicher Verbindung gespeichert.</p><form method="post" action="/configure"><input type="hidden" name="token" value="%TOKEN%"><label for="s">WLAN-Name (SSID)</label><input id="s" name="ssid" required maxlength="32" autocomplete="off"><label for="p">WLAN-Passwort</label><input id="p" name="password" type="password" minlength="8" maxlength="63" required autocomplete="new-password"><button>Verbinden und speichern</button></form><p id="status" role="status">Bereit.</p><p>Nach dem Verbinden die IP vom OLED im normalen WLAN aufrufen. Dieses Netz schließt nach spätestens zehn Minuten.</p></main><script>setInterval(async()=>{try{const r=await fetch('/setup-status',{cache:'no-store'});document.getElementById('status').textContent=await r.text()}catch{}},2000)</script></html>)PAGE";
 p.replace("%TOKEN%",csrf);headers();server.send(200,"text/html; charset=utf-8",p);
}
void configure() {
 if(!fromAP() || server.arg("token")!=csrf) {headers();server.send(403,"text/plain","Nicht autorisiert.");return;}
 if(trying) {headers();server.send(409,"text/plain","Verbindung wird bereits geprueft. Zurueck und kurz warten.");return;}
 String s=server.arg("ssid"),p=server.arg("password");
 if(s.length()<1 || s.length()>32 || p.length()<8 || p.length()>63) {headers();server.send(400,"text/plain","SSID: 1-32 Bytes; Passwort: 8-63 Bytes.");return;}
 memset(&pending,0,sizeof(pending));s.toCharArray(pending.ssid,sizeof(pending.ssid));p.toCharArray(pending.password,sizeof(pending.password));
 portalMessage="Verbindung wird geprueft ...";closeAPAt=0;
 headers();server.sendHeader("Location","/setup");server.send(303,"text/plain","");
 connectTo(pending,true);
}
void api() {
 uint32_t now=millis();
 auto age=[now](uint32_t t)->String {return t?String(uint32_t(now-t)):String("null");};
 String j; j.reserve(1100);
 j="{\"uptime_ms\":"+String(now)+",\"ip\":\""+WiFi.localIP().toString()+"\",\"rssi_dbm\":"+(WiFi.status()==WL_CONNECTED?String(WiFi.RSSI()):String("null"));
 j+=",\"temperature_c\":"+number(temperature)+",\"humidity_pct\":"+number(humidity)+",\"pressure_hpa\":"+number(pressure)+",\"gas_kohm\":"+number(gas);
 j+=",\"ax_ms2\":"+number(ax)+",\"ay_ms2\":"+number(ay)+",\"az_ms2\":"+number(az)+",\"vibration_rms_ms2\":"+number(vibration);
 j+=",\"sound_dbfs\":"+number(micDB)+",\"audio_clipped_samples\":"+String(lastClipped)+",\"battery_v\":"+number(battery);
 j+=",\"age_ms\":{\"temperature\":"+age(tempAt)+",\"environment\":"+age(bmeAt)+",\"acceleration\":"+age(accelAt)+",\"sound\":"+age(audioAt)+",\"battery\":"+age(batteryAt)+"}}";
 headers();server.send(200,"application/json",j);
}
void initMic() {
 i2s_chan_config_t c=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);
 c.dma_desc_num=6;c.dma_frame_num=256;
 if(i2s_new_channel(&c,nullptr,&mic)!=ESP_OK) return;
 i2s_std_config_t s={};
 s.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
 s.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO);
 s.gpio_cfg.mclk=I2S_GPIO_UNUSED;s.gpio_cfg.bclk=GPIO_NUM_5;s.gpio_cfg.ws=GPIO_NUM_6;
 s.gpio_cfg.dout=I2S_GPIO_UNUSED;s.gpio_cfg.din=GPIO_NUM_7;
 micOK=i2s_channel_init_std_mode(mic,&s)==ESP_OK && i2s_channel_enable(mic)==ESP_OK;
 if(!micOK) {i2s_del_channel(mic);mic=nullptr;}
}
void sensorsTick() {
 uint32_t now=millis();
 if(micOK) {
  int32_t frames[512];size_t bytes=0;
  // Stereo 32-bit slots guarantee the INMP441's required 64 BCLK/frame.
  if(i2s_channel_read(mic,frames,sizeof(frames),&bytes,0)==ESP_OK) {
   for(size_t i=0;i+1<bytes/sizeof(int32_t);i+=2) {
    // L/R = GND: left channel. 24 valid MSBs in a signed 32-bit slot.
    double x=double(frames[i]>>8)/8388608.0;
    audioSum+=x;audioSq+=x*x;audioN++;if(fabs(x)>=0.999) audioClipped++;
   }
  }
 }
 if(adxlOK && due(now,sampleAt,10)) {
  sampleAt=now;sensors_event_t e;
  // Probe ACK so a disconnected I2C sensor does not masquerade as zero.
  Wire.beginTransmission(0x53);
  if(Wire.endTransmission()==0 && adxl.getEvent(&e)) {
   ax=e.acceleration.x;ay=e.acceleration.y;az=e.acceleration.z;
   accelSum[0]+=ax;accelSum[1]+=ay;accelSum[2]+=az;
   accelSq+=ax*ax+ay*ay+az*az;accelN++;accelAt=now;
  } else {ax=ay=az=NAN;}
 }
 if(dsPending && due(now,dsRequestAt,750)) {
  float t=ds.getTempC(dsAddress);
  temperature=(t!=DEVICE_DISCONNECTED_C && t>=-55 && t<=125)?t:NAN;
  if(isfinite(temperature)) tempAt=now;
  dsPending=false;
 }
 if(bmePending && due(now,bmeStartAt,250)) {
  if(bme.endReading()) {humidity=bme.humidity;pressure=bme.pressure/100.0f;gas=bme.gas_resistance>0?bme.gas_resistance/1000.0f:NAN;bmeAt=now;}
  else humidity=pressure=gas=NAN;
  bmePending=false;
 }
 if(due(now,slowAt,1000)) {
  slowAt=now;
  if(dsOK && !dsPending) {ds.requestTemperaturesByAddress(dsAddress);dsPending=true;dsRequestAt=now;}
  if(bmeOK && !bmePending) {bmePending=bme.beginReading()!=0;bmeStartAt=now;if(!bmePending) humidity=pressure=gas=NAN;}
  double variance=0;
  if(accelN>=20) {variance=accelSq/accelN;for(int i=0;i<3;i++) variance-=pow(accelSum[i]/accelN,2);vibration=sqrt(fmax(0.0,variance));}
  else vibration=NAN;
  accelN=0;accelSq=0;for(double &v:accelSum)v=0;
  if(audioN>=8000) {double v=fmax(0.0,audioSq/audioN-pow(audioSum/audioN,2));micDB=v>0?10*log10(v):NAN;audioAt=now;} else micDB=NAN;
  lastClipped=audioClipped;audioN=audioClipped=0;audioSum=audioSq=0;
  uint32_t mv=0;for(int i=0;i<16;i++)mv+=analogReadMilliVolts(BAT_PIN);
  battery=mv/16.0f/1000.0f*BAT_DIVIDER*BAT_CALIBRATION;batteryAt=now;
  if(oledOK) {
   oled.clearDisplay();oled.setCursor(0,0);oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);
   if(apActive) {oled.println("WLAN EINRICHTUNG");oled.println(apName);oled.println("PW: "+apPassword);oled.println("192.168.4.1");}
   else {oled.println(WiFi.status()==WL_CONNECTED?"Sensorbox | WLAN OK":"Sensorbox | offline");oled.println(WiFi.localIP());oled.println("T: "+(isfinite(temperature)?String(temperature,1):String("--"))+" C");oled.println("Seriell: p = Setup");}
   oled.println("Akku: "+String(battery,2)+" V");oled.display();
  }
 }
}
void setup() {
 Serial.begin(115200);
 Wire.begin(SDA_PIN,SCL_PIN);Wire.setClock(100000);Wire.setTimeOut(25);
 oledOK=oled.begin(SSD1306_SWITCHCAPVCC,0x3C);
 bmeOK=bme.begin(0x76);
 if(bmeOK) {bme.setTemperatureOversampling(BME680_OS_8X);bme.setHumidityOversampling(BME680_OS_2X);bme.setPressureOversampling(BME680_OS_4X);bme.setIIRFilterSize(BME680_FILTER_SIZE_3);bme.setGasHeater(320,150);}
 adxlOK=adxl.begin(0x53);if(adxlOK) {adxl.setRange(ADXL345_RANGE_16_G);adxl.setDataRate(ADXL345_DATARATE_100_HZ);}
 ds.begin();dsOK=ds.getAddress(dsAddress,0);if(dsOK){ds.setResolution(dsAddress,12);ds.setWaitForConversion(false);}
 analogReadResolution(12);analogSetPinAttenuation(BAT_PIN,ADC_11db);initMic();
 prefs.begin("sensorbox",false);
 if(prefs.getBytesLength("wifi")==sizeof(saved)) prefs.getBytes("wifi",&saved,sizeof(saved));
 saved.ssid[32]=0;saved.password[63]=0;
 WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setHostname("sensorbox");WiFi.setAutoReconnect(true);
 server.on("/",HTTP_GET,[]{if(fromAP())setupPage();else {headers();server.send_P(200,"text/html; charset=utf-8",DASHBOARD_HTML);}});
 server.on("/api/sensors",HTTP_GET,api);
 server.on("/setup",HTTP_GET,setupPage);server.on("/configure",HTTP_POST,configure);
 server.on("/setup-status",HTTP_GET,[]{headers();server.send(fromAP()?200:403,"text/plain; charset=utf-8",fromAP()?portalMessage:String("Nicht autorisiert"));});
 server.onNotFound([]{headers();if(fromAP()){server.sendHeader("Location","http://192.168.4.1/setup");server.send(302,"text/plain","");}else server.send(404,"text/plain","Nicht gefunden");});
 server.begin();
 Serial.printf("Sensorstart: OLED=%d BME=%d ADXL=%d DS=%d I2S=%d\n",oledOK,bmeOK,adxlOK,dsOK,micOK);
 if(saved.ssid[0])connectTo(saved,false);else startAP();
}
void loop() {
 if(Serial.available()) {char c=Serial.read();if(c=='p'){apExpired=false;startAP();}}
 if(apActive)dns.processNextRequest();
 server.handleClient();networkTick();sensorsTick();delay(1);
}
