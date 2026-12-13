/*
Copyright (C) 2026  Paolo Patruno <p.patruno@iperbole.bologna.it>
authors:
Paolo Patruno <p.patruno@iperbole.bologna.it>

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of 
the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/*
TODO
* manage remote procedure call when it will be required
*/

/*
documentation at
https://doc.rmap.cc/stima_wifi/stimawifi_v3/stima_wifi_howto.html#software
*/

#include "stimawifi.h"

void print_reset_reason() {

  esp_reset_reason_t reason=esp_reset_reason();
  switch ( reason)
    {

    case ESP_RST_UNKNOWN: Serial.println(F("Reset reason can not be determined.")); break;
    case ESP_RST_POWERON: Serial.println(F("Reset due to power-on event.")); break;
    case ESP_RST_EXT: Serial.println(F("Reset by external pin (not applicable for ESP32)")); break;
    case ESP_RST_SW: Serial.println(F("Software reset via esp_restart.")); break;
    case ESP_RST_PANIC: Serial.println(F("Software reset due to exception/panic.")); break;
    case ESP_RST_INT_WDT: Serial.println(F("Reset (software or hardware) due to interrupt watchdog.")); break;
    case ESP_RST_TASK_WDT: Serial.println(F("Reset due to task watchdog.")); break;
    case ESP_RST_WDT: Serial.println(F("Reset due to other watchdogs.")); break;
    case ESP_RST_DEEPSLEEP: Serial.println(F("Reset after exiting deep sleep mode.")); break;
    case ESP_RST_BROWNOUT: Serial.println(F("Brownout reset (software or hardware)")); break;
    case ESP_RST_SDIO: Serial.println(F("Reset over SDIO.")); break;
    case ESP_RST_USB: Serial.println(F("Reset by USB peripheral.")); break;
    case ESP_RST_JTAG: Serial.println(F("Reset by JTAG.")); break;
    case ESP_RST_EFUSE: Serial.println(F("Reset due to efuse errorg.")); break;
    case ESP_RST_PWR_GLITCH: Serial.println(F("Reset due to power glitch detected.")); break;
    case ESP_RST_CPU_LOCKUP: Serial.println(F("Reset due to CPU lock up (double exception)")); break;

    default : Serial.println(F("NO_MEAN"));
    }
}

// Method to print the reason by which ESP32 has been awaken from sleep
void print_wakeup_reason() {
  esp_sleep_wakeup_cause_t wakeup_reason;

  wakeup_reason = esp_sleep_get_wakeup_cause();

  switch (wakeup_reason) {
  case ESP_SLEEP_WAKEUP_EXT0:     Serial.println(F("Wakeup caused by external signal using RTC_IO")); break;
  case ESP_SLEEP_WAKEUP_EXT1:     Serial.println(F("Wakeup caused by external signal using RTC_CNTL")); break;
  case ESP_SLEEP_WAKEUP_TIMER:    Serial.println(F("Wakeup caused by timer")); break;
  case ESP_SLEEP_WAKEUP_TOUCHPAD: Serial.println(F("Wakeup caused by touchpad")); break;
  case ESP_SLEEP_WAKEUP_ULP:      Serial.println(F("Wakeup caused by ULP program")); break;
  default:                        Serial.println(F("Wakeup was not caused by deep sleep")); break;
  }
}

void set_status_summary(void) {

  stimawifiStatus.summary.err_power_on=false;
  stimawifiStatus.summary.err_reboot=false;
  stimawifiStatus.summary.err_georef=false;
  stimawifiStatus.summary.err_db=false;
  stimawifiStatus.summary.err_mqtt_publish=false;
  stimawifiStatus.summary.err_mqtt_connect=false;
  stimawifiStatus.summary.err_geodef=false;
  stimawifiStatus.summary.err_sensor=false;
  stimawifiStatus.summary.err_novalue=false;
  stimawifiStatus.summary.err_rtc = false;
  stimawifiStatus.summary.err_memory = false;
  stimawifiStatus.summary.err_rssi=false;

  esp_reset_reason_t reason=esp_reset_reason();  
  switch (reason) {
    case ESP_RST_POWERON:  stimawifiStatus.summary.err_power_on=true; break;
    case ESP_RST_SW:  break;       // skip software restart due to this firmware 
    default: stimawifiStatus.summary.err_reboot=true;
  }
}


/*
*  Print last reset reason of ESP32
*  =================================
*
*  Use either of the methods print_reset_reason
*  or verbose_print_reset_reason to display the
*  cause for the last reset of this device.
*
*  Public Domain License.
*
*  Author:
*  Evandro Luis Copercini - 2017
*/
/*
void print_reset_reason(int reason) {
  switch (reason) {
  case 1:  Serial.println(F("POWERON_RESET")); break;          //<1,  Vbat power on reset
  case 3:  Serial.println(F("SW_RESET")); break;               //<3,  Software reset digital core
  case 4:  Serial.println(F("OWDT_RESET")); break;             //<4,  Legacy watch dog reset digital core
  case 5:  Serial.println(F("DEEPSLEEP_RESET")); break;        //<5,  Deep Sleep reset digital core
  case 6:  Serial.println(F("SDIO_RESET")); break;             //<6,  Reset by SLC module, reset digital core
  case 7:  Serial.println(F("TG0WDT_SYS_RESET")); break;       //<7,  Timer Group0 Watch dog reset digital core
  case 8:  Serial.println(F("TG1WDT_SYS_RESET")); break;       //<8,  Timer Group1 Watch dog reset digital core
  case 9:  Serial.println(F("RTCWDT_SYS_RESET")); break;       //<9,  RTC Watch dog Reset digital core
  case 10: Serial.println(F("INTRUSION_RESET")); break;        //<10, Instrusion tested to reset CPU
  case 11: Serial.println(F("TGWDT_CPU_RESET")); break;        //<11, Time Group reset CPU
  case 12: Serial.println(F("SW_CPU_RESET")); break;           //<12, Software reset CPU
  case 13: Serial.println(F("RTCWDT_CPU_RESET")); break;       //<13, RTC Watch dog Reset CPU
  case 14: Serial.println(F("EXT_CPU_RESET")); break;          //<14, for APP CPU, reset by PRO CPU
  case 15: Serial.println(F("RTCWDT_BROWN_OUT_RESET")); break; //<15, Reset when the vdd voltage is not stable
  case 16: Serial.println(F("RTCWDT_RTC_RESET")); break;       //<16, RTC Watch dog reset digital core and rtc module
  case 17: Serial.println(F("TG1WDT_CPU_RESET")); break;       //<17, Time Group1 reset CPU
  case 18: Serial.println(F("SUPER_WDT_RESET")); break;        //<18, super watchdog reset digital core and rtc module
  case 19: Serial.println(F("GLITCH_RTC_RESET")); break;       //<19, glitch reset digital core and rtc module
  case 20: Serial.println(F("EFUSE_RESET")); break;            //<20, efuse reset digital core
  case 21: Serial.println(F("USB_UART_CHIP_RESET")); break;    //<21, usb uart reset digital core
  case 22: Serial.println(F("USB_JTAG_CHIP_RESET")); break;    //<22, usb jtag reset digital core
  case 23: Serial.println(F("POWER_GLITCH_RESET")); break;     //<23, power glitch reset digital core and rtc module
  default: Serial.println("NO_MEAN");
  }
}

void   verbose_print_reset_reason(int reason) {
  switch (reason) {
  case 1:  Serial.println("Vbat power on reset"); break;
  case 3:  Serial.println("Software reset digital core"); break;
  case 4:  Serial.println("Legacy watch dog reset digital core"); break;
  case 5:  Serial.println("Deep Sleep reset digital core"); break;
  case 6:  Serial.println("Reset by SLC module, reset digital core"); break;
  case 7:  Serial.println("Timer Group0 Watch dog reset digital core"); break;
  case 8:  Serial.println("Timer Group1 Watch dog reset digital core"); break;
  case 9:  Serial.println("RTC Watch dog Reset digital core"); break;
  case 10: Serial.println("Instrusion tested to reset CPU"); break;
  case 11: Serial.println("Time Group reset CPU"); break;
  case 12: Serial.println("Software reset CPU"); break;
  case 13: Serial.println("RTC Watch dog Reset CPU"); break;
  case 14: Serial.println("for APP CPU, reset by PRO CPU"); break;
  case 15: Serial.println("Reset when the vdd voltage is not stable"); break;
  case 16: Serial.println("RTC Watch dog reset digital core and rtc module"); break;
  case 17: Serial.println(F("Time Group1 reset CPU")); break;
  case 18: Serial.println(F("super watchdog reset digital core and rtc module")); break;
  case 19: Serial.println(F("glitch reset digital core and rtc module")); break;
  case 20: Serial.println(F("efuse reset digital core")); break;
  case 21: Serial.println(F("usb uart reset digital core")); break;
  case 22: Serial.println(F("usb jtag reset digital core")); break;
  case 23: Serial.println(F("power glitch reset digital core and rtc module")); break;
  default: Serial.println("NO_MEAN");
  }  
}

void set_status_summary(int reason) {

  stimawifiStatus.summary.err_power_on=false;
  stimawifiStatus.summary.err_reboot=false;
  stimawifiStatus.summary.err_georef=false;
  stimawifiStatus.summary.err_db=false;
  stimawifiStatus.summary.err_mqtt_publish=false;
  stimawifiStatus.summary.err_mqtt_connect=false;
  stimawifiStatus.summary.err_geodef=false;
  stimawifiStatus.summary.err_sensor=false;
  stimawifiStatus.summary.err_novalue=false;

  switch (reason) {
    case  1:  stimawifiStatus.summary.err_power_on=true; break;
    case 12:  break;       // skip software reset due to this firmware 
    default: stimawifiStatus.summary.err_reboot=true;
  }
}
*/

// show some measure (fixed selection) on display in a fixed position
// display a sintetic status too
void display_summary_data() {
  
  frtosLog.notice(F("display_values"));
  if (!oledpresent) return;
  
  uint8_t displaypos=1;

  LockGuard guard(i2cmutex);
  u8g2->clearBuffer();

  //u8g2->setCursor(0, 1*CH); 
  //u8g2->setDrawColor(0);
  //u8g2->drawBox( 0, 0*CH,64, CH);
  //u8g2->setDrawColor(1);

  if (strcmp(station.ident,"") == 0){
    u8g2->setCursor(0, (displaypos++)*CH); 
    u8g2->print("RSSI:");
    u8g2->print(rssi);
  }else{
    u8g2->setCursor(0, (displaypos++)*CH); 
    u8g2->print("Mobi: ");
    switch(status_mobile)
      {
      case unknown:
	u8g2->print("--");
	break;
      case ok:
	u8g2->print("OK");
	break;	
      case error:
	u8g2->print("KO");
	break;	
      } 
  }
  
  u8g2->print(" ");
  u8g2->print(status);

  frtosLog.notice(F("display Temperature: %D"),summarydata.temperature);
  u8g2->setCursor(0, (displaypos++)*CH); 
  u8g2->print(F("T   : "));
  u8g2->print(summarydata.temperature,1);
  u8g2->print(F(" C"));

  frtosLog.notice(F("display Humidity: %d"),summarydata.humidity);
  u8g2->setCursor(0, (displaypos++)*CH); 
  u8g2->print(F("U   : "));
  u8g2->print(summarydata.humidity,0);
  u8g2->print(F(" %"));

  frtosLog.notice(F("display PM2: %d"),summarydata.pm2);
  u8g2->setCursor(0, (displaypos++)*CH); 
  u8g2->print(F("PM2 : "));
  u8g2->print(summarydata.pm2,0);
  u8g2->print(F(" ug/m3"));

  frtosLog.notice(F("display PM10: %d"),summarydata.pm10);
  u8g2->setCursor(0, (displaypos++)*CH); 
  u8g2->print(F("PM10: "));
  u8g2->print(summarydata.pm10,0);
  u8g2->print(F(" ug/m3"));

  frtosLog.notice(F("display CO2: %d"),summarydata.co2);
  u8g2->setCursor(0, (displaypos++)*CH); 
  u8g2->print(F("CO2 : "));
  u8g2->print(summarydata.co2,0);
  u8g2->print(F(" ppm"));

  /*
  u8g2->clearBuffer();
  u8g2->setCursor(0, 20); 
  u8g2->print(F("WIFI KO"));
  u8g2->sendBuffer();
  */
  u8g2->sendBuffer(); 
}

