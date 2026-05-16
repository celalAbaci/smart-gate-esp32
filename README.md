# Smart-Gate: IR Cloner & Akıllı Bariyer Sistemi

ESP32 tabanlı, IR sinyali kopyalayan ve yetkili sinyal geldiğinde servo motorlu bariyeri kontrol eden gömülü sistem projesi. İki bağımsız ESP32'den oluşur; aralarında **kablo bağlantısı yoktur** — haberleşme tamamen IR sinyal üzerinden gerçekleşir.

---

## Sistem Mimarisi

```
[ESP32 #1 - Ana Kumanda]              [ESP32 #2 - Maket Ev]
  - IR alıcı (klonlama)                 - IR alıcı
  - IR verici  ──── IR sinyali ───────► - Servo motor (bariyer)
  - OLED ekran (0.96")                  - Buzzer
  - 4x4 Keypad
```

**Akış:**
1. ESP32 #1, herhangi bir uzaktan kumanda sinyalini klonlayıp hafızaya kaydeder (30 slot)
2. Kullanıcı OLED menüsünden istediği slotu seçip IR sinyali gönderir
3. ESP32 #2 sinyali alır, doğruysa servo 90° dönerek bariyeri açar, 5 saniye sonra otomatik kapanır

---

## Malzeme Listesi

### ESP32 #1 — Ana Kumanda

| Adet | Bileşen | Ürün Kodu / Açıklama |
|------|---------|----------------------|
| 1 | ESP32 Geliştirme Kartı | ESP32 DevKit V1 — 38 pin |
| 1 | OLED Ekran | 0.96" I2C SSD1306 — adres 0x3C |
| 1 | IR Alıcı Modülü | KY-022 (VS1838B tabanlı) |
| 1 | IR Verici Modülü | KY-005 |
| 1 | Tuş Takımı | 4×4 Matrix Keypad — 16 buton, 8 pin |
| 1 | NPN Transistör | 2N2222 (TO-92 kılıf) |
| 1 | Direnç | 220 Ω |
| 1 | Direnç | 1 kΩ |
| 1 | Breadboard | Büyük boy (830 nokta) |
| — | Jumper Kablo | Erkek-Erkek, çeşitli renk |

### ESP32 #2 — Maket Ev

| Adet | Bileşen | Ürün Kodu / Açıklama |
|------|---------|----------------------|
| 1 | ESP32 Geliştirme Kartı | ESP32 DevKit V1 — 38 pin |
| 1 | IR Alıcı Modülü | KY-022 (VS1838B tabanlı) |
| 1 | Servo Motor | SG90 (9g mikro servo) |
| 1 | Buzzer | Aktif buzzer modülü |
| — | Breadboard + Jumper Kablo | — |

---

## Bağlantı Şemaları

### ESP32 #1 — Ana Kumanda

#### Board Pin Diyagramı (38 Pin, USB altta)

```
        ┌──────────────────┐
   3V3  │                  │ GND
    EN  │                  │ 23  ◄── KY-022 S (IR Alıcı)
    SP  │ (36)             │ 22  ◄── OLED SCL
    39  │                  │ TX0
    34  │                  │ RX0
    35  │                  │ 21  ◄── OLED SDA
    32  │      ◄── C1      │ GND
    33  │      ◄── C2      │ 19
    25  │      ◄── C3      │ 18
    26  │                  │  5  ◄── Keypad R1
    27  │      ◄── C4      │ 17  ◄── Keypad R4
    14  │  ◄── IR Verici   │ 16  ◄── Keypad R3
    12  │                  │  4  ◄── Keypad R2
    13  │                  │  0
   GND  │                  │  2
        │                  │ 15
    5V  │                  │
        └────┤ USB ├───────┘
```

> ⚠️ GPIO 12, 0, 2 pinlerine bağlantı yapma — boot sorunlarına yol açar.

#### Pin Haritası

| Bileşen | Bileşen Pini | ESP32 GPIO | Açıklama |
|---------|-------------|------------|----------|
| OLED | GND | GND | — |
| OLED | VCC | 3.3V (3V3) | — |
| OLED | SCL | GPIO 22 | I2C Clock |
| OLED | SDA | GPIO 21 | I2C Data |
| KY-022 IR Alıcı | S (sol) | GPIO 23 | Sinyal çıkışı |
| KY-022 IR Alıcı | VCC (orta) | 3.3V | — |
| KY-022 IR Alıcı | GND (sağ) | GND | — |
| KY-005 IR Verici | S | 5V | Güç (transistör üzerinden) |
| KY-005 IR Verici | VCC (orta) | 5V | — |
| KY-005 IR Verici | – (eksi) | 2N2222 Collector | Transistör anahtarı |
| Keypad | R1 | GPIO 5 | Satır 1 |
| Keypad | R2 | GPIO 4 | Satır 2 |
| Keypad | R3 | GPIO 16 | Satır 3 |
| Keypad | R4 | GPIO 17 | Satır 4 |
| Keypad | C1 | GPIO 32 | Sütun 1 |
| Keypad | C2 | GPIO 33 | Sütun 2 |
| Keypad | C3 | GPIO 25 | Sütun 3 |
| Keypad | C4 | GPIO 27 | Sütun 4 |

