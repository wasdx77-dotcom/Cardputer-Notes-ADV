#include <M5Cardputer.h>
#include <SD.h>
#include <SPI.h>
#include <vector>

#define SD_SPI_SCK_PIN  40
#define SD_SPI_MISO_PIN 39
#define SD_SPI_MOSI_PIN 14
#define SD_SPI_CS_PIN   12

SPIClass sdSPI(FSPI);
bool sdReady = false;

const char* DIARY_DIR = "/diary";
const char* DIARY_FILE = "/diary/diary.txt";

std::vector<String> entries;
int currentIdx = 0;

bool writeMode = false;
String currentInput = "";
String statusMsg = "";
unsigned long statusTime = 0;

void setStatus(const String& msg) {
    statusMsg = msg;
    statusTime = millis();
}

void loadEntries() {
    entries.clear();
    if (!sdReady) return;

    if (!SD.exists(DIARY_DIR)) {
        SD.mkdir(DIARY_DIR);
    }

    if (!SD.exists(DIARY_FILE)) {
        File f = SD.open(DIARY_FILE, FILE_WRITE);
        if (f) {
            f.print("Willkommen im Cardputer Tagebuch!\nDruecke N fuer einen neuen Eintrag.\n---\n");
            f.close();
        }
    }

    File f = SD.open(DIARY_FILE, FILE_READ);
    if (!f) {
        setStatus("Fehler beim Lesen der Datei");
        return;
    }

    String block = "";
    while (f.available()) {
        String line = f.readStringUntil('\n');
        line.replace("\r", "");
        if (line == "---") {
            block.trim();
            if (block.length() > 0) {
                entries.push_back(block);
            }
            block = "";
        } else {
            block += line + "\n";
        }
    }
    block.trim();
    if (block.length() > 0) {
        entries.push_back(block);
    }
    f.close();

    if (entries.empty()) {
        entries.push_back("(Noch keine Eintraege)");
    }
    if (currentIdx >= (int)entries.size()) {
        currentIdx = (int)entries.size() - 1;
    }
    if (currentIdx < 0) currentIdx = 0;
}

bool appendEntry(const String& text) {
    if (!sdReady) {
        setStatus("Keine SD-Karte!");
        return false;
    }
    if (!SD.exists(DIARY_DIR)) SD.mkdir(DIARY_DIR);

    File f = SD.open(DIARY_FILE, FILE_APPEND);
    if (!f) {
        setStatus("Schreibfehler auf SD!");
        return false;
    }

    unsigned long sec = millis() / 1000;
    f.printf("[%lus] %s\n---\n", sec, text.c_str());
    f.close();
    return true;
}

void drawWrappedText(int x, int y, int maxW, int maxH, const String& text) {
    M5Cardputer.Display.setTextColor(LIGHTGREY);
    M5Cardputer.Display.setTextSize(1);

    int curX = x;
    int curY = y;
    const int charW = 6;
    const int lineH = 11;

    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c == '\n') {
            curX = x;
            curY += lineH;
            if (curY + lineH > y + maxH) break;
            continue;
        }
        if (curX + charW > x + maxW) {
            curX = x;
            curY += lineH;
            if (curY + lineH > y + maxH) break;
        }
        M5Cardputer.Display.setCursor(curX, curY);
        M5Cardputer.Display.print(c);
        curX += charW;
    }
}

