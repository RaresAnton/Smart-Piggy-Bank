# Smart Piggy Bank / Pușculiță Digitală

Un sistem tip ATM / pușculiță inteligentă construit pe baza microcontrolerului **ATmega328P** (placa Xplained Mini). Proiectul poate detecta fizic introducerea monedelor (5, 10 și 50 de bani), calculează soldul total, îl afișează pe un ecran OLED și permite golirea individuală a tuburilor printr-o interfață Bluetooth securizată.

## Funcționalități Principale

* **Auto-detectare hardware:** Folosește senzori foto-interruptori (IR) pentru a detecta și număra monedele de 5, 10 și 50 de bani care trec prin fante.
* **Inventar Persistent (EEPROM):** Placa reține numărul exact de monede din fiecare tub. Soldul nu se pierde dacă sistemul este scos din priză.
* **Afișaj OLED I2C:** Interfață vizuală locală care afișează soldul curent în timp real.
* **Control Asincron via Bluetooth:** Conexiune la distanță pentru interogarea soldului și retragerea fondurilor, administrată printr-o mașină de stări (FSM) non-blocantă.
* **Securitate:** Retragerea fondurilor este protejată de o parolă (PIN).
* **Mecanism "Purge":** Utilizarea servomotoarelor SG90 pentru deschiderea trapelor și golirea automată a tuburilor pe baza gravitației.
* **Sistem Anti-Blocaj:** Detectează hardware dacă o monedă rămâne blocată în fața senzorului și trimite o avertizare.

## 🛠️ Hardware și Componente

* **Microcontroler:** ATmega328P Xplained Mini
* **Senzori:** 3x Module Foto-interruptoare IR (Barieră optică)
* **Actuatoare:** 3x Servomotoare SG90
* **Comunicație:** 1x Modul Bluetooth HC-06
* **Display:** 1x Ecran OLED SSD1306 (protocol I2C)
* **Cadru:** Suporturi din carton pentru ghidarea monedelor

### 🔌 Pinout (Conexiuni principale)
* **Senzor 5 bani:** `PC0` (Analogic)
* **Senzor 10 bani:** `PC1` (Analogic)
* **Senzor 50 bani:** `PC2` (Analogic)
* **Modul Bluetooth:** `RX` / `TX` (USART0)
* **OLED:** I2C (SDA / SCL)
* **Servomotoare:** Pinii PWM asociați cu Timer0 și Timer1

## 💻 Software și Compilare

Proiectul este scris în **Bare-Metal C** (fără framework-ul Arduino), utilizând accesul direct la regiștri pentru optimizarea vitezei și a spațiului de memorie.

**Dependințe / Mediu de dezvoltare:**
* [PlatformIO](https://platformio.org/) (extensie în VS Code)
* Toolchain: AVR-GCC

**Cum se rulează:**
1. Clonează acest repository.
2. Deschide folderul proiectului în VS Code cu extensia PlatformIO instalată.
3. Conectează placa Xplained Mini prin USB.
4. Apasă `Build` și apoi `Upload` din bara de jos a PlatformIO.

## 📱 Interfața Bluetooth (Comenzi)

Conectează-te la modulul HC-06 printr-o aplicație de terminal Bluetooth de pe telefon (setată la `9600 baud`, cu trimitere de `\n` sau `\r` la finalul comenzii).

| Comandă trimisă | Acțiune / Răspuns |
| :--- | :--- |
| `balance` | Afișează soldul curent calculat. |
| `dispense` | Inițiază procedura de retragere. Sistemul va cere parola. |
| `1234` | (Parola implicită). Dacă este corectă, deblochează meniul de eliberare. |
| `5` / `10` / `50` | După validarea parolei, introduceți valoarea pentru a goli tubul respectiv. |

## ⚙️ Optimizări Tehnice
* **Double-Read ADC:** Eliminarea fenomenului de *ghosting* prin citiri în gol (dummy reads) pentru a stabiliza condensatorul intern al multiplexorului.
* **USART via Interrupts:** Buffer de recepție gestionat exclusiv prin rutine de întrerupere (ISR), permițând microcontrolerului să supravegheze senzorii fără a fi blocat de latența comenzilor Bluetooth.