// Print date and time to loggin system
void printLocalTime()
{
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    frtosLog.error("No time available (yet)");
    return;
  }
  Serial.println(&timeinfo, "%y %m %d  %H:%M:%S");
}

// intermediate function to avoid static member in class 
time_t rtc_set_time(){
  return frtosRTC.get();
}

// Callback function (get's called when time adjusts via NTP)
void timeavailable(struct timeval *t)
{
  frtosLog.notice("Got time from NTP!");
  time_t tnow;
  time(&tnow);
  setTime(tnow);              // resync from sntp
  printLocalTime();

  if (oledpresent){
    LockGuard guard(i2cmutex);
    u8g2->setCursor(0, 3*CH);
    u8g2->print(F("           "));
    u8g2->print(F("Time OK"));
    u8g2->sendBuffer();
  }  
  if (!frtosRTC.set(now())){
    frtosLog.error("Setting RTC time from NTP!");
    stimawifiStatus.rtc=error;
  }else{
    stimawifiStatus.rtc=ok;
  }
}

// HTTP response with json data
// data is a fixed selection of total dataset read from sensors and sintetic status
// key are:
// TEMP
// HUMID
// PM2
// PM10
// CO2
// STAT

String Json(){

  String str ="{"
    "\"TEMP\":\"";
  str +=summarydata.temperature;
  str +="\","
    "\"HUMID\":\"";
  str +=summarydata.humidity;
  str +="\","
    "\"PM2\":\"";
  str +=summarydata.pm2;
  str +="\","
    "\"PM10\":\"";
  str +=summarydata.pm10;
  str +="\","
    "\"CO2\":\"";
  str +=summarydata.co2;
  str +="\","
    "\"STAT\":\"";
  str +=status;
  str +="\","
    "\"RSSI\":\"";
  str +=rssi;
  str +="\","
    "\"MOBSTAT\":\"";
  str +=String(status_mobile);
  str +="\"}";
  return str;
}

// HTTP response for browser in smartphone
// The browser get a page from server, query the phone for geolocation,
// send coordinate with an ajax request to ESP
// everything do not work for a mixed protocol not admitted by browser (http/https)
// getting coordinate from phone is enabled by https only protocol
// ESP support http only protocol (not full true...  but not easy)
static bool copyStringToBuffer(char* destination, size_t destinationSize, const char* source) {
  if (destination == nullptr || source == nullptr || destinationSize == 0) {
    return false;
  }
  const size_t sourceLength = strlen(source);
  if (sourceLength >= destinationSize) {
    return false;
  }
  memcpy(destination, source, sourceLength + 1);
  return true;
}

String Geo(){
  if (webserver.method() == HTTP_GET){
    frtosLog.notice(F("geo get N arguments: %d"),webserver.args());
    char latitude[sizeof(georef.lat)] = {};
    char longitude[sizeof(georef.lon)] = {};
    bool haveLatitude = false;
    bool haveLongitude = false;
    for (uint8_t i = 0; i < webserver.args(); i++) {
      frtosLog.notice(F("geo get argument %s: %s"),webserver.argName(i),webserver.arg(i));
      const String value = webserver.arg(i);
      if (strcmp(webserver.argName(i).c_str(),"lat") == 0) {
        if (!copyStringToBuffer(latitude, sizeof(latitude), value.c_str())) {
          return "KO";
        }
        haveLatitude = true;
      } else if (strcmp(webserver.argName(i).c_str(),"lon") == 0) {
        if (!copyStringToBuffer(longitude, sizeof(longitude), value.c_str())) {
          return "KO";
        }
        haveLongitude = true;
      }
    }
    if (!haveLatitude || !haveLongitude) {
      return "KO";
    }

    georef.mutex->Lock();
    memcpy(georef.lat, latitude, sizeof(georef.lat));
    memcpy(georef.lon, longitude, sizeof(georef.lon));
    georef.timestamp=now();
    georef.mutex->Unlock();

    return "OK";
  }
  return "KO";
}


// function to prepare HTML response main page
// https://lastminuteengineers.com/esp8266-dht11-dht22-web-server-tutorial/
String FullPage() {
  return F("<!DOCTYPE html><html lang='en'><head>\n"
"  <meta name='viewport' content='width=device-width, initial-scale=1.0'>\n"
"  <meta http-equiv='Content-Type' content='text/html; charset=UTF-8'>\n"
"  <title>StimaWiFI Report</title><link rel='icon' href='data:,'>\n"
"  <style>\n"
"    html{ display: block; margin: 0px auto; text-align: center;color: #333333;}\n"
"    body{margin-top: 50px; display:flex; flex-direction: column; justify-content: center; align-items: center;}\n"
"    h1  {margin: 50px auto 30px;}\n"
"    .data{padding: 2em; position: relative;display: flex;flex-direction: row;align-items: center;justify-content: start;max-width: 40em; background-repeat: no-repeat; background-position: center; background-size: contain;box-sizing: border-box; width: 100%;}\n"
"    .icon:before {width: 3rem;height: 3rem;box-sizing:border-box;border-radius: 50%;color: white;display: flex;align-items: center;justify-content: center;position: relative;top:0.33em;}\n"
"    .icon-temp:before {background-color:#f39c12; content:' '; background-image:url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'%3E%3Cpath fill='%23fff' d='M10.72 2.82c.331-.29.77-.439 1.205-.462a1.99 1.99 0 0 1 1.8.999c.207.35.275.763.272 1.166-.005 2.967.009 5.934-.007 8.902a4.44 4.44 0 0 1 2.017 2.184 4.37 4.37 0 0 1 .055 3.237 4.34 4.34 0 0 1-1.996 2.275 4.353 4.353 0 0 1-5.963-1.889c-.437-.867-.55-1.88-.362-2.83a4.4 4.4 0 0 1 2.262-2.975c.012-3.016 0-6.033.006-9.05a1.98 1.98 0 0 1 .711-1.557' style='fill:%23fff;stroke:none;'/%3E%3C/svg%3E\");}\n"
"    .icon-humi:before {background-color:#3498db; content:' '; background-image:url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'%3E%3Cpath fill='%23fff' d='M7.319 9.24c1.32-2.154 4.68-6.217 4.68-6.217s3.364 4.063 4.682 6.217c1.793 2.925 2.133 5.05 1.57 7.057-.437 1.574-2.263 4.68-6.251 4.68s-5.813-3.106-6.252-4.68c-.561-2.007-.222-4.131 1.57-7.057z'/%3E%3C/svg%3E\");}\n"
"    .icon-pm10:before, .icon-pm25:before {content:' '; background-image:url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'%3E%3Ccircle cx='6.137' cy='7.393' r='2.046' fill='%23FFF'/%3E%3Ccircle cx='12.405' cy='8.294' r='.901' fill='%23FFF'/%3E%3Ccircle cx='16.099' cy='15.295' r='2.292' fill='%23FFF'/%3E%3Ccircle cx='19.66' cy='11.266' r='.77' fill='%23FFF'/%3E%3Ccircle cx='9.526' cy='14.805' r='1' fill='%23FFF'/%3E%3Ccircle cx='4.786' cy='13.165' r='.851' fill='%23FFF'/%3E%3Ccircle cx='6.4' cy='17.357' r='.263' fill='%23FFF'/%3E%3Ccircle cx='15.76' cy='10.458' r='.263' fill='%23FFF'/%3E%3C/svg%3E\");}\n"
"    .icon-co2:before {background-color:orangered; content:' '; background-image:url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'%3E%3Cpath fill='%23fff' d='M5.684 14.717a7.7 7.7 0 0 1-1.4-.106q-.563-.117-.914-.371a1.66 1.66 0 0 1-.53-.69 4 4 0 0 1-.234-1.062 15 15 0 0 1-.064-1.507q0-.87.064-1.497.064-.636.234-1.061.18-.435.53-.69.35-.265.913-.372.562-.116 1.401-.116.33 0 .68.032.36 .021.679.063.33.043.563.096v1.507l-.648-.053a22 22 0 0 0-.446-.032 5.4 5.4 0 0 0-1.008.032.9.9 0 0 0-.435.149.67.67 0 0 0-.234.35 3 3 0 0 0-.085.626q-.01.383-.01.966 0 .585 .01.977.021.382.085.615a.67.67 0 0 0 .234.35q.158.117.435.16.276.031.7.032.33 0 .733-.022.414-.031.711-.074v1.528q-.234.043-.573.085-.33.043-.69.064t-.7.021m6.082 0q-.944 0-1.55-.106-.594-.117-.933-.371-.34-.255-.489-.69t-.19-1.062a31 31 0 0 1-.032-1.507q0-.87.031-1.497.043-.636.191-1.072.15-.435.489-.69t.934-.36q.605-.117 1.55-.117.944 0 1.539.116.605.107.944.361.34.255.489.69t.19 1.072q.043.627.043 1.497t-.042 1.507a4.2 4.2 0 0 1-.191 1.062q-.15.435-.489.69-.34.254-.944.371-.595.105-1.54.106m0-1.602q.298 0 .478-.022a.6.6 0 0 0 .297-.127.6.6 0 0 0 .149-.33q.053-.233.064-.625.02-.404.02-1.03t-.02-1.019a3.2 3.2 0 0 0-.064-.626q-.042-.234-.149-.33a.48.48 0 0 0-.297-.127 3 3 0 0 0-.478-.032q-.296 0-.488.032a.47.47 0 0 0-.286.128q-.106.095-.16.329a4 4 0 0 0-.053.626q-.01.393-.01 1.019t.01 1.03q.01.392 .053.626a.7.7 0 0 0 .16.329q.106.096.286.127.192.021.488.022'/%3E%3Cpath fill='%23fff' d='M15.991 16.755v-1.061q0-.594.021-1.03.033-.446.138-.764.106-.319.34-.541.233-.233.647-.404l1.55-.626q.265-.105.393-.191a.36.36 0 0 0 .16-.212q.03-.128.031-.372 0-.265-.085-.382-.086-.127-.308-.16a3.6 3.6 0 0 0-.626-.042q-.234 0-.573.022-.34.02-.743.053-.393.031-.796.085V9.612q.36-.075 .817-.128.456-.052.934-.085.478-.03.892-.031.551 0 1.03.074.487.063.86.276.37.212.572.626.213.403.213 1.093t-.149 1.126a1.5 1.5 0 0 1-.403.668q-.266.244-.616.382l-1.74.68q-.182.063-.287.138-.106.063-.149.17-.032.106-.032.286v.234h3.376v1.634z'/%3E%3C/svg%3E\");}\n"
"    .icon-pm10:before {background-color: #505060;} .icon-pm25:before {background-color: #606050;}\n"
"    .unit .measure {font-size: clamp(1.4rem, 3.5vw, 2.2rem);font-weight: 700;}\n"
"    .unit .measure:after {font-size: clamp(0.9rem, 2vw, 1.3rem);font-weight: 600;display: inline-block;padding-left: 0.5rem;}\n"
"    .unit .measure:before {font-size: clamp(1rem, 4vw, 2rem);font-weight: 600;display: inline-block;padding-right: 1em;}\n"
"    .unit-pm10 .measure:after, .unit-pm25 .measure:after {content: 'µg/m³';}\n"
"    .unit-humi .measure:after {content: '%';}\n"
"    .unit-temp .measure:after {content: '°C';}\n"
"    .unit-co2  .measure:after {content: 'ppm';}\n"
"    .unit-pm10 .measure:before {content: 'PM 10';}\n"
"    .unit-pm25 .measure:before {content: 'PM 2.5';}\n"
"    .unit-humi .measure:before {content: 'Humidity';}\n"
"    .unit-temp .measure:before {content: 'Temperature';}\n"
"    .unit-co2  .measure:before {content: 'CO₂';}\n"
"    .measure {box-sizing: border-box;font-weight: 300; font-size: clamp(2rem, 6vw, 3.75rem); margin-left: clamp(0.75rem, 3vw, 2.5rem);min-width: 33%;}\n"
"    .unit-temp .measure {color: #f39c12;}\n"
"    .unit-humi .measure {color: #3498db;}\n"
"    .unit-pm25 .measure {color: #606050;}\n"
"    .unit-pm10 .measure {color: #505060;}\n"
"    .unit-co2 .measure {color: orangered;}\n"
"    #data.noconnection h2 { display: initial;}\n"
"    #data.noconnection > div, #data h2 { display: none;}\n"
"    #data > div {display:flex;}\n"
"  </style>\n"
"  <script>\n"
"    var intervalId = setInterval(loadDoc,5000);\n"
"    function loadDoc() {\n"
"      var xhttp = new XMLHttpRequest();\n"
"      xhttp.onreadystatechange = function() {\n"
"      if (this.readyState == 4 && this.status == 200){\n"
"        document.getElementById('data').classList.remove('noconnection');\n"
"        let readings = JSON.parse(this.responseText);\n"
"        if (readings) { \n"
"          Object.entries(readings).forEach((x) => {\n"
"            const el = document.getElementById(`${x[0]}-readings`);\n"
"            if (el) el.innerHTML=((isNaN(x[1])||-999==x[1])?' -- ': x[1])\n"
"          })\n"
"        } else {document.getElementById('data').classList.add('noconnection');}\n"
"      }\n"
"      if (this.readyState == 4 && this.status != 200) {document.getElementById('data').classList.add('noconnection');}\n"
"};\n"
"xhttp.open('GET', '/data.json', true);\n"
"xhttp.send();\n"
"}\n"
"</script>\n"
"</head>\n"
"<body>\n"
"<h1>StimaWifi Report</h1>\n"
"<div id='data'>\n"
"<h2>Not Connected</h2>\n"
"  <div class='data icon icon-temp unit unit-temp'><div id='TEMP-readings' class='measure'> -- </div></div>\n"
"  <div class='data icon icon-humi unit unit-humi'><div id='HUMID-readings' class='measure'> -- </div></div>\n"
"  <div class='data icon icon-pm25 unit unit-pm25'><div id='PM2-readings' class='measure'> -- </div></div>\n"
"  <div class='data icon icon-pm10 unit unit-pm10'><div id='PM10-readings' class='measure'> -- </div></div>\n"
"  <div class='data icon icon-co2 unit unit-co2'  ><div id='CO2-readings'  class='measure'> -- </div></div>\n"
"</div></body></html>\n");
}