void drawUI() {
    M5Cardputer.Display.fillScreen(BLACK);

    // Kopfzeile
    M5Cardputer.Display.fillRect(0, 0, 240, 18, NAVY);
    M5Cardputer.Display.setTextColor(WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setCursor(4, 5);

    if (writeMode) {
        M5Cardputer.Display.print("TAGEBUCH - NEUER EINTRAG");
    } else if (!sdReady) {
        M5Cardputer.Display.print("TAGEBUCH - KEINE SD");
    } else {
        M5Cardputer.Display.printf("TAGEBUCH (%d/%d)", currentIdx + 1, (int)entries.size());
    }

    int bat = M5Cardputer.Power.getBatteryLevel();
    char batBuf[8];
    snprintf(batBuf, sizeof(batBuf), "%d%%", bat);
    M5Cardputer.Display.setCursor(240 - (int)strlen(batBuf) * 6 - 4, 5);
    M5Cardputer.Display.print(batBuf);

    // Hauptbereich
    if (!sdReady) {
        M5Cardputer.Display.setTextColor(RED);
        M5Cardputer.Display.setCursor(8, 45);
        M5Cardputer.Display.print("SD-Karte nicht erkannt!");
        M5Cardputer.Display.setTextColor(LIGHTGREY);
        M5Cardputer.Display.setCursor(8, 62);
        M5Cardputer.Display.print("Bitte microSD einsetzen und R druecken.");
    } else if (writeMode) {
        M5Cardputer.Display.setTextColor(YELLOW);
        M5Cardputer.Display.setCursor(6, 24);
        M5Cardputer.Display.print("Text eingeben (Enter=Speichern, Esc=Abbruch):");

        M5Cardputer.Display.drawRect(6, 38, 228, 76, CYAN);
        drawWrappedText(10, 42, 220, 68, currentInput + "_");
    } else {
        drawWrappedText(6, 24, 228, 92, entries[currentIdx]);
    }

    // Fusszeile
    M5Cardputer.Display.fillRect(0, 120, 240, 15, 0x2104);
    M5Cardputer.Display.setCursor(4, 124);
    if (statusMsg.length() > 0 && millis() - statusTime < 2000) {
        M5Cardputer.Display.setTextColor(YELLOW);
        M5Cardputer.Display.print(statusMsg);
    } else {
        statusMsg = "";
        M5Cardputer.Display.setTextColor(WHITE);
        if (writeMode) {
            M5Cardputer.Display.print("Enter:Save | Del:Loeschen | Fn+`:Exit");
        } else {
            M5Cardputer.Display.print(";/.:Blaettern | N:Neu | R:Reload | Fn+`:Exit");
        }
    }
}

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setTextWrap(false);

    sdSPI.begin(SD_SPI_SCK_PIN, SD_SPI_MISO_PIN, SD_SPI_MOSI_PIN, SD_SPI_CS_PIN);
    sdReady = SD.begin(SD_SPI_CS_PIN, sdSPI, 25000000);

    loadEntries();
    drawUI();
}

void loop() {
    M5Cardputer.update();

    if (statusMsg.length() > 0 && millis() - statusTime >= 2000) {
        statusMsg = "";
        drawUI();
    }

    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState st = M5Cardputer.Keyboard.keysState();

        // Fn + ` -> Neustart zu M5Launcher
        if (st.fn) {
            for (auto c : st.word) {
                if (c == '`') {
                    M5Cardputer.Display.fillScreen(BLACK);
                    M5Cardputer.Display.setCursor(10, 60);
                    M5Cardputer.Display.print("Neustart zu M5Launcher...");
                    delay(350);
                    ESP.restart();
                }
            }
        }

        if (writeMode) {
            if (st.del && currentInput.length() > 0) {
                currentInput.remove(currentInput.length() - 1);
                drawUI();
            }
            if (st.enter) {
                String clean = currentInput;
                clean.trim();
                if (clean.length() > 0 && appendEntry(clean)) {
                    loadEntries();
                    currentIdx = (int)entries.size() - 1;
                    setStatus("Eintrag gespeichert!");
                } else if (clean.length() == 0) {
                    setStatus("Leerer Eintrag verworfen");
                }
                currentInput = "";
                writeMode = false;
                drawUI();
            }
            if (!st.fn) {
                for (auto c : st.word) {
                    if (isPrintable(c) && currentInput.length() < 240) {
                        currentInput += c;
                        drawUI();
                    }
                }
            }
        } else if (!st.fn) {
            if (st.enter && sdReady) {
                writeMode = true;
                currentInput = "";
                drawUI();
                return;
            }
            for (auto c : st.word) {
                if ((c == 'n' || c == 'N') && sdReady) {
                    writeMode = true;
                    currentInput = "";
                    drawUI();
                } else if (c == ';' && currentIdx > 0) {
                    currentIdx--;
                    drawUI();
                } else if (c == '.' && currentIdx + 1 < (int)entries.size()) {
                    currentIdx++;
                    drawUI();
                } else if (c == 'r' || c == 'R') {
                    sdReady = SD.begin(SD_SPI_CS_PIN, sdSPI, 25000000);
                    loadEntries();
                    setStatus("Neu geladen");
                    drawUI();
                }
            }
        }
    }

    delay(15);
}