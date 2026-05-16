#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <ESP32Servo.h>

#define IR_PIN     15
#define SERVO_PIN  13
#define BUZZER_PIN 14

// ESP32 #1 ile klonlanan kod buraya yazılacak
// Önce TEST MODU ile kodu bul, sonra buraya yapıştır
#define HEDEF_KOD 0x820

IRrecv irrecv(IR_PIN);
decode_results sonuc;
Servo servo;

void bipAc() {
  tone(BUZZER_PIN, 1000, 150);
  delay(200);
  tone(BUZZER_PIN, 1500, 150);
  delay(200);
  noTone(BUZZER_PIN);
}

void bipKapat() {
  tone(BUZZER_PIN, 1500, 150);
  delay(200);
  tone(BUZZER_PIN, 1000, 150);
  delay(200);
  noTone(BUZZER_PIN);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  irrecv.enableIRIn();
  servo.attach(SERVO_PIN);
  servo.write(0);
  Serial.println("Sistem hazir. IR bekleniyor...");
}

void loop() {
  if (irrecv.decode(&sonuc)) {

    Serial.print("Gelen kod: 0x");
    Serial.println(sonuc.value, HEX);

    if (sonuc.value == HEDEF_KOD) {
      Serial.println("Dogru kod! Bariyer aciliyor...");
      bipAc();
      servo.write(90);
      delay(5000);
      bipKapat();
      servo.write(0);
      Serial.println("Bariyer kapandi.");
    }

    irrecv.resume();
  }
}
