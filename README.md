# Parmak Sayacı
Kamera parmakları sayar, Nucleo-F446RE MAX7219 dot matrixte gösterir,
kayıtlar TinyDB'de tutulur.

Kurulum:
    py -3.14 -m venv venv
    venv\Scripts\activate
    pip install -r requirements.txt
    python main.py

Bağlantı: DIN-D11, CLK-D13, CS-A2, VCC-5V, GND-GND