// web server response callback function
void handle_FullPage() {
  webserver.send(200, "text/html", FullPage()); 
}

// web server response callback function
void handle_Json() {
  webserver.sendHeader("Access-Control-Allow-Origin", "*", true);
  webserver.sendHeader("Access-Control-Allow-Methods", "*", true);
  webserver.send(200, "application/json", Json()); 
}

// web server response callback function
void handle_Geo() {
  webserver.sendHeader("Access-Control-Allow-Origin", "*", true);
  webserver.sendHeader("Access-Control-Allow-Methods", "*", true);
  webserver.send(200, "text/plain", Geo()); 
}

// web server response callback function
void handle_Archive() {
  // open archive on sd card
  File archiveFile = SD.open(SDCARD_ARCHIVE_FILE_NAME, FILE_READ);
  if (!archiveFile){
    frtosLog.error(F("db failed to open archive file for reading"));
    webserver.send(500, "text/plain", "Internal server error");
    return;
  }
  webserver.sendHeader("Access-Control-Allow-Origin", "*", true);
  webserver.sendHeader("Access-Control-Allow-Methods", "*", true);
  webserver.streamFile(archiveFile, "application/octet-stream");
  archiveFile.close();
}

// web server response callback function
void handle_Info() {
  // open archive on sd card
  File infoFile = SD.open(SDCARD_INFO_FILE_NAME, FILE_READ);
  if (!infoFile){
    frtosLog.error(F("db failed to open info file for reading"));
    webserver.send(500, "text/plain", "Internal server error");
    return;
  }
  webserver.sendHeader("Access-Control-Allow-Origin", "*", true);
  webserver.sendHeader("Access-Control-Allow-Methods", "*", true);
  webserver.streamFile(infoFile, "application/octet-stream");
  infoFile.close();
}

// web server response callback function
void handle_NotFound(){
  webserver.send(404, "text/plain", "Not found");
}

//callback notifying us of the need to save config
void saveConfigCallback () {
  frtosLog.notice("Should save config");
  shouldSaveConfig = true;
}

// callback from Time library
time_t ntp_set_time(){               // resync from sntp
  time_t tnow;
  time(&tnow);
  return  tnow;
}

// get station configuration from server
String  get_remote_rmap_config(){
  
  String payload;
  
  HTTPClient httpClient;
  // Make a HTTP request:
  char url[7+40+10+9+1+31+1+31+6+1];
  
  strcpy(url,"http://");
  strcat(url,station.server);
  strcat(url,"/stations/");
  strcat(url,station.user);
  strcat(url,"/");
  strcat(url,station.stationslug);
  strcat(url,"/");
  strcat(url,station.boardslug);
  strcat(url,"/json/");     // get one station, default boards

  frtosLog.notice(F("readRmapRemoteConfig url: %s"),url);
  httpClient.begin(url);
  httpClient.setConnectTimeout(16000);
  httpClient.setTimeout(16000);

  int httpCode = httpClient.GET();
  if (httpCode == HTTP_CODE_OK) { //Check the returning code
    payload = httpClient.getString();
  }else{
    frtosLog.error(F("Error http: %s"),String(httpCode).c_str());
    frtosLog.error(F("Error http: %s"),httpClient.errorToString(httpCode).c_str());
    payload=String();
  }
  httpClient.end();
  return payload;
}

// check and execute firmware update from server
void firmwareUpdate() {

  DynamicJsonDocument doc(200);     // 128 is the minimum computed by ArduinoJson Assistant
  doc["ver"] = SOFTWARE_VERSION;
  doc["user"] = station.user;
  doc["slug"] = station.stationslug;
  doc["bslug"] = station.boardslug;
  char buffer[256];
  serializeJson(doc, buffer, sizeof(buffer));

  frtosLog.notice(F("user for firmware update: %s"),station.user);
  frtosLog.notice(F("station slug for firmware update: %s"),station.stationslug);
  frtosLog.notice(F("server for firmware update: %s"),station.server);
  frtosLog.notice(F("port for firmware update: %d"),update_port);
  frtosLog.notice(F("url for firmware update: %s"),update_url);
  frtosLog.notice(F("version for firmware update: %s"),buffer);

  pixels.setPixelColor(0, pixels.Color(0, 0, 255));
  pixels.show();
  delay(3000);

  HTTPUpdate httpUpdate(16000); //double default timeout
  WiFiClient client;

  t_httpUpdate_return ret = httpUpdate.update(client,String(station.server), update_port, String(update_url), String(buffer));
  
  switch(ret)
    {
    case HTTP_UPDATE_FAILED:
      frtosLog.error(F("Update failed with message:"));
      frtosLog.error(F("%s"),httpUpdate.getLastErrorString().c_str());
      if (oledpresent) {
	LockGuard guard(i2cmutex);
	u8g2->setCursor(0, 2*CH); 
	u8g2->print(F("FW Update"));
	u8g2->setCursor(0, 3*CH); 
	u8g2->print(F("Failed"));
	u8g2->sendBuffer();
      }
      pixels.setPixelColor(0, pixels.Color(255, 0, 0));
      pixels.show();
      delay(3000);
      
    break;
    case HTTP_UPDATE_NO_UPDATES:
      frtosLog.notice(F("[update] No Update."));
      if (oledpresent) {
	LockGuard guard(i2cmutex);
	u8g2->setCursor(0, 2*CH); 
	u8g2->print(F("NO Firmware"));
	u8g2->setCursor(0, 3*CH); 
	u8g2->print(F("Update"));
	u8g2->sendBuffer();
      }
      pixels.setPixelColor(0, pixels.Color(0, 0, 255));
      pixels.show();
      delay(3000);
      
      break;
    case HTTP_UPDATE_OK:
      frtosLog.notice(F("[update] Update ok.")); // may not called we reboot the ESP
      
      if (oledpresent) {
	LockGuard guard(i2cmutex);
	u8g2->setCursor(0, 2*CH); 
	u8g2->print(F("FW Updated!"));
	u8g2->sendBuffer();
      }

      pixels.setPixelColor(0, pixels.Color(0, 255, 255));
      pixels.show();
      delay(3000);
      break;
    }

  //#endif

  pixels.setPixelColor(0, pixels.Color(0, 255, 0));
  pixels.show();
  delay(3000);
}

// check and execute firmware update from server if not recoverable operations are running
void protectedFirmwareUpdate() {
  // skip if archive data recovery RPC is running on finite state machine
  if (threadDb.getArchiveRecoveryState() != ARCHIVE_RECOVERY_NONE) return;
  if (threadDb.getDbRecoveryState() != DB_RECOVERY_NONE) return;
  firmwareUpdate();
}

// read configuration from EEPROM
String read_local_rmap_config() {

  if (LittleFS.exists("/rmap.json")) {
    //file exists, reading and loading
    frtosLog.notice(F("reading rmap config file"));
    File configFile = LittleFS.open("/rmap.json", "r");
    if (configFile) {
      frtosLog.notice(F("opened rmap config file"));
      
      //size_t size = configFile.size();
      // Allocate a buffer to store contents of the file.
      //std::unique_ptr<char[]> buf(new char[size]);
      //configfile.readBytes(buf.get(), size);
      String content = configFile.readString();
      configFile.close();
      return content;
      
    } else {
      frtosLog.error(F("reading rmap file"));	
    }
  } else {
    frtosLog.warning(F("rmap file do not exist"));
  }
  //end read
  return String();  
}