#### IR Verici (KY-005) Transistör Devresi

IR LED'in yeterli akım çekebilmesi için 2N2222 transistör kullanılır:

```
GPIO 14 ──[1 kΩ]──► 2N2222 Base  (B — orta ayak)
                    2N2222 Emitter (E — sol ayak) ──► GND
                    2N2222 Collector (C — sağ ayak) ──► KY-005 "–" pini

KY-005 "S" pini ──► 5V
KY-005 VCC (orta) ──► 5V
```

**2N2222 Ayak Sırası** (düz yüz sana bakarken, TO-92 kılıf):
```
      ___
     |   |
     |___|
      | | |
      E B C

E = Emitter  → GND
B = Base     → 1 kΩ → GPIO 14
C = Collector → KY-005 "–" pini
```

#### Güç Dağılımı — ESP32 #1

| Gerilim | Bileşenler |
|---------|-----------|
| 3.3V | OLED, KY-022 IR Alıcı |
| 5V | KY-005 IR Verici |
| GND | Tüm bileşenler |

---

### ESP32 #2 — Maket Ev

#### Pin Haritası

| Bileşen | Bileşen Pini | ESP32 GPIO | Açıklama |
|---------|-------------|------------|----------|
| KY-022 IR Alıcı | S (sol) | GPIO 15 | Sinyal çıkışı |
| KY-022 IR Alıcı | VCC (orta) | 3.3V | — |
| KY-022 IR Alıcı | GND (sağ) | GND | — |
| SG90 Servo | Turuncu (Sinyal) | GPIO 13 | PWM kontrol |
| SG90 Servo | Kırmızı (VCC) | 5V | Mutlaka 5V! |
| SG90 Servo | Kahverengi (GND) | GND | — |
| Buzzer | + | GPIO 14 | Sinyal pini |
| Buzzer | – | GND | — |

#### Güç Dağılımı — ESP32 #2

| Gerilim | Bileşenler |
|---------|-----------|
| 3.3V | KY-022 IR Alıcı |
| 5V | SG90 Servo (3.3V yetmez!) |
| GND | Tüm bileşenler |

---

## Kullanılan Kütüphaneler (Arduino IDE)

Arduino IDE → **Tools > Manage Libraries** üzerinden yükleyin.

### ESP32 #1 — Ana Kumanda

| Kütüphane | Yazar | Amaç |
|-----------|-------|------|
| `IRremoteESP8266` | crankyoldgit | IR alıcı / verici |
| `Adafruit SSD1306` | Adafruit | OLED ekran sürücüsü |
| `Adafruit GFX Library` | Adafruit | OLED grafik katmanı |
| `Keypad` | Mark Stanley, Alexander Brevig | 4×4 matrix keypad |

### ESP32 #2 — Maket Ev

| Kütüphane | Yazar | Amaç |
|-----------|-------|------|
| `IRremoteESP8266` | crankyoldgit | IR alıcı |
| `ESP32Servo` | Kevin Harrington | Servo motor kontrolü |

---

## Kurulum ve Kullanım

### 1. Hedef IR Kodunu Bul

`esp32_maket.ino` içinde `HEDEF_KOD` sabitini ayarla:

```cpp
#define HEDEF_KOD 0x820   // Kendi kodunla değiştir
```

Doğru kodu bulmak için:
1. ESP32 #2'yi yükle, Seri Monitörü aç (115200 baud)
2. Gerçek uzaktan kumandanı IR alıcıya doğrult ve bas
3. `Gelen kod: 0xXXXX` satırını gör → o değeri `HEDEF_KOD`'a yaz

### 2. Kumandayı Yapılandır (ESP32 #1)

1. `esp32_kumanda.ino`'yu yükle
2. OLED ekranda **"Smart-Gate Baslatiliyor..."** görünür
3. **Tuş 13 (D)** = Menüde yukarı | **Tuş 14 (E)** = Menüde aşağı | **Tuş 9** = Seç
4. **Kaydet** seçeneğiyle IR sinyali yakala (30 slot mevcut)
5. **Gönder** seçeneğiyle kayıtlı sinyali gönder → ESP32 #2 bariyeri açar

### KY-022 Pin Sırası Uyarısı

```
  [lens sana bakarken]
   ┌──────────┐
   │  KY-022  │
   └──┬──┬──┬─┘
      S  VCC GND
     Sol Orta Sağ
```
> Bu modelde pin sırası standart sıradan farklıdır!

---

## Önemli Notlar

- **GPIO 34, 35, 36** input-only'dir; pull-up desteklemez — keypad için kullanılamaz
- **GPIO 12, 0, 2** boot pinleridir; bağlantı yapılmamalıdır
- Servo mutlaka **5V** ile beslenmeli; 3.3V yetmez
- IR alıcı sürekli sinyal algılıyorsa ortam ışığı (floresan/LED lamba) parazit yapıyor olabilir
- 220 Ω direnç IR alıcı S hattında **kullanılmıyor** — direkt bağlantı yapılıyor

---

## Lisans

Bu proje eğitim amaçlıdır. Serbestçe kullanabilir ve değiştirebilirsiniz.
