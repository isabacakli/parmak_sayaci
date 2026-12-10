import time
from collections import Counter
from datetime import datetime
from math import dist
from pathlib import Path
from urllib.request import urlretrieve

import cv2
import mediapipe as mp
import serial
from tinydb import TinyDB, Query

PORT = "COM8"  # Aygıt Yöneticisi'ndeki port numarasını yaz

db = TinyDB("kayitlar.json")
kart = serial.Serial(PORT, 115200, timeout=1)
time.sleep(2)

# el modeli ilk çalıştırmada bir kez indirilir (internet gerekir)
MODEL = Path(__file__).with_name("hand_landmarker.task")
if not MODEL.exists():
    urlretrieve("https://storage.googleapis.com/mediapipe-models/hand_landmarker/"
                "hand_landmarker/float16/latest/hand_landmarker.task", MODEL)

eller = mp.tasks.vision.HandLandmarker.create_from_options(
    mp.tasks.vision.HandLandmarkerOptions(
        base_options=mp.tasks.BaseOptions(model_asset_buffer=MODEL.read_bytes()),
        running_mode=mp.tasks.vision.RunningMode.VIDEO,
        num_hands=2,
        min_hand_detection_confidence=0.7))


def parmak_say(el):
    p = [(n.x, n.y) for n in el]
    # dört parmak: uç, bilekten orta eklemden daha uzaksa açıktır
    sayi = sum(dist(p[u], p[0]) > dist(p[u - 2], p[0]) for u in (8, 12, 16, 20))
    # başparmak: uç, serçe parmağın köküne göre daha uzaksa açıktır
    return sayi + (dist(p[4], p[17]) > dist(p[3], p[17]))


kamera = cv2.VideoCapture(0)
aday, tekrar, son = None, 0, None

while True:
    ok, kare = kamera.read()
    if not ok:
        break
    kare = cv2.flip(kare, 1)
    resim = mp.Image(image_format=mp.ImageFormat.SRGB, data=cv2.cvtColor(kare, cv2.COLOR_BGR2RGB))
    sonuc = eller.detect_for_video(resim, int(time.monotonic() * 1000))

    sayi = None
    if sonuc.hand_landmarks:
        sayi = 0
        for el in sonuc.hand_landmarks:
            sayi += parmak_say(el)
            for n in el:
                nokta = (int(n.x * kare.shape[1]), int(n.y * kare.shape[0]))
                cv2.circle(kare, nokta, 4, (0, 255, 0), -1)

    tekrar = tekrar + 1 if sayi == aday else 1
    aday = sayi

    # sayı 10 kare boyunca aynıysa kabul et
    if tekrar == 10 and sayi != son:
        son = sayi
        if sayi is not None:
            db.insert({"sayi": sayi, "zaman": datetime.now().isoformat(timespec="seconds")})
            adet = db.count(Query().sayi == sayi)
            kart.write(f"{sayi},{adet}\n".encode())
            print("Gönderildi:", sayi, "| Kart:", kart.readline().decode(errors="ignore").strip())

    if sayi is not None:
        cv2.putText(kare, str(sayi), (30, 80), cv2.FONT_HERSHEY_SIMPLEX, 3, (0, 255, 0), 5)
    cv2.imshow("Parmak Sayaci (cikis: q)", kare)
    if cv2.waitKey(1) & 0xFF == ord("q"):
        break

kamera.release()
kart.close()
cv2.destroyAllWindows()