// write configuration to EEPROM
bool write_local_rmap_config(const String payload) {;

  //save the custom parameters to FS
  frtosLog.notice(F("saving rmap config"));
  
  File configFile = LittleFS.open("/rmap.json", "w");
  if (!configFile) {
    frtosLog.error(F("failed to open rmap config file for writing"));
    return false;
  }

  configFile.print(payload);
  configFile.close();
  frtosLog.notice(F("saved rmap config parameter"));
  //end save
  return true;
}

// convert json configuratio to station structure
int  rmap_config(const String payload){

  bool status_station = false;
  bool status_board = false;
  bool status_board_mqtt = false;
  bool status_board_espnow = false;
  bool status_board_tcpip = false;
  bool status_sensors = false;
  bool status_constantdata = true;
  int status = 0;
  measure_data.sensors_count=0;
  station.constantdata_count=0;
  
  if (! (payload == String())) {
    DynamicJsonDocument doc(4000);
    status = 3;
    DeserializationError error = deserializeJson(doc,payload);
    if (!error){
      JsonArrayConst array = doc.as<JsonArray>();
      frtosLog.notice(F("deserialize json array[ %d ]"),array.size());
      //for (uint8_t i = 0; i < array.size(); i++) {
      for(JsonObjectConst element: array){
	
	if  (element["model"] == "stations.stationmetadata"){
	  if (element["fields"]["active"]){
	    frtosLog.notice(F("station metadata found!"));

	    //strncpy (station.longitude, element["fields"]["lon"].as<const char*>(),10);
	    //station.longitude[10]='\0';
	    itoa(int(element["fields"]["lon"].as<float>()*100000),station.longitude,10);
	    frtosLog.notice(F("lon: %s"),station.longitude);

	    //strncpy (station.latitude , element["fields"]["lat"].as<const char*>(),10);
	    //station.latitude[10]='\0';
	    itoa(int(element["fields"]["lat"].as<float>()*100000),station.latitude,10);
	    frtosLog.notice(F("lat: %s"),station.latitude);

	    strncpy (station.ident , element["fields"]["ident"].as< const char*>(),9);
	    station.ident[9]='\0';
	    frtosLog.notice(F("ident: %s"),station.ident);

	    strncpy (station.network , element["fields"]["network"].as< const char*>(),30);
	    station.network[30]='\0';
	    frtosLog.notice(F("network: %s"),station.network);

	    strncpy (station.mqttrootpath, element["fields"]["mqttrootpath"].as< const char*>(),9);
	    station.mqttrootpath[9]='\0';
	    frtosLog.notice(F("mqttrootpath: %s"),station.mqttrootpath);

	    strncpy (station.mqttmaintpath, element["fields"]["mqttmaintpath"].as< const char*>(),9);
	    station.mqttmaintpath[9]='\0';
	    frtosLog.notice(F("mqttmaintpath: %s"),station.mqttmaintpath);

	    // not in django model !
	    //strncpy (station.mqttrpcpath, element["fields"]["mqttrpcpath"].as< const char*>(),9);
	    //station.mqttrpcpath[9]='\0';
	    //frtosLog.notice(F("mqttrpcpath: %s"),station.mqttrpcpath);
	    
	    status_station = true;
	  }
	}

	if  (element["model"] == "stations.board"){
	  if (element["fields"]["slug"] == station.boardslug){
	    if (element["fields"]["active"]){
	      frtosLog.notice(F("board found!"));
	      status_board = true;
	    }
	  }
	}
	
	if  (element["model"] == "stations.transportmqtt"){
	  if (element["fields"]["board"][0] == station.boardslug){
	    if (element["fields"]["active"]){
	      frtosLog.notice(F("board transportmqtt found!"));
	      station.sampletime=element["fields"]["mqttsampletime"];
	      frtosLog.notice(F("station.sampletime: %d"),station.sampletime);

	      if (!element["fields"]["mqttserver"].isNull()){
		strncpy (station.mqtt_server, element["fields"]["mqttserver"].as< const char*>(),40);
		station.mqtt_server[40]='\0';
		frtosLog.notice(F("station.mqtt_server: %s"),station.mqtt_server);
	      }
	      
	      if (!element["fields"]["mqttuser"].isNull()){
		strncpy (station.user, element["fields"]["mqttuser"].as< const char*>(),9);
		station.user[9]='\0';
		frtosLog.notice(F("station.user: %s"),station.user);
	      }

	      status_board_mqtt = true;
	    }
	  }
	}

	if  (element["model"] == "stations.transportespnow"){
 	  if (element["fields"]["board"][0] == station.boardslug){
	    if (element["fields"]["active"]){
	      frtosLog.notice(F("board transportespnow found!"));
	      if(element["fields"]["espnowtype"] == 2){
		frtosLog.notice(F("station.espnowtype: satellite"));
		station.sampletime=element["fields"]["espnowsampletime"];
		frtosLog.notice(F("station.sampletime: %d"),station.sampletime);
		station.nowsat=true;
		status_board_espnow = true;
	      }else if (element["fields"]["espnowtype"] == 1){
		frtosLog.notice(F("station.espnowtype: master"));
		station.nowmas=true;
	      }
	    }
	  }
	}
	
	if  (element["model"] == "stations.transporttcpip"){
	  if (element["fields"]["board"][0] == station.boardslug){
	    if (element["fields"]["active"]){
	      frtosLog.notice(F("board transporttcpip found!"));

	      if (!element["fields"]["ntpserver"].isNull()){
		strncpy (station.ntp_server, element["fields"]["ntpserver"].as< const char*>(),40);
		station.ntp_server[40]='\0';
		frtosLog.notice(F("ntp_server: %s"),station.ntp_server);
	      }
	      status_board_tcpip = true;	      
	    }
	  }
	}

	
	if  (element["model"] == "stations.sensor"){
	  if (element["fields"]["active"]){
	    if (element["fields"]["board"][0] == station.boardslug){
	      if (measure_data.sensors_count < SENSORS_MAX) {
		frtosLog.notice(F("station sensor found!"));
		strncpy (measure_data.sensors[measure_data.sensors_count].driver , element["fields"]["driver"].as< const char*>(),SENSORDRIVER_DRIVER_LEN);
		frtosLog.notice(F("driver: %s"),measure_data.sensors[measure_data.sensors_count].driver);
		strncpy (measure_data.sensors[measure_data.sensors_count].type , element["fields"]["type"][0].as< const char*>(),SENSORDRIVER_TYPE_LEN);
		frtosLog.notice(F("type: %s"),measure_data.sensors[measure_data.sensors_count].type);
		strncpy (measure_data.sensors[measure_data.sensors_count].timerange, element["fields"]["timerange"].as< const char*>(),SENSORDRIVER_META_LEN);
		frtosLog.notice(F("timerange: %s"),measure_data.sensors[measure_data.sensors_count].timerange);
		strncpy (measure_data.sensors[measure_data.sensors_count].level, element["fields"]["level"].as< const char*>(),SENSORDRIVER_META_LEN);
		frtosLog.notice(F("level: %s"),measure_data.sensors[measure_data.sensors_count].level);
		measure_data.sensors[measure_data.sensors_count].address = element["fields"]["address"];	    
		frtosLog.notice(F("address: %d"),measure_data.sensors[measure_data.sensors_count].address);

		if (strcmp(measure_data.sensors[measure_data.sensors_count].type,"PMS")==0) pmspresent=true;
		
		measure_data.sensors_count++;
	      }
	      status_sensors = true;
	    }
	  }
	}

	if  (element["model"] == "stations.stationconstantdata"){
	  if (element["fields"]["active"]){
	    frtosLog.notice(F("station constant data found!"));
	    if (station.constantdata_count >= MAX_CONSTANTDATA_COUNT) {
	      frtosLog.error(F("too many station constant data entries"));
	      status_constantdata = false;
	      continue;
	    }
	    char btable[7];
	    strncpy (btable, element["fields"]["btable"].as< const char*>(),6);
	    btable[6]='\0';
	    frtosLog.notice(F("btable: %s"),btable);
	    char value[31];
	    strncpy (value, element["fields"]["value"].as< const char*>(),30);
	    value[30]='\0';
	    frtosLog.notice(F("value: %s"),value);
	
	    strcpy(station.constantdata[station.constantdata_count].btable,btable);
	    strcpy(station.constantdata[station.constantdata_count].value,value);
	    station.constantdata_count++;
	  }
	}
      }

      if (status_board_mqtt && status_board_espnow){
	frtosLog.error(F("error in station configuration: MQTT and ESPNOW transport enabled"));
	status = 3;
	pixels.setPixelColor(0, pixels.Color(255, 0, 0));      
	pixels.show();
	delay(5000);
      } else {
      
	status = status_constantdata
	    ? (int)!(status_station && status_board
		    && (status_board_mqtt || status_board_espnow)
		    && (status_board_tcpip|| status_board_espnow)
		    && status_board_espnow ? status_sensors: true)
	    : 3;    // master board can have no sensors
	//Variable 'status' is reassigned a value before the old one has been used.
      }
    } else {
      frtosLog.error(F("error parsing array: %s"),error.c_str());
      //analogWrite(LED_PIN,973);
      pixels.setPixelColor(0, pixels.Color(255, 0, 0));      
      pixels.show();
      delay(5000);
      status = 2;
    }

  }else{
    status=1;
  }
  return status;
}

// read configuration from EEPROM and put it in station structure
void readconfig() {

  if (LittleFS.exists("/config.json")) {
    //file exists, reading and loading
    frtosLog.notice(F("reading config file"));
    File configFile = LittleFS.open("/config.json", "r");
    if (configFile) {
      frtosLog.notice(F("opened config file"));
      DynamicJsonDocument doc(500);
      DeserializationError error = deserializeJson(doc,configFile);
      if (!error) {
	//json.printTo(Serial);
	
	if (doc.containsKey("rmap_server") &&
	    !copyStringToBuffer(station.server, sizeof(station.server),
	                        doc["rmap_server"].as<const char*>())) {
	  frtosLog.error(F("invalid rmap_server in local config"));
	}
	if (doc.containsKey("rmap_user") &&
	    !copyStringToBuffer(station.user, sizeof(station.user),
	                        doc["rmap_user"].as<const char*>())) {
	  frtosLog.error(F("invalid rmap_user in local config"));
	}
	if (doc.containsKey("rmap_password") &&
	    !copyStringToBuffer(station.password, sizeof(station.password),
	                        doc["rmap_password"].as<const char*>())) {
	  frtosLog.error(F("invalid rmap_password in local config"));
	}
	if (doc.containsKey("rmap_stationslug") &&
	    !copyStringToBuffer(station.stationslug, sizeof(station.stationslug),
	                        doc["rmap_stationslug"].as<const char*>())) {
	  frtosLog.error(F("invalid rmap_stationslug in local config"));
	}
	if (doc.containsKey("rmap_boardslug") &&
	    !copyStringToBuffer(station.boardslug, sizeof(station.boardslug),
	                        doc["rmap_boardslug"].as<const char*>())) {
	  frtosLog.error(F("invalid rmap_boardslug in local config"));
	}
	
	frtosLog.notice(F("loaded config parameter:"));
	frtosLog.notice(F("server: %s"),station.server);
	frtosLog.notice(F("user: %s"),station.user);
	frtosLog.notice(F("stationslug: %s"),station.stationslug);
	frtosLog.notice(F("boardslug: %s"),station.boardslug);
	
      } else {
	frtosLog.error(F("failed to deserialize json config %s"),error.c_str());
      }
      configFile.close();
    } else {
      frtosLog.error(F("error reading config file"));	
    }
  } else {
    frtosLog.warning(F("config file do not exist"));
  }
  //end read
}

