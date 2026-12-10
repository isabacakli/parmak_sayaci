#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

void yaz(String sayi, String alt) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(5);
  oled.setCursor(40, 4);
  oled.print(sayi);
  oled.setTextSize(1);
  oled.setCursor(0, 54);
  oled.print(alt);
  oled.display();
}

void setup() {
  Serial.begin(115200);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  yaz("?", "Elini goster");
}

void loop() {
  if (Serial.available()) {
    String satir = Serial.readStringUntil('\n');
    int v = satir.indexOf(',');
    if (v > 0) {
      yaz(satir.substring(0, v), "Toplam kayit: " + satir.substring(v + 1));
      Serial.println("OK " + satir);
    }
  }
}
