#include <SPI.h>
#include <WiFi.h>
#include <Ethernet.h>
#include <EthernetUdp.h>
#include <NTPClient.h>
#include <Adafruit_GFX.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h> 
#include <Fonts/FreeMonoBold9pt7b.h>

#define PANEL_RES_X 64      
#define PANEL_RES_Y 32     
#define PANEL_CHAIN 1      

#define W5500_SCK  32
#define W5500_MISO 22
#define W5500_MOSI 21
#define W5500_CS   33


char ssid[] = "Bagi Kopi peta outdoor"; 
char pass[] = "bagikopijayajayajaya"; 

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
MatrixPanel_I2S_DMA *dma_display = nullptr;

//NTP_Setup
WiFiUDP ntpUDP_WiFi;
EthernetUDP ntpUDP_Eth;
NTPClient timeClientWiFi(ntpUDP_WiFi, "pool.ntp.org", 7 * 3600);
NTPClient timeClientEth(ntpUDP_Eth, "pool.ntp.org", 7 * 3600);

bool isUsingLan = false;
bool flasher = false;
int h, m, s, d, yr;
uint8_t month, dow;
unsigned int NewRTCh = 24, NewRTCm = 60;
time_t t;

const char* wd[7] = {"Minggu", "Senin", "Selasa", "Rabu","Kamis", "Jumat", "Sabtu"};
const char* months[] = {"Jan", "Feb", "Mar", "Apr", "Mei", "Jun","Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
uint16_t myWHITE, myBLACK, myRED, myBLUE;

void Date_text() {
  dma_display->fillRect(0, 24, 64, 8, myBLACK); 
  dma_display->setTextSize(1);
  dma_display->setTextColor(myWHITE);
  dma_display->setCursor(3, 24);
  dma_display->printf("%02d %s %04d", d, months[month], yr);
}

void dofw_text() {
  dma_display->fillRect(0, 0, 64, 8, myBLACK); 
  String dayText = wd[dow];
  int xpo = (64 - (dayText.length() * 6)) / 2; 
  dma_display->setCursor(xpo, 0);
  dma_display->setTextColor(myBLUE);
  dma_display->print(dayText);
}

void getTim() {
  if (NewRTCh != h) {
    dma_display->fillRect(0, 8, 22, 14, myBLACK); 
    dma_display->setFont(&FreeMonoBold9pt7b);
    dma_display->setCursor(0, 19); 
    dma_display->setTextColor(myWHITE);
    dma_display->printf("%02d", h);
    dma_display->setFont(); 
    NewRTCh = h;
    // dofw_text(); 
  }
  dma_display->fillRect(21, 8, 5, 14, myBLACK); 
  if (flasher) {
    dma_display->setFont(&FreeMonoBold9pt7b);
    dma_display->setCursor(20, 18);
    dma_display->setTextColor(myWHITE);
    dma_display->print(":");
    dma_display->setFont();
  }
  if (NewRTCm != m) {
    dma_display->fillRect(26, 8, 23, 14, myBLACK); 
    dma_display->setFont(&FreeMonoBold9pt7b);
    dma_display->setCursor(26, 19); 
    dma_display->setTextColor(myWHITE);
    dma_display->printf("%02d", m);
    dma_display->setFont();
    NewRTCm = m;
  }
  dma_display->fillRect(49, 12, 15, 8, myBLACK);
  dma_display->setCursor(50, 12); 
  dma_display->setTextColor(myRED);
  dma_display->printf("%02d", s);
}

void updateTime() {
  if (isUsingLan) {
    timeClientEth.update();
    h = timeClientEth.getHours();
    m = timeClientEth.getMinutes();
    s = timeClientEth.getSeconds();
    time_t epochTime = timeClientEth.getEpochTime();
    struct tm *ptm = gmtime ((time_t *)&epochTime);
    d = ptm->tm_mday; dow = ptm->tm_wday; month = ptm->tm_mon; yr = ptm->tm_year + 1900;
  } else {
    timeClientWiFi.update();
    h = timeClientWiFi.getHours();
    m = timeClientWiFi.getMinutes();
    s = timeClientWiFi.getSeconds();
    time_t epochTime = timeClientWiFi.getEpochTime();
    struct tm *ptm = gmtime ((time_t *)&epochTime);
    d = ptm->tm_mday; dow = ptm->tm_wday; month = ptm->tm_mon; yr = ptm->tm_year + 1900;
  }
}

void setup() {
  Serial.begin(115200);
  HUB75_I2S_CFG::i2s_pins _custom_pins = {25, 26, 27, 14, 12, 13, 23, 19, 5, 17, 18, 4, 15, 16};
  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, _custom_pins);
  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  dma_display->begin();
  dma_display->clearScreen();

  myWHITE = dma_display->color565(255, 255, 255);
  myBLACK = dma_display->color565(0, 0, 0);
  myRED   = dma_display->color565(255, 0, 0);
  myBLUE  = dma_display->color565(0, 100, 255);

  Serial.println("Mengecek Koneksi LAN...");
  SPI.begin(W5500_SCK, W5500_MISO, W5500_MOSI, W5500_CS);
  Ethernet.init(W5500_CS);

  if (Ethernet.begin(mac) != 0 && Ethernet.linkStatus() == LinkON) {
    Serial.println("[MODE] LAN Terhubung. Menggunakan LAN sebagai default.");
    isUsingLan = true;
    timeClientEth.begin();
  } else {
    Serial.println("[MODE] LAN Tidak Terdeteksi. Mencoba WiFi...");
    WiFi.begin(ssid, pass);
    int retry = 0;
    while (WiFi.status() != WL_CONNECTED && retry < 20) {
      delay(500); Serial.print("."); retry++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\n[MODE] WiFi Terhubung.");
      timeClientWiFi.begin();
    }
  }

  updateTime();
  Date_text();
  dofw_text();
}

void loop() {
  if (isUsingLan && Ethernet.linkStatus() == LinkOFF) {
     Serial.println("LAN Terputus, Restarting...");
     ESP.restart(); 
  }

  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    updateTime();
    getTim();
    flasher = !flasher;
  }
}