// write configuration to EEPROM from station structure
void writeconfig() {;
  
  //save the custom parameters to FS
  frtosLog.notice(F("saving config"));
  //DynamicJsonDocument jsonBuffer;
  DynamicJsonDocument json(500);
    
  json["rmap_server"] = station.server;
  json["rmap_user"] = station.user;
  json["rmap_password"] = station.password;
  json["rmap_stationslug"] = station.stationslug;
  json["rmap_boardslug"] = station.boardslug;
  
  File configFile = LittleFS.open("/config.json", "w");
  if (!configFile) {
    frtosLog.error(F("failed to open config file for writing"));
    return;
  }

  //json.printTo(Serial);
  serializeJson(json,configFile);
  configFile.close();
  frtosLog.notice(F("saved config parameter"));
}

// print status and summary it for display and manage LED
void displayStatus()
{
  rssi=WiFi.RSSI();
  frtosLog.notice(F("WiFi signal strength (RSSI): %d dBm"),rssi);

  if (rssi < 0 ) {
    if (stimawifiStatus.rssi != ok && rssi > RSSILIMIT + 5) {
      stimawifiStatus.rssi = ok;
    } else if (stimawifiStatus.rssi != error && rssi < RSSILIMIT -5) {
      stimawifiStatus.rssi = error;
    }
  }
  
  bool light=true;
  
  frtosLog.notice(F("status measure  : novalue %d, sensor   %d, geodef  %d"),stimawifiStatus.measure.novalue,stimawifiStatus.measure.sensor,stimawifiStatus.measure.geodef);
  frtosLog.notice(F("status publish  : connect %d, publish  %d"),stimawifiStatus.publish.connect,stimawifiStatus.publish.publish);
  frtosLog.notice(F("status db       : sdcard  %d, database %d, archive %d"),stimawifiStatus.db.sdcard,stimawifiStatus.db.database,stimawifiStatus.db.archive);
  frtosLog.notice(F("status stimawifi: rtc     %d, rssi     %d"),stimawifiStatus.rtc,stimawifiStatus.rssi);
  if (strcmp(station.ident,"") != 0){
    frtosLog.notice(F("status gps      : receive %d" ),stimawifiStatus.gps.receive);
    frtosLog.notice(F("status udp      : receive %d" ),stimawifiStatus.udp.receive);
  }
  if (station.nowsat){
    frtosLog.notice(F("status nowsat   : rssi    %d"),stimawifiStatus.nowsat.rssi);
  }  
  
  frtosLog.notice(F("status measure  : noheap  %d, stack    %d"),stimawifiStatus.measure.no_heap_memory,stimawifiStatus.measure.memory_collision);
  frtosLog.notice(F("status publish  : noheap  %d, stack    %d"),stimawifiStatus.publish.no_heap_memory,stimawifiStatus.publish.memory_collision);
  frtosLog.notice(F("status db       : noheap  %d, stack    %d"),stimawifiStatus.db.no_heap_memory,stimawifiStatus.db.memory_collision);
  frtosLog.notice(F("status stimawifi: noheap  %d, stack    %d"),stimawifiStatus.no_heap_memory,stimawifiStatus.memory_collision);
  if (strcmp(station.ident,"") != 0){
    frtosLog.notice(F("status gps      : noheap  %d, stack    %d"),stimawifiStatus.gps.no_heap_memory,stimawifiStatus.gps.memory_collision);
    frtosLog.notice(F("status udp      : noheap  %d, stack    %d"),stimawifiStatus.udp.no_heap_memory,stimawifiStatus.udp.memory_collision);
  }
  if (station.nowsat){
    frtosLog.notice(F("status nowsat   : noheap  %d, stack    %d"),stimawifiStatus.nowsat.no_heap_memory,stimawifiStatus.nowsat.memory_collision);
  }  
  if (station.nowmas){
    frtosLog.notice(F("status nowmas   : noheap  %d, stack    %d"),stimawifiStatus.now.no_heap_memory,stimawifiStatus.now.memory_collision);
  }    
  
  // collect error in summary  
  //  data.status.summary.err_power_on= false;	
  //  data.status.summary.err_reboot=	false;
  stimawifiStatus.summary.err_georef |= 	   ((strcmp(station.ident,"") != 0) && (stimawifiStatus.gps.receive == error && stimawifiStatus.udp.receive == error));

  stimawifiStatus.summary.err_sdcard |=  	   stimawifiStatus.db.sdcard == error;  
  stimawifiStatus.summary.err_db |=  	           stimawifiStatus.db.database == error;
  stimawifiStatus.summary.err_archive |=  	   stimawifiStatus.db.archive == error;  
  stimawifiStatus.summary.err_mqtt_publish |=      stimawifiStatus.publish.publish == error;
  stimawifiStatus.summary.err_mqtt_connect |=      stimawifiStatus.publish.connect == error;
  stimawifiStatus.summary.err_geodef |=	           stimawifiStatus.measure.geodef  == error;
  stimawifiStatus.summary.err_sensor |=	           stimawifiStatus.measure.sensor  == error;
  stimawifiStatus.summary.err_novalue |=           stimawifiStatus.measure.novalue == error;
  stimawifiStatus.summary.err_rtc |=  	           stimawifiStatus.rtc == error;  
  stimawifiStatus.summary.err_memory |=  	   stimawifiStatus.db.memory_collision == error || stimawifiStatus.db.no_heap_memory == error ||
                                                   stimawifiStatus.publish.memory_collision == error || stimawifiStatus.publish.no_heap_memory == error ||
                                                   stimawifiStatus.measure.memory_collision == error || stimawifiStatus.measure.no_heap_memory == error ||
                                                   stimawifiStatus.udp.memory_collision == error || stimawifiStatus.udp.no_heap_memory == error ||
                                                   stimawifiStatus.gps.memory_collision == error || stimawifiStatus.gps.no_heap_memory == error ||
                                                   stimawifiStatus.now.memory_collision == error || stimawifiStatus.now.no_heap_memory == error ||
                                                   stimawifiStatus.nowsat.memory_collision == error || stimawifiStatus.nowsat.no_heap_memory == error ||
                                                   stimawifiStatus.memory_collision == error || stimawifiStatus.no_heap_memory == error ;
  stimawifiStatus.summary.err_rssi |=              stimawifiStatus.rssi == error;
    
  // start with unknown BLACK
  strcpy(status,"Stat: unknown");
  uint32_t color = pixels.Color(0,0,0);

  // if one not unknown then BLUE
  if (    stimawifiStatus.measure.novalue != unknown || stimawifiStatus.measure.sensor  != unknown || stimawifiStatus.measure.geodef  != unknown
	  || stimawifiStatus.publish.connect != unknown || stimawifiStatus.publish.publish != unknown
	  || stimawifiStatus.rtc != unknown || stimawifiStatus.rssi != unknown
	  || stimawifiStatus.db.sdcard != unknown || stimawifiStatus.db.database != unknown || stimawifiStatus.db.archive != unknown
	  || ((strcmp(station.ident,"") != 0) && (stimawifiStatus.gps.receive != unknown || stimawifiStatus.udp.receive != unknown))) {
    strcpy(status,"Stat: working");
    color = pixels.Color(0,0,255);
    light=true;
  }

  // elaborate unknown for mobile status
  status_mobile=unknown;
  
  // if all OK then GREEN
  if (    stimawifiStatus.measure.novalue == ok && stimawifiStatus.measure.sensor  == ok && stimawifiStatus.measure.geodef  == ok
	  &&  stimawifiStatus.publish.connect == ok && stimawifiStatus.publish.publish == ok
	  &&  stimawifiStatus.db.sdcard == ok && stimawifiStatus.db.database == ok && stimawifiStatus.db.archive == ok
	  &&  stimawifiStatus.db.database == ok && stimawifiStatus.db.archive == ok
	  &&  stimawifiStatus.rtc == ok
	  &&  stimawifiStatus.db.memory_collision == ok && stimawifiStatus.db.no_heap_memory == ok
          &&  stimawifiStatus.publish.memory_collision == ok && stimawifiStatus.publish.no_heap_memory == ok
          &&  stimawifiStatus.measure.memory_collision == ok && stimawifiStatus.measure.no_heap_memory == ok
	  &&  stimawifiStatus.memory_collision == ok && stimawifiStatus.no_heap_memory == ok
          &&  ((strcmp(station.ident,"") == 0)    // fixed
	       || (strcmp(station.ident,"") != 0  // mobile
		   && (
		       stimawifiStatus.udp.memory_collision == ok && stimawifiStatus.udp.no_heap_memory == ok
		       &&  stimawifiStatus.gps.memory_collision == ok && stimawifiStatus.gps.no_heap_memory == ok)
		   )
	       )
	  &&  stimawifiStatus.rssi == ok
	  &&  ((strcmp(station.ident,"") == 0)    // fixed
	       || (strcmp(station.ident,"") != 0  // mobile
		   && (stimawifiStatus.gps.receive == ok || stimawifiStatus.udp.receive == ok)
		   )
	       )
	  ){
    strcpy(status,"Stat: OK");
    color = pixels.Color(0,255,0);
    light=true;
  }

  // elaborate OK for mobile status
  if (    stimawifiStatus.measure.novalue == ok && stimawifiStatus.measure.sensor  == ok && stimawifiStatus.measure.geodef  == ok
	  &&  stimawifiStatus.db.sdcard == ok && stimawifiStatus.db.database == ok && stimawifiStatus.db.archive == ok
	  &&  stimawifiStatus.db.database == ok && stimawifiStatus.db.archive == ok
	  &&  stimawifiStatus.db.memory_collision == ok && stimawifiStatus.db.no_heap_memory == ok
          &&  stimawifiStatus.publish.memory_collision == ok && stimawifiStatus.publish.no_heap_memory == ok
          &&  stimawifiStatus.measure.memory_collision == ok && stimawifiStatus.measure.no_heap_memory == ok
	  &&  stimawifiStatus.memory_collision == ok && stimawifiStatus.no_heap_memory == ok
	  &&  stimawifiStatus.udp.memory_collision == ok && stimawifiStatus.udp.no_heap_memory == ok
	  &&  stimawifiStatus.gps.memory_collision == ok && stimawifiStatus.gps.no_heap_memory == ok
	  &&  stimawifiStatus.gps.receive == ok || stimawifiStatus.udp.receive == ok
	  ){
    status_mobile=ok;
  }
  
  // if one is error then RED
  if (      stimawifiStatus.measure.novalue == error
	 || stimawifiStatus.measure.sensor  == error
	 || stimawifiStatus.measure.geodef  == error
	 || stimawifiStatus.publish.connect == error
	 || stimawifiStatus.publish.publish == error
	 || stimawifiStatus.db.sdcard == error
	 || stimawifiStatus.db.database == error
	 || stimawifiStatus.db.archive == error
	 || stimawifiStatus.rtc == error
	 || stimawifiStatus.db.memory_collision == error || stimawifiStatus.db.no_heap_memory == error
         || stimawifiStatus.publish.memory_collision == error || stimawifiStatus.publish.no_heap_memory == error
         || stimawifiStatus.measure.memory_collision == error || stimawifiStatus.measure.no_heap_memory == error
         || stimawifiStatus.udp.memory_collision == error || stimawifiStatus.udp.no_heap_memory == error
	 || stimawifiStatus.gps.memory_collision == error || stimawifiStatus.gps.no_heap_memory == error
	 || stimawifiStatus.memory_collision == error || stimawifiStatus.no_heap_memory == error
	 || stimawifiStatus.rssi == error	    
	 || ((strcmp(station.ident,"") != 0) && (stimawifiStatus.gps.receive == error && stimawifiStatus.udp.receive == error))){
    strcpy(status,"Stat: Error");
    color = pixels.Color(255,0,0);
    light = true;
  }

  // elaborate error for mobile status
  if (      stimawifiStatus.measure.novalue == error
	 || stimawifiStatus.measure.sensor  == error
	 || stimawifiStatus.measure.geodef  == error
	 || stimawifiStatus.db.sdcard == error
	 || stimawifiStatus.db.database == error
	 || stimawifiStatus.db.memory_collision == error || stimawifiStatus.db.no_heap_memory == error
         || stimawifiStatus.publish.memory_collision == error || stimawifiStatus.publish.no_heap_memory == error
         || stimawifiStatus.measure.memory_collision == error || stimawifiStatus.measure.no_heap_memory == error
         || stimawifiStatus.udp.memory_collision == error || stimawifiStatus.udp.no_heap_memory == error
	 || stimawifiStatus.gps.memory_collision == error || stimawifiStatus.gps.no_heap_memory == error
	 || stimawifiStatus.memory_collision == error || stimawifiStatus.no_heap_memory == error
	 || ((strcmp(station.ident,"") != 0) && (stimawifiStatus.gps.receive == error && stimawifiStatus.udp.receive == error))){
    status_mobile=error;
  }

  // message on display
  display_summary_data();

  if (light){   // set neopixel
    pixels.setPixelColor(0, color);
  }else{
    pixels.setPixelColor(0, pixels.Color(0,0,0));    
  }
  pixels.show();
}

