#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>

#define IR_ALICI_PIN  23
#define IR_VERICI_PIN 14
#define OLED_SDA      21
#define OLED_SCL      22
#define MAX_KAYIT     30

const byte SATIR = 4;
const byte SUTUN  = 4;
char tuslar[SATIR][SUTUN] = {
  {'1', '2', '3', '4'},
  {'5', '6', '7', '8'},
  {'9', 'A', 'B', 'C'},
  {'D', 'E', 'F', 'G'}   // 13=D, 14=E, 15=F, 16=G
};
byte satirPinleri[SATIR] = {5, 4, 16, 17};
byte sutunPinleri[SUTUN]  = {32, 33, 25, 27};

struct Sinyal {
  uint64_t      kod;
  decode_type_t protokol;
  uint16_t      bits;
  bool          dolu;
};

Sinyal           kayitlar[MAX_KAYIT];
int              aktifSlot     = 0;
bool             gonderimAktif = false;
int              menuSec       = 0;  // 0:Kaydet 1:Gonder 2:Geri 3:Ileri

Keypad           keypad = Keypad(makeKeymap(tuslar), satirPinleri, sutunPinleri, SATIR, SUTUN);
IRrecv           irrecv(IR_ALICI_PIN);
IRsend           irsend(IR_VERICI_PIN);
decode_results   sonuc;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

// -----------------------------------------------------------
void menuCiz() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("Slot:");
  oled.print(aktifSlot + 1);
  oled.print("/");
  oled.print(MAX_KAYIT);
  if (kayitlar[aktifSlot].dolu) {
    oled.print(" 0x");
    oled.print((uint32_t)kayitlar[aktifSlot].kod, HEX);
  } else {
    oled.print(" [Bos]");
  }

  const char* isimler[] = {
    "Kaydet",
    gonderimAktif ? "Durdur" : "Gonder",
    "Geri",
    "Ileri"
  };

  int y = 12;
  for (int i = 0; i < 4; i++) {
    if (i == menuSec) {
      oled.setTextSize(2);
      oled.setCursor(0, y);
      oled.print(">");
      oled.println(isimler[i]);
      y += 18;
    } else {
      oled.setTextSize(1);
      oled.setCursor(10, y);
      oled.println(isimler[i]);
      y += 10;
    }
  }

  oled.display();
}

// -----------------------------------------------------------
void tara() {
  gonderimAktif = false;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print("Slot ");
  oled.print(aktifSlot + 1);
  oled.println(" icin tara");
  oled.setCursor(0, 18);
  oled.println("Kumandaya bas...");
  oled.setCursor(0, 34);
  oled.println("10 sn bekleniyor");
  oled.display();

  irrecv.resume();
  unsigned long sure  = millis();
  bool          alindi = false;

  while (millis() - sure < 10000) {
    if (irrecv.decode(&sonuc)) {
      if (sonuc.value == 0xFFFFFFFF) {
        irrecv.resume();
        continue;
      }
      kayitlar[aktifSlot].kod      = sonuc.value;
      kayitlar[aktifSlot].protokol = sonuc.decode_type;
      kayitlar[aktifSlot].bits     = sonuc.bits;
      kayitlar[aktifSlot].dolu     = true;
      alindi                        = true;

      Serial.print("Slot ");
      Serial.print(aktifSlot + 1);
      Serial.print(" kaydedildi: 0x");
      Serial.println((uint32_t)sonuc.value, HEX);
      break;
    }
  }

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 10);
  if (alindi) {
    oled.println("Kaydedildi!");
    oled.setCursor(0, 28);
    oled.print("0x");
    oled.println((uint32_t)kayitlar[aktifSlot].kod, HEX);
  } else {
    oled.println("Sinyal Yok!");
    oled.setCursor(0, 28);
    oled.println("Tekrar dene");
    Serial.println("Sinyal alinamadi.");
  }
  oled.display();
  delay(1500);
  menuCiz();
}

// -----------------------------------------------------------
void menuAktivite() {
  switch (menuSec) {
    case 0:  // Kaydet
      tara();
      break;

    case 1:  // Gonder / Durdur
      if (kayitlar[aktifSlot].dolu) {
        gonderimAktif = !gonderimAktif;
        Serial.println(gonderimAktif ? "Gonderim basladi." : "Gonderim durduruldu.");
      } else {
        oled.clearDisplay();
        oled.setTextSize(1);
        oled.setTextColor(SSD1306_WHITE);
        oled.setCursor(0, 20);
        oled.println("Bu slot bos!");
        oled.println("Once kaydet.");
        oled.display();
        delay(1500);
        Serial.println("Bu slot bos!");
      }
      menuCiz();
      break;

    case 2:  // Geri
      gonderimAktif = false;
      aktifSlot = (aktifSlot - 1 + MAX_KAYIT) % MAX_KAYIT;
      Serial.print("Slot: ");
      Serial.println(aktifSlot + 1);
      menuCiz();
      break;

    case 3:  // Ileri
      gonderimAktif = false;
      aktifSlot = (aktifSlot + 1) % MAX_KAYIT;
      Serial.print("Slot: ");
      Serial.println(aktifSlot + 1);
      menuCiz();
      break;
  }
}

// -----------------------------------------------------------
void setup() {
  Serial.begin(115200);

  for (int i = 0; i < MAX_KAYIT; i++) kayitlar[i].dolu = false;

  Wire.begin(OLED_SDA, OLED_SCL);
  if (oled.begin(SSD1306_SWITCHCAPVCC, 0x3C) ||
      oled.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("OLED baglandi");
  } else {
    Serial.println("OLED bulunamadi!");
  }

  irrecv.enableIRIn();
  irsend.begin();

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(20, 15);
  oled.println("Smart-Gate");
  oled.setCursor(15, 35);
  oled.println("Baslatiliyor...");
  oled.display();
  delay(1500);

  menuCiz();
  Serial.println("Hazir! 13:Yukari | 14:Asagi | 9:Sec");
}

// -----------------------------------------------------------
void loop() {
  char tus = keypad.getKey();

  if (tus == 'D') {        // Tuş 13 → yukarı
    menuSec = (menuSec - 1 + 4) % 4;
    menuCiz();
  }

  if (tus == 'E') {        // Tuş 14 → aşağı
    menuSec = (menuSec + 1) % 4;
    menuCiz();
  }

  if (tus == '9') {        // Tuş 9 → seç
    menuAktivite();
  }

  // Aktif gonderim
  if (gonderimAktif && kayitlar[aktifSlot].dolu) {
    if (kayitlar[aktifSlot].protokol != UNKNOWN) {
      irsend.send(kayitlar[aktifSlot].protokol, kayitlar[aktifSlot].kod, kayitlar[aktifSlot].bits);
    } else {
      irsend.sendNEC(kayitlar[aktifSlot].kod, 32);
    }
    delay(200);
  }
}
