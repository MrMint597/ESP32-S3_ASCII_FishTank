# 🐠 ESP32-S3 ASCII FishTank

Ein interaktives ASCII-Aquarium für das **LILYGO T-Display-S3** (ESP32-S3 mit 1,9" ST7789 TFT-Display). Fische, Pflanzen, Bodendeko und Futterteilchen bestehen vollständig aus animierten Vektor-ASCII-Zeichen und laufen flüssig mit ~60 FPS.

---

## ✨ Highlights

- **Zwei individuelle Fische:** Ein großer korallenroter Fisch und ein gestreifter Clownfisch (Orange/Weiß) mit animierter Schwimmbewegung, Kau-Animation beim Fressen und intelligenter Futteraufteilung per Bitmaske.
- **Lebendige Unterwasserwelt:** Wiegendes Seegras, eine leuchtende Seeanemone, eine Geweihkoralle, eine Sand- und Kieselstruktur sowie eine Miesmuschel mit Perle, Luftblasen und Glitzerpartikeln.
- **Interaktive Steuerung:** Füttern, ans Glas klopfen und Nachtmodus direkt über die beiden Onboard-Tasten (`GPIO 0` und `GPIO 14`).

---

## 📸 Fotos

<p>
  <img src="assets/FishTank1.png" width="48%" alt="ESP32-S3 ASCII FishTank 1" />
  <img src="assets/FishTank2.png" width="48%" alt="ESP32-S3 ASCII FishTank 2" />
</p>

---

---

## 🎮 Befehle & Ereignisse

| Aktion / Ereignis | Auslöser (Befehl) | Effekt im Aquarium |
| :--- | :--- | :--- |
| **Einzeln füttern** | **`GPIO 0` (BOOT)** kurz drücken | Lässt **1** zufälliges ASCII-Futterteilchen (`.`, `o`, `*`, `+`) von oben absinken. |
| **Dreifach füttern** | **`GPIO 14` (User)** kurz drücken | Lässt **3** Futterteilchen gleichzeitig ins Becken rieseln. |
| **Ans Glas klopfen** | **`GPIO 0` + `GPIO 14`** gleichzeitig drücken | Das Aquarium wackelt kurz, beide Fische bekommen ein **`!`** über dem Kopf und flüchten ins Seegras. |
| **Nachtmodus umschalten** | **`GPIO 0` oder `GPIO 14`** lang drücken (`> 0,7 s`) | Dimmt das Display (`GPIO 38`), färbt das Wasser dunkelblau und lässt die Fische mit **`z` / `Z`**-Blasen schlafen. |
| **Auto-Nachtmodus & Wecken** | **3 Minuten** ohne Tastendruck / danach kurzer Druck | Schaltet automatisch in den Nachtmodus; jeder kurze Tastendruck weckt die Fische wieder auf und füttert sie. |
| **Fresskoma (`x`-Auge)** | Kleiner Clownfisch frisst **3**, großer Fisch **6** Teilchen | Der satte Fisch treibt 5 Sekunden lang mit **`x`** als Auge an der Wasseroberfläche. |
| **Anemonen-Kuscheln** | Automatisch (alle ~18 s, wenn kein Futter da ist) | Der Clownfisch schwimmt in die Seeanemone (`X = 101`) und schaukelt im Takt der Tentakel mit. |
| **Muschel-Blase & Glitzer** | Muschel öffnet sich alle paar Sekunden | Stößt eine Luftblase aus; bei jedem zweiten Öffnen steigt zusätzlich ein Schwall **`*`**- und **`+`**-Funken auf. |

---

## 🛠️ Hardware & Pin-Belegung

- **Board:** LILYGO T-Display-S3 (ESP32-S3, 320 × 170 px ST7789 TFT über 8-Bit-Parallelbus)
- **Taster 1 (BOOT):** `GPIO 0` (`INPUT_PULLUP`)
- **Taster 2 (User):** `GPIO 14` (`INPUT_PULLUP`)
- **Display Power-Pin:** `GPIO 15` (`HIGH`)
- **Display Backlight (PWM):** `GPIO 38` (`0–255` für Tag-/Nacht-Dimmung)

---

## 📂 Projektstruktur

```text
FishTank/
├── platformio.ini       # Board-Konfiguration & TFT_eSPI Build-Flags
├── assets/
│   ├── FishTank1.png    # Foto 1
│   └── FishTank2.png    # Foto 2
└── src/
    ├── main.cpp         # Hauptschleife (~60 FPS), Tastenlogik, Nachtmodus & Half-Sprite-Rendering
    ├── Fish.h / .cpp    # Fisch-Klasse (Bewegung, Farbmuster, Futtersuche, Fresskoma, Anemonen-Kuscheln)
    ├── Seaweed.h / .cpp # Animierte Seegras-Halme mit Sinus-Strömung
    └── Decor.h / .cpp   # Meeresboden (_, ., ,), Seeanemone, Geweihkoralle & Miesmuschel inkl. Glitzer
```

---

## ⚙️ Technische Besonderheiten

- **Split-Screen Half-Sprite-Rendering:** Um das 32.768-Pixel-Limit des 8-Bit-Parallelbusses bei 16-Bit-Farbtiefe (`320 × 170 = 54.400 Pixel`) zu umgehen und Tearing auf der rechten Displayhälfte zu verhindern, wird die Szene pro Frame in ein halbes Sprite (`160 × 170 px`) gezeichnet und in zwei Schritten (`offsetX = 0` und `offsetX = -160`) ans Display gesendet.
- **Vektor-Fonts statt Bitmap-Blöcken:** Alle ASCII-Elemente werden mit den skalierten FreeFonts `&FreeSans12pt7b` (großer Fisch) und `&FreeSans9pt7b` (Clownfisch, Pflanzen, Futter und Deko) gezeichnet.
- **Koordinierte Futtersuche:** Über eine 16-Bit-Bitmaske (`claimedMask`) teilen die Fische fallende Futterkörner untereinander auf, sodass sie nicht beide blind dasselbe Teilchen verfolgen.

---

## 🚀 Installation & Build (VS Code + PlatformIO)

1. Repository klonen und den Projektordner in **VS Code** mit installierter **PlatformIO IDE**-Erweiterung öffnen.
2. Sicherstellen, dass in der `platformio.ini` die Bibliothek `bodmer/TFT_eSPI` eingebunden und `Setup206_LilyGo_T_Display_S3.h` über `build_flags` aktiviert ist.
3. Das LILYGO T-Display-S3 per USB-C verbinden und über **PlatformIO: Upload** kompilieren und flashen.

## 🙌 Inspiration

Die grundlegende Idee eines minimalistischen ASCII-Aquariums wurde durch ein Instagram-Projekt von [Pete Cybriwsky]([https://www.instagram.com/_re_pete?dmpr=MWVlZXg1MWlyd2JtOA==)) inspiriert. Die komplette Codebasis sowie alle interaktiven Features (Fütterung, Nachtmodus, Glas-Klopfen, Fresskoma und Anemonen-Kuscheln) wurden von Grund auf neu entwickelt.