// send signal to DB thread for recovery unsent data from DB on SD card
void dataRecovery() {
  recoverysemaphore.Give();
}

// send signal to measure thread to start measuremets
void measureAndPublish() {
  threadMeasure.Notify();
}

// reboot ESP
void reboot() {
  //threadPublish.mqttDisconnect();
  //reset and try again, or maybe put it to deep sleep
  ESP.restart();
  delay(5000);
}

// reboot ESP if not recoverable operations are running
void protectedReboot() {
  // do not reboot if archive data recovery RPC is running on finite state machine
  if (threadDb.getArchiveRecoveryState() != ARCHIVE_RECOVERY_NONE) return;
  reboot();
}

// prefix for logging system
void logPrefix(Print* _logOutput) {
  char dt[DATE_TIME_STRING_LENGTH];
  snprintf(dt, DATE_TIME_STRING_LENGTH, "%04u-%02u-%02uT%02u:%02u:%02u", year(), month(), day(), hour(), minute(), second());
  _logOutput->print("#");
  _logOutput->print(dt);
  _logOutput->print(" ");
}

// suffix for logging system
void logSuffix(Print* _logOutput) {
  _logOutput->print('\n');
  _logOutput->flush();  // we use this to flush every log message
}


// arduino setup routine
void setup() {
  setup_common();
  if (station.nowsat){
    setup_satellite_1();
    setup_threads();
    setup_satellite_2();
  } else {
    setup_master();
    setup_threads();
  }
  
  //esp_task_wdt_init(60, true);
  //enableLoopWDT();
  //disableLoopWDT();
  //rtc_wdt_protect_off();
  //rtc_wdt_disable();
  //wdt_hal_disable();  
}


// arduino setup routine part 1
void setup_common() {
  // put your setup code here, to run once in Arduin task:

  /*
  #include "soc/soc.h"
  #include "soc/rtc_cntl_reg.h"
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); //disable Brownout detector
  */
  
  // Initialize GPIO, library and sensors
  pinMode(RESET_PIN, INPUT_PULLUP);
  
  pixels.begin();            //INITIALIZE NeoPixel strip object (REQUIRED)
  pixels.clear();            // Turn OFF all pixels ASAP
  pixels.setBrightness(25);  // Set BRIGHTNESS (max = 255)
  
  /*
  pinMode(PMS_RESET, OUTPUT);
  //reset pin for sensor
  digitalWrite(PMS_RESET,LOW); // reset low
  delay(500);
  digitalWrite(PMS_RESET,HIGH);
  */
  
  //Serial.setTxTimeoutMs(0);  // https://github.com/espressif/arduino-esp32/issues/6983
  delay(5000);
  Serial.begin(115200);
  //Serial.setDebugOutput(true);

  // set summary status from one CPU only
  set_status_summary();

  stimawifiStatus.rtc=unknown;
  stimawifiStatus.rssi=unknown;
  stimawifiStatus.no_heap_memory=ok;
  stimawifiStatus.memory_collision=ok;

  // print esp reset and wakeup reason
  print_reset_reason();
  print_wakeup_reason();
  
  /*
  Serial.println("CPU0 reset reason:");
  print_reset_reason(rtc_get_reset_reason(0));
  verbose_print_reset_reason(rtc_get_reset_reason(0));

  #if defined(ARDUINO_LOLIN_S3_MINI)
  Serial.println("CPU1 reset reason:");
  print_reset_reason(rtc_get_reset_reason(1));
  verbose_print_reset_reason(rtc_get_reset_reason(1));
  #endif
  */
  
  if (esprtc.getYear() > 2020){
    // sync ESP RTC with time of Timelib
    setTime(esprtc.getEpoch());
  }

  // manage reset button in hardware (RESET_PIN) or in software (I2C)
  reset=digitalRead(RESET_PIN) == LOW;
  if (button.get() == 0)
  {
    if (button.BUTTON_A)
    {
      //String keyString[] = {"None", "Press", "Long Press", "Double Press", "Hold"};
      //Serial.print(F("BUTTON A: "));
      //Serial.println(keyString[button.BUTTON_A]);
      if (button.BUTTON_A == KEY_VALUE_HOLD) reset=true;
    }
  }

  if (reset) {

    Serial.println(F("Try to reformat SD card."));
    SPI.begin(SCK, MISO, MOSI, SS); //SCK, MISO, MOSI, SS

    // SdCardFactory constructs and initializes the appropriate card.
    SdCardFactory cardFactory;
    ExFatFormatter exFatFormatter;
    FatFormatter fatFormatter;
    uint8_t  sectorBuffer[512];
    SdCard* m_card = cardFactory.newCard(SdSpiConfig(SS, DEDICATED_SPI));
    if (!m_card) {
      Serial.println(F("Invalid SD_CONFIG"));
    } else if (m_card->errorCode()) {
      if (m_card->errorCode() == SD_CARD_ERROR_CMD0) {
	Serial.println(F("No card, wrong chip select pin, or wiring error?"));
      }
      Serial.print(F("SD errorCode: "));
      printSdErrorSymbol(&Serial, m_card->errorCode());
      Serial.print(F(" = "));
      Serial.println(m_card->errorCode());
      Serial.print(F("SD errorData = "));
      Serial.println(int(m_card->errorData()));
    }else{
      uint32_t cardSectorCount = m_card->sectorCount();
      if (!cardSectorCount){
	Serial.println(F("Error: get sector count failed."));
      }else{
	// Format exFAT if larger than 32GB.
	bool rtn = cardSectorCount > 67108864
	  ? exFatFormatter.format(m_card, sectorBuffer, &Serial)
	  : fatFormatter.format(m_card, sectorBuffer, &Serial);
	
	if (rtn){
	  Serial.println(F("OK SD card formatted."));
	}
      }
    }

    m_card->end();

    //ESP32 supports three RF calibration methods during RF initialization
    //Full calibration takes 100 ms longer than the partial
    //calibration method. If boot duration is not of critical
    //importance to the application, the full calibration method is
    //recommended.
    //Flush saved calibration data
    esp_phy_erase_cal_data_in_nvs();
  }
    
  // if loggin on SDcard is enabled initialize SDcard
  // initialize logging
#if (ENABLE_SDCARD_LOGGING)

  Serial.println("\nInitializing SD card..." );

  SPI.begin(SCK, MISO, MOSI, SS); //SCK, MISO, MOSI, SS
  //SPI.setDataMode(SPI_MODE3);
  //bool begin(uint8_t ssPin=SS, SPIClass &spi=SPI, uint32_t frequency=SPICLOCK, const char * mountpoint="/sd", uint8_t max_files=5, bool format_if_empty=false)
  if (!SD.begin(SS,SPI,SPICLOCK, "/sd",SDMAXFILE, false)){
    stimawifiStatus.db.sdcard=error;
    Serial.println   (F("initialization failed. Things to check:"));
    Serial.println   (F("* is a card inserted?"));
    Serial.println   (F("* is your wiring correct?"));
    Serial.println   (F("* did you change the chipSelect pin to match your shield or module?"));
  } else {
    Serial.println   (F("Wiring is correct and a card is present."));
    stimawifiStatus.db.sdcard=ok;
    logFile = SD.open(SDCARD_LOGGING_FILE_NAME, FILE_APPEND);
    if (logFile) {
      //logFile.seekEnd(0);
      frtosLog.begin(LOG_LEVEL, &loggingStream,loggingmutex);
      //Log.begin(LOG_LEVEL_VERBOSE, &loggingStream);
    } else {
      frtosLog.begin(LOG_LEVEL, &Serial,loggingmutex);
      //Log.begin(LOG_LEVEL_VERBOSE, &Serial);
      frtosLog.error(F("logging begin with sdcard\n"));
    }
  }
#else
  // Pass log level, whether to show log level, and print interface.
  // Available levels are:
  // LOG_LEVEL_SILENT, LOG_LEVEL_FATAL, LOG_LEVEL_ERROR, LOG_LEVEL_WARNING, LOG_LEVEL_NOTICE, LOG_LEVEL_VERBOSE
  // Note: if you want to fully remove all logging code, change #define LOG_LEVEL ....
  //       this will significantly reduce your project size

  // set runtime log level to the same of compile time
  frtosLog.begin(LOG_LEVEL, &Serial,loggingmutex);

  /*
  // enable to get logging from library (no mutex protected)
  Log.begin(LOG_LEVEL_VERBOSE, &Serial);
  Log.setPrefix(logPrefix); // Uncomment to get timestamps as prefix
  Log.setSuffix(logSuffix); // Uncomment to get newline as suffix
  */
  
#endif

  frtosLog.setPrefix(logPrefix); // Uncomment to get timestamps as prefix
  frtosLog.setSuffix(logSuffix); // Uncomment to get newline as suffix
  frtosLog.notice(F("Started"));
  frtosLog.notice(F("Version: " SOFTWARE_VERSION));
  frtosLog.notice(F("Total PSRAM: %d"), ESP.getPsramSize());
  uintptr_t start = (uintptr_t)&_rtc_data_start;
  uintptr_t end   = (uintptr_t)&_rtc_data_end;
  frtosLog.notice(F("RTC used data: %d bytes on 8192 total"), (unsigned)(end - start));
  
  // two different display with different dimension are managed with two different I2C address
  // check return value of
  // the Write.endTransmisstion to see if
  // a device did acknowledge to the address.  
  {
    LockGuard guard(i2cmutex);

    Wire.begin();
    //Wire.begin(SDA_PIN,SCL_PIN);
    if (!Wire.setClock(I2C_BUS_CLOCK)) frtosLog.error(F("setting I2C bus clock"));
    Wire.setTimeOut(I2C_BUS_TIMEOUT);
    delay(50);

    for (uint8_t retry=0; retry < 3 ; retry++) {
      Wire.beginTransmission(OLEDI2CADDRESS_128X64);
      if (Wire.endTransmission() == 0) {
	u8g2 = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0);
	u8g2->setI2CAddress(OLEDI2CADDRESS_128X64*2);
	u8g2->begin();
	u8g2->setFont(u8g2_font_6x10_tf);
	CH=10;
	oledpresent=true;
	break;
      }
      
      Wire.beginTransmission(OLEDI2CADDRESS_64X48);
      if (Wire.endTransmission() == 0) {
	u8g2 = new U8G2_SSD1306_64X48_ER_F_HW_I2C(U8G2_R0);
	u8g2->setI2CAddress(OLEDI2CADDRESS_64X48*2);
	u8g2->begin();
	u8g2->setFont(u8g2_font_5x7_tf);      
	CH=7;
	oledpresent=true;
	break;
      }
    }
    
    if (oledpresent) {
      frtosLog.notice(F("OLED Found"));
      u8g2->setFontMode(0); // enable transparent mode, which is faster
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("Starting up!"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("Version:"));
      u8g2->setCursor(0, 3*CH); 
      u8g2->print(F(SOFTWARE_VERSION));
      u8g2->sendBuffer();
    }else{
      frtosLog.notice(F("OLED NOT Found"));
    }
  }
  pixels.setPixelColor(0, pixels.Color(255, 0, 255));
  pixels.show();
  delay(3000);
  
  /*
  char esp_chipid[11];
  itoa(ESP.getChipId(),esp_chipid,10);
  frtosLog.notice(F("esp_chipid: %s "),esp_chipid );
  */
  
  if (reset) {
    frtosLog.notice(F("clean FS"));
    if (oledpresent) {
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("Clean FS"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("Reset wifi"));
      u8g2->setCursor(0, 3*CH); 
      u8g2->print(F("Reset conf"));
      u8g2->sendBuffer();
      delay(3000);
    }
    // reset configuration on  on EEPROM
    LittleFS.begin(false,"/littlefs",LFMAXFILE);    
    LittleFS.format();
    frtosLog.notice(F("user request Reset wifi configuration"));
    wifiManager.resetSettings();
  }
  
  //read configuration from FS json
  frtosLog.notice(F("mounting FS..."));
  if (LittleFS.begin()) {
    frtosLog.notice(F("mounted LittleFS file system"));
    readconfig();    
  } else {
    frtosLog.error(F("failed to mount FS"));
    frtosLog.warning(F("Reformat LittleFS"));
    LittleFS.begin();    
    LittleFS.format();
    frtosLog.warning(F("littlefs error Reset wifi configuration"));
    wifiManager.resetSettings();
    
    if (oledpresent) {
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("Mount FS"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("Failed"));
      u8g2->setCursor(0, 3*CH); 
      u8g2->print(F("RESET"));
      u8g2->setCursor(0, 4*CH); 
      u8g2->print(F("CONFIGURATION"));
      u8g2->sendBuffer();
      delay(3000);
    }
  }
  
  String local_config  = read_local_rmap_config();
  rmap_config(local_config);

}


void setup_satellite_1() {

  // initialize RTC with mutex
  frtosRTC.begin(RTC,i2cmutex);
  
  if (timeStatus() != timeSet) {
    if (frtosRTC.isRunning() && (year(frtosRTC.get()) > 2020)){
      frtosLog.notice(F("Getted time from RTC"));
      stimawifiStatus.rtc=ok;
      setSyncProvider(rtc_set_time);   // the function to get the time from the RTC
    }else{
      stimawifiStatus.rtc=error;
    }
  }
}

void setup_satellite_2() {
  dataRecovery();
  measureAndPublish();
}

// arduino setup routine for master station
void setup_master() {

  String local_config  = read_local_rmap_config();

  frtosLog.notice("stack setup1: %d",uxTaskGetStackHighWaterMark(NULL));
  
  if (local_config == String()) {
    frtosLog.notice(F("station configuration not found!"));
    frtosLog.notice(F("no station conf; Reset wifi configuration"));
    wifiManager.resetSettings();
  }
  
  // initialize RTC with mutex
  frtosRTC.begin(RTC,i2cmutex);
  
  // configure NTP
  // set notification call-back function
  sntp_set_time_sync_notification_cb( timeavailable );
  /**
   * NTP server address could be acquired via DHCP,
   *
   * NOTE: This call should be made BEFORE esp32 acquires IP address via DHCP,
   * otherwise SNTP option 42 would be rejected by default.
   * NOTE: configTime() function call if made AFTER DHCP-client run
   * will OVERRIDE acquired NTP server address
   */
  sntp_servermode_dhcp(1);
  configTime(0, 0, station.ntp_server);
  sntp_setservername(0, station.ntp_server);
  sntp_set_sync_mode(SNTP_SYNC_MODE_IMMED);
  //sntp_setoperatingmode(SNTP_OPMODE_POLL);

  // The extra parameters to be configured (can be either global or just in the setup)
  // After connecting, parameter.getValue() will get you the configured value
  // id/name placeholder/prompt default length
  WiFiManagerParameter custom_rmap_server("server", "rmap server", station.server, 41);
  WiFiManagerParameter custom_rmap_user("user", "rmap user", station.user, 10);
  WiFiManagerParameter custom_rmap_password("password", "station password", station.password, 31, "type = \"password\"");
  WiFiManagerParameter custom_rmap_stationslug("stationslug", "station slug", station.stationslug, 31);
  WiFiManagerParameter custom_rmap_boardslug("boardslug", "board slug", station.boardslug, 31);

  //add all your parameters here
  wifiManager.addParameter(&custom_rmap_server);
  wifiManager.addParameter(&custom_rmap_user);
  wifiManager.addParameter(&custom_rmap_password);
  wifiManager.addParameter(&custom_rmap_stationslug);
  wifiManager.addParameter(&custom_rmap_boardslug);

  //set config save notify callback
  wifiManager.setSaveConfigCallback(saveConfigCallback);

  //set static ip
  //wifiManager.setSTAStaticIPConfig(IPAddress(10,0,1,99), IPAddress(10,0,1,1), IPAddress(255,255,255,0));
  
  //set minimum quality of signal so it ignores AP's under that quality
  //defaults to 8%
  //wifiManager.setMinimumSignalQuality();
  
  //sets timeout until configuration portal gets turned off
  //useful to make it all retry or go to sleep
  //in seconds
  wifiManager.setConfigPortalTimeout(240);

  // USE THIS OPTIONS WITH WIFIMANAGER VERSION 2
  //if false, timeout captive portal even if a STA client connected to softAP (false), suggest disabling if captiveportal is open
  wifiManager.setAPClientCheck(false);
  //if true, reset timeout when webclient connects (true), suggest disabling if captiveportal is open    
  wifiManager.setWebPortalClientCheck(false);
  // sets number of retries for autoconnect, force retry after wait failure exit
  wifiManager.setConnectRetries(3);
  //sets timeout for which to attempt connecting on saves, useful if there are bugs in esp waitforconnectloop
  wifiManager.setConnectTimeout(10);
  // set WiFi TX power
  wifiManager.setTxPower(WIFI_TX_POWER);
  
  if (oledpresent) {
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("ssed:"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F(WIFI_SSED));
      u8g2->setCursor(0, 3*CH); 
      u8g2->print(F("password:"));
      u8g2->setCursor(0, 4*CH); 
      u8g2->print(F(WIFI_PASSWORD));
      u8g2->sendBuffer();
  }
  
  //fetches ssid and pass and tries to connect
  //if it does not connect it starts an access point with the specified name
  //here  "AutoConnectAP"
  //and goes into a blocking loop awaiting configuration
  wifiManager.setDebugOutput(true);
  wifiManager.setWiFiAutoReconnect(true);
  if (!wifiManager.autoConnect(WIFI_SSED,WIFI_PASSWORD)) {
    frtosLog.error(F("failed to connect and hit timeout"));
    if (oledpresent) {
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("WIFI KO"));
      u8g2->sendBuffer();
  }
    delay(3000);
    //WiFi.disconnect(true);
    //esp_wifi_stop();
    //reboot();
  }else{
    //if you get here you have connected to the WiFi
    //WiFi.setAutoReconnect(true);
    wifiManager.setDisableConfigPortal(true);
    frtosLog.notice(F("connected... good!"));
    frtosLog.notice(F("local ip: %s"),WiFi.localIP().toString().c_str());
    frtosLog.notice(F("WiFi tx power: %d"),WiFi.getTxPower());
    pixels.setPixelColor(0, pixels.Color(0, 255, 0));
    pixels.show();
    delay(3000);
    
    if (oledpresent) {
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("WIFI OK"));
      u8g2->sendBuffer();
      u8g2->setCursor(0, 4*CH); 
      u8g2->print(F("IP:"));
      //u8g2->setFont(u8g2_font_u8glib_4_tf);
      u8g2->print(WiFi.localIP().toString().c_str());
      //u8g2->setFont(u8g2_font_5x7_tf);
      u8g2->sendBuffer();
    }    
  }    

  frtosLog.notice("stack setup2: %d",uxTaskGetStackHighWaterMark(NULL));

  if (shouldSaveConfig){
    char server[sizeof(station.server)] = {};
    char user[sizeof(station.user)] = {};
    char password[sizeof(station.password)] = {};
    char stationslug[sizeof(station.stationslug)] = {};
    char boardslug[sizeof(station.boardslug)] = {};
    const bool valid_config =
        copyStringToBuffer(server, sizeof(server), custom_rmap_server.getValue()) &&
        copyStringToBuffer(user, sizeof(user), custom_rmap_user.getValue()) &&
        copyStringToBuffer(password, sizeof(password), custom_rmap_password.getValue()) &&
        copyStringToBuffer(stationslug, sizeof(stationslug), custom_rmap_stationslug.getValue()) &&
        copyStringToBuffer(boardslug, sizeof(boardslug), custom_rmap_boardslug.getValue());
    if (!valid_config) {
      frtosLog.error(F("WiFi configuration field exceeds its buffer"));
    } else {
      memcpy(station.server, server, strlen(server) + 1);
      memcpy(station.user, user, strlen(user) + 1);
      memcpy(station.password, password, strlen(password) + 1);
      memcpy(station.stationslug, stationslug, strlen(stationslug) + 1);
      memcpy(station.boardslug, boardslug, strlen(boardslug) + 1);
      writeconfig();
      if (oledpresent) {
        LockGuard guard(i2cmutex);
        u8g2->clearBuffer();
        u8g2->setCursor(0, 1*CH);
        u8g2->print(F("NEW configuration"));
        u8g2->setCursor(0, 2*CH);
        u8g2->print(F("saved"));
        u8g2->sendBuffer();
      }
    }
  }

  // check for a firmware update from server
  firmwareUpdate();

  frtosLog.notice("stack setup3: %d",uxTaskGetStackHighWaterMark(NULL));
  
  // perform remote configuration
  String remote_config = get_remote_rmap_config();
  
  if ( remote_config == String() ) {
    frtosLog.error(F("remote configuration failed"));
  }else{
    if (remote_config != local_config){
      if (write_local_rmap_config(remote_config)){
	frtosLog.notice(F("written rmap configuration"));
	local_config  = remote_config;
      }else{
	if (oledpresent){
	  LockGuard guard(i2cmutex);
	  u8g2->clearBuffer();
	  u8g2->setCursor(0, 1*CH); 
	  u8g2->print(F("Station with"));
	  u8g2->setCursor(0, 2*CH); 
	  u8g2->print(F("EEPROM problem!"));
	  u8g2->setCursor(0, 3*CH);
	  u8g2->print(F("RESTART"));
	  u8g2->sendBuffer();
	}

	frtosLog.notice("stack setup4: %d",uxTaskGetStackHighWaterMark(NULL));
	
	frtosLog.error(F("writing rmap configuration"));
	frtosLog.error(F("reboot!"));
	delay(5000);
	reboot();
      }
    }
  }

  frtosLog.notice("RMAP configuration:");
  frtosLog.notice(local_config.c_str());
  
  // if here we do not have configuration reboot
  if (rmap_config(local_config) != 0) {
    frtosLog.error(F("station not configurated"));
    //frtosLog.notice(F("Reset wifi configuration"));
    //wifiManager.resetSettings();

    if (oledpresent){
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("Station not"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("configurated!"));
      u8g2->setCursor(0, 3*CH);
      u8g2->print(F("RESTART"));
      u8g2->sendBuffer();
    }
    
    frtosLog.error(F("reboot!"));
    delay(5000);
    reboot();
  }
  
  if (reset) {
    if (oledpresent){
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setCursor(0, 1*CH); 
      u8g2->print(F("Station initialized"));
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("and configurated!"));
      u8g2->setCursor(0, 4*CH);
      u8g2->print(F("remove clear bridge"));
      u8g2->setCursor(0, 5*CH);
      u8g2->print(F("and POWER OFF"));
      u8g2->sendBuffer();
    }
    while(true){
      frtosLog.notice(F("remove clear bridge"));
      frtosLog.notice(F("and POWER OFF!"));
      delay(1000);
      pixels.setPixelColor(0, pixels.Color(0, 0, 0));
      pixels.show();
      delay(1000);
      pixels.setPixelColor(0, pixels.Color(255, 255, 255));
      pixels.show();
    }
  }

  // Set up mDNS responder:
  // - first argument is the domain name, in this example
  //   the fully-qualified domain name is "stimawifi.local"
  // - second argument is the IP address to advertise
  //   we send our IP address on the WiFi network
  while (!MDNS.begin(station.stationslug)) {
    frtosLog.error(F("Error setting up MDNS responder!"));
    delay(1000);
  }
  frtosLog.notice(F("mDNS responder started"));

  // setup web server
  webserver.enableDelay(false);
  webserver.on("/", handle_FullPage);
  webserver.on("/data.json", handle_Json);
  webserver.on("/geo", handle_Geo);
  webserver.on("/archive.dat", handle_Archive);
  webserver.on("/info.dat", handle_Info);
  webserver.onNotFound(handle_NotFound);
  
  webserver.begin();
  frtosLog.notice(F("HTTP server started"));

  if (oledpresent){
    LockGuard guard(i2cmutex);
    u8g2->setDrawColor(0);
    u8g2->drawBox( 0, 1*CH,64, CH);
    u8g2->setDrawColor(1);
    u8g2->setCursor(0, 2*CH);
    u8g2->print(F("Setting time"));
    u8g2->setDrawColor(0);
    u8g2->drawBox( 0, 2*CH,64, CH);
    u8g2->setDrawColor(1);
    u8g2->sendBuffer();
  }

    /*
   Please note, that dhcp_set_ntp_servers() does not only set NTP
   servers provided by DHCP, but also resets all other NTP server
   configured before. If you want to keep both manually configured and
   DHCP obtained NTP servers, please use the API in this order:

    Enable SNTP-over-DHCP before getting the IP using sntp_servermode_dhcp()
    Set the static NTP servers after receiving the DHCP lease using sntp_setserver()
  */

  // set second ntp server as fallback to dhcp provided
  sntp_setservername(1,station.ntp_server);
  esp_sntp_stop();
  sntp_init();

  for (uint8_t i = 0; i < SNTP_MAX_SERVERS; ++i){
    if (esp_sntp_getservername(i)){
      frtosLog.notice("sntp server %d: %s", i, esp_sntp_getservername(i));
    } else {
      // we have either IPv4 or IPv6 address, let's print it
      char buff[30];
      ip_addr_t const *ip = esp_sntp_getserver(i);
      if (ipaddr_ntoa_r(ip, buff, 30) != NULL)
	frtosLog.notice("sntp server %d: %s", i, buff);
    }
  }

  // wait for  date and time setup from NTP
  if (WiFi.status() == WL_CONNECTED) {
    //if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(60000)) == ESP_OK) {  // alternative starting from idf 5.1 with esp_netif_sntp.h
    int retry = 0;
    const int retry_count = 90;
    time_t datetime = 0;
    struct tm timeinfo = { 0 };
    while(timeinfo.tm_year < (2016 - 1900) && ++retry < retry_count) {
      frtosLog.notice(F("Waiting for system time to be set... (%d/%d)"), retry, retry_count);
      delay(1000);
      datetime=now();
      localtime_r(&datetime, &timeinfo);
    }
  }
  

  if (timeStatus() == timeSet) {
    frtosLog.notice(F("Getted time from NTP"));
     setSyncProvider(ntp_set_time);
  } else{
    esp_sntp_stop();
    if (frtosRTC.isRunning() && (year(frtosRTC.get()) > 2020)){
      frtosLog.notice(F("Getted time from RTC"));
      stimawifiStatus.rtc=ok;
      setSyncProvider(rtc_set_time);   // the function to get the time from the RTC
    }else{
      stimawifiStatus.rtc=error;
    }
  }

  if (timeStatus() != timeSet) {
    frtosLog.warning(F("Time not setted"));  
    if (oledpresent){
      LockGuard guard(i2cmutex);
      u8g2->clearBuffer();
      u8g2->setDrawColor(0);
      u8g2->drawBox( 0, 1*CH,64, CH);
      u8g2->setDrawColor(1);
      u8g2->setCursor(0, 2*CH); 
      u8g2->print(F("NTP Time Error"));
      //u8g2->setDrawColor(0);
      //u8g2->drawBox( 0, 2*CH,64, CH);
      //u8g2->setDrawColor(1);
      //u8g2->setCursor(0, 3*CH);
      //u8g2->print(F("RESTART"));
      u8g2->sendBuffer();

      // delay(5000);
      // reboot(); //timeout - reset board
    }
  } else {
    time_t time=now();
    frtosLog.notice(F("Time: %s"),ctime(&time));  
    if (oledpresent){
      LockGuard guard(i2cmutex);
      u8g2->setCursor(0, 3*CH);
      u8g2->print(F("Time OK"));
      u8g2->sendBuffer();
    }
  }

  frtosLog.notice(F("mqtt server: %s"),station.mqtt_server);

    // Add http service to MDNS-SD
  MDNS.addService("http", "tcp", STIMAHTTP_PORT);  

  Alarm.timerRepeat(DISPLAY_PERIOD,displayStatus);                          // timer for display status every
  Alarm.timerRepeat(RECOVERY_PERIOD, dataRecovery);                         // timer for data recovery data from DB
  Alarm.timerRepeat(station.sampletime, measureAndPublish);    // timer for measure every SAMPLETIME seconds
  
}

// arduino setup routine part 2
void setup_threads() {
  
  // start other thread
  threadMeasure.Begin();
  threadMeasure.Start();
  threadDb.Start();
  if (station.nowsat){
    threadNowSat.Begin();
    threadNowSat.Start();
  }else{
    threadPublish.Start();
    if (station.nowmas){
      threadNow.Begin();
      threadNow.Start();
    }
    
    // start geolocation thread if mobile station or if we need to acquire time
    // (but not for satellite station)
    if ((strcmp(station.ident,"") != 0 || (timeStatus() != timeSet))
	&& !station.nowsat){
      threadUdp.Start();
      #ifdef GPS_SERIAL
      threadGps.Start();
      #endif
      #ifdef GPS_I2C
      threadGpsI2c.Start();
      #endif
    }
  }
}

// loop for standard, mobile, master station
void loop_master(){

  // set alarm for fixed station and when time is setted
  if (!periodic_work_setted and strcmp(station.ident,"") == 0 and timeStatus() == timeSet){
    time_t reboottime;
    periodic_work_setted=true;
    
    if (pmspresent){
      reboottime=3600*24;                                        // pms stall sometime, we reboot more
    }else{
      reboottime=3600*24*7;                                      // we reset everythings one time a week
    }
    frtosLog.notice(F("reboot every: %l"),reboottime);
    Alarm.timerRepeat(reboottime,protectedReboot);               // timer for reboot
    
    // update firmware
    //Alarm.alarmRepeat(4,0,0,protectedFirmwareUpdate);                  // 4:00:00 every day  
    Alarm.timerRepeat(3600*24,protectedFirmwareUpdate);                  // check for firmware update every day  
  }
  
  webserver.handleClient();
  //MDNS.update(); 
  
  Alarm.delay(0);       // check for alarms
  delay(100);
}

// loop for satellite station
void loop_satellite(){
  //displayStatus();
  //delay(1000);
  pixels.clear();            // Turn OFF all pixels
  pixels.show();

  if (oledpresent){
    u8g2->clearBuffer();
    LockGuard guard(i2cmutex);
    u8g2->sendBuffer();
  }
  
  delay(60000);
}

// arduino loop routine
// run only for non satellite station
void loop() {
  if (loopinit){
    // set the priority of this thread
    vTaskPrioritySet(NULL, TASK_LOOP_PRIORITY);
    //disableLoopWDT();
    loopinit=false;
  }

  if (station.nowsat){
    loop_satellite();
  }else{
    loop_master();
  }

  // check heap and stack
  //data->logger->notice(F("HEAP: %l"),esp_get_minimum_free_heap_size());
  if( esp_get_minimum_free_heap_size() < HEAP_MIN_WARNING){
    frtosLog.error(F("free HEAP : %l"), esp_get_minimum_free_heap_size());
    frtosLog.error(F("free PSRAM: %l"), ESP.getFreePsram());
     stimawifiStatus.no_heap_memory=error;
  }
  //data->logger->notice("stack publish: %d",uxTaskGetStackHighWaterMark(NULL));
  if( uxTaskGetStackHighWaterMark(NULL) < STACK_MIN_WARNING ){
    frtosLog.error(F("loop stack"));  // check for memory collision
    stimawifiStatus.memory_collision=error;
  }
 
}
