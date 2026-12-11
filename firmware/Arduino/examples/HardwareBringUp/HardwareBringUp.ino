/**
 * @file HardwareBringUp.ino
 * @brief Interactive bench bring-up & Power-On Self-Test (POST) suite for NX-Edge MK1.
 *
 * Verifies every onboard subsystem:
 *   1. ESP32-S3FN8 silicon info, 8 MB Flash, and 8 MB QSPI PSRAM read/write integrity
 *   2. Power-path & BQ25170 USB detect (~PG on GPIO21)
 *   3. Shared I2C bus scan (MAX17048 @ 0x36, BNO085 @ 0x4A, RV-3028-C7 @ 0x52)
 *   4. MAX17048 fuel gauge telemetry (Vcell, SOC%, CRATE, Version, ~ALERT)
 *   5. RV-3028-C7 RTC ID, backup register (0x37), and live 1-second crystal tick test
 *   6. BNO085 9-DOF IMU I2C ACK & ~H_INT pin check
 *   7. Molex 105162 MicroSD native 4-bit SDMMC mount + write/readback test
 *   8. User LED (GPIO13) & switched VN NeoPixel rail (GPIO12 + GPIO4)
 *   9. MAX98357A Class-D audio amp I2S chime & GPIO45 hardware shutdown
 *  10. BGS12WN6 dual-antenna RF switch (Onboard Ceramic vs. U.FL Wi-Fi RSSI compare)
 *
 * Arduino IDE Settings:
 *   - Board:           ESP32S3 Dev Module
 *   - Flash Size:      8MB (64Mb)  | Flash Mode: QIO 80MHz
 *   - PSRAM:           QSPI PSRAM  (DO NOT select OPI PSRAM!)
 *   - USB CDC On Boot: Enabled
 */

#include <Arduino.h>
#include <WiFi.h>
#include <NXEdge.h>

// Forward declarations
void runFullPOST();
void printMenu();
bool testPSRAM();
bool testFuelGauge();
bool testRTC();
bool testIMU();
bool testSDCard();
void testIndicators();
void testAudio();
void testDualAntennaWiFi();
void showLiveTelemetry();

static void printStatus(const char* name, const char* tag, const char* detail) {
    Serial.printf("  [%-4s] %-22s %s\n", tag, name, detail);
}

void setup() {
    Serial.begin(115200);
    // Wait up to 3 s for native USB CDC host to attach
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 3000) {
        delay(10);
    }
    delay(250);

    Serial.println();
    Serial.println("============================================================");
    Serial.println("         NX-Edge MK1 — Hardware Bring-Up & Self-Test        ");
    Serial.println("============================================================");

    NXEdgeInitOptions opts;
    opts.initI2C        = true;
    opts.i2cFreqHz      = 400000;
    opts.enableNeoPower = false;
    opts.initAudio      = true;   // Initializes I2S, keeps GPIO45 LOW (muted)
    opts.antenna        = NXEdgeAntenna::OnboardCeramic;
    NXEdge.begin(opts);

    runFullPOST();
    printMenu();
}

void loop() {
    if (!Serial.available()) {
        delay(20);
        return;
    }

    char cmd = static_cast<char>(Serial.read());
    while (Serial.available()) {
        // Drain trailing CR/LF
        char next = static_cast<char>(Serial.peek());
        if (next == '\r' || next == '\n') {
            Serial.read();
        } else {
            break;
        }
    }

    switch (cmd) {
        case 'a':
        case 'A':
            runFullPOST();
            break;
        case 'l':
        case 'L':
            NXEdge.toggleUserLED();
            Serial.printf("User LED (GPIO13): %s\n", NXEdge.getUserLED() ? "ON" : "OFF");
            break;
        case 'n':
        case 'N':
            testIndicators();
            break;
        case 's':
        case 'S':
            testAudio();
            break;
        case 'w':
        case 'W':
            testDualAntennaWiFi();
            break;
        case 'd':
        case 'D':
            testSDCard();
            break;
        case 'r':
        case 'R':
            testRTC();
            break;
        case 'p':
        case 'P':
            showLiveTelemetry();
            break;
        case 'h':
        case 'H':
        case '?':
            printMenu();
            break;
        default:
            Serial.printf("Unknown command '%c'. Press 'h' for menu.\n", cmd);
            break;
    }
}

void printMenu() {
    Serial.println();
    Serial.println("--- Interactive Bench Commands ---");
    Serial.println("  [a] Run full Power-On Self-Test (POST)");
    Serial.println("  [l] Toggle User LED (D3 / GPIO13)");
    Serial.println("  [n] Cycle onboard NeoPixel (U8) + test VN rail power cut");
    Serial.println("  [s] Play MAX98357A speaker test chime (attach 4-8 Ohm speaker on J2)");
    Serial.println("  [w] Dual-antenna Wi-Fi RSSI scan (Ceramic Ant vs. U.FL)");
    Serial.println("  [d] Test 4-bit SDMMC MicroSD mount + read/write");
    Serial.println("  [r] Re-run RV-3028-C7 RTC tick & backup config check");
    Serial.println("  [p] Live power & button telemetry (press any key to exit)");
    Serial.println("  [h] Show this menu");
    Serial.print("> ");
}

void runFullPOST() {
    char buf[128];
    Serial.println("\n--- Running Hardware POST ---");

    // 1. MCU & Flash
    snprintf(buf, sizeof(buf), "%s rev%d @ %lu MHz | Flash: %.1f MB",
             ESP.getChipModel(),
             ESP.getChipRevision(),
             static_cast<unsigned long>(ESP.getCpuFreqMHz()),
             ESP.getFlashChipSize() / (1024.0f * 1024.0f));
    const bool flashOk = (ESP.getFlashChipSize() >= (8u * 1024u * 1024u));
    printStatus("ESP32-S3FN8 & Flash", flashOk ? "PASS" : "WARN", buf);

    // 2. QSPI PSRAM
    testPSRAM();

    // 3. USB Detect (~PG)
    snprintf(buf, sizeof(buf), "GPIO21 (~PG) = %s | BOOT (GPIO0) = %s",
             NXEdge.isUSBConnected() ? "LOW (USB VBUS Good)" : "HIGH (Battery / No USB)",
             NXEdge.isBootButtonPressed() ? "PRESSED" : "Released");
    printStatus("Power & Buttons", "PASS", buf);

    // 4. I2C Bus Scan
    Serial.println("  [INFO] Scanning shared I2C bus (SDA=8, SCL=9 @ 400 kHz)...");
    uint8_t devCount = NXEdge.scanI2C(Serial);
    snprintf(buf, sizeof(buf), "%u I2C device(s) responded (expected >= 3 onboard)", devCount);
    printStatus("I2C Bus Summary", (devCount >= 3) ? "PASS" : "WARN", buf);

    // 5. Fuel Gauge, RTC, IMU
    testFuelGauge();
    testRTC();
    testIMU();

    // 6. MicroSD 4-bit SDMMC
    testSDCard();

    // 7. Indicators (quick non-intrusive flash)
    testIndicators();

    Serial.println("--- POST Complete (Audio & Wi-Fi available via [s] and [w]) ---");
}

bool testPSRAM() {
    char buf[128];
    const size_t psramBytes = ESP.getPsramSize();
    if (!psramFound() || psramBytes == 0) {
        printStatus("APS6404L QSPI PSRAM", "FAIL", "Not detected! Check QSPI PSRAM build flag & U5 soldering.");
        return false;
    }

    // Allocate 256 KB in PSRAM and verify non-trivial read/write pattern
    constexpr size_t TEST_WORDS = 65536;  // 256 KB
    uint32_t* mem = static_cast<uint32_t*>(ps_malloc(TEST_WORDS * sizeof(uint32_t)));
    if (!mem) {
        printStatus("APS6404L QSPI PSRAM", "FAIL", "ps_malloc(256 KB) returned nullptr!");
        return false;
    }

    bool ok = true;
    for (size_t i = 0; i < TEST_WORDS; ++i) {
        mem[i] = static_cast<uint32_t>((i * 0x9E3779B1u) ^ 0xA5A55A5Au);
    }
    for (size_t i = 0; i < TEST_WORDS; ++i) {
        uint32_t expected = static_cast<uint32_t>((i * 0x9E3779B1u) ^ 0xA5A55A5Au);
        if (mem[i] != expected) {
            ok = false;
            break;
        }
    }
    free(mem);

    snprintf(buf, sizeof(buf), "%.1f MB detected | 256 KB R/W verify %s",
             psramBytes / (1024.0f * 1024.0f),
             ok ? "OK" : "MISMATCH");
    printStatus("APS6404L QSPI PSRAM", ok ? "PASS" : "FAIL", buf);
    return ok;
}

bool testFuelGauge() {
    char buf[128];
    if (!NXEdge.fuelGauge.begin()) {
        printStatus("MAX17048 Fuel Gauge", "FAIL", "No ACK at 0x36 (note: MAX17048 is powered from VBAT!)");
        return false;
    }

    uint16_t ver   = NXEdge.fuelGauge.getVersion();
    float    volts = NXEdge.fuelGauge.getVoltage();
    float    soc   = NXEdge.fuelGauge.getPercent();
    float    rate  = NXEdge.fuelGauge.getChargeRate();

    snprintf(buf, sizeof(buf), "Ver=0x%04X | Vcell=%.3f V | SOC=%.1f%% | Rate=%+.2f%%/h | ~ALERT=%s",
             ver, volts, soc, rate,
             NXEdge.isFuelAlertActive() ? "LOW" : "HIGH");
    printStatus("MAX17048 Fuel Gauge", "PASS", buf);
    return true;
}

bool testRTC() {
    char buf[128];
    if (!NXEdge.rtc.begin()) {
        printStatus("RV-3028-C7 RTC", "FAIL", "No ACK at 0x52");
        return false;
    }

    uint8_t id     = NXEdge.rtc.getHardwareID();
    uint8_t status = NXEdge.rtc.getStatus();
    uint8_t backup = NXEdge.rtc.getBackupConfig();

    // Verify 32.768 kHz oscillator ticks by comparing UNIX counter over 1150 ms
    uint32_t t1 = NXEdge.rtc.getUnixTime();
    delay(1150);
    uint32_t t2 = NXEdge.rtc.getUnixTime();
    bool ticked = (t2 > t1);

    NXEdgeDateTime dt = {};
    NXEdge.rtc.getDateTime(dt);

    snprintf(buf, sizeof(buf), "ID=0x%02X | St=0x%02X | Bkup(0x37)=0x%02X | %04u-%02u-%02u %02u:%02u:%02u | Tick=%s",
             id, status, backup,
             dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second,
             ticked ? "OK" : "STALLED");
    printStatus("RV-3028-C7 RTC", ticked ? "PASS" : "WARN", buf);
    return ticked;
}

bool testIMU() {
    char buf[128];
    if (!NXEdge.probeIMU()) {
        printStatus("BNO085 9-DOF IMU", "FAIL", "No ACK at 0x4A (check U10, Y2 32kHz XTAL, PS0/PS1=GND)");
        return false;
    }

    // Attempt to read initial 4-byte SHTP header (non-fatal if already drained)
    uint8_t hdr[4] = {0, 0, 0, 0};
    size_t got = Wire.requestFrom(static_cast<uint8_t>(NXEdgePins::ADDR_IMU_BNO085),
                                  static_cast<uint8_t>(4));
    for (size_t i = 0; i < got && i < 4; ++i) {
        hdr[i] = Wire.read();
    }

    snprintf(buf, sizeof(buf), "ACK @ 0x4A | ~H_INT(GPIO5)=%s | SHTP hdr=%02X %02X %02X %02X",
             NXEdge.isIMUInterruptActive() ? "LOW (Data Ready)" : "HIGH",
             hdr[0], hdr[1], hdr[2], hdr[3]);
    printStatus("BNO085 9-DOF IMU", "PASS", buf);
    return true;
}

bool testSDCard() {
    char buf[128];
    NXEdge.endSD();

    if (!NXEdge.beginSD("/sdcard", false)) {
        printStatus("MicroSD (4-bit SDMMC)", "SKIP", "No card inserted (or mount failed). Insert FAT32 card & press [d].");
        return false;
    }

    uint8_t type = SD_MMC.cardType();
    const char* typeStr = (type == CARD_MMC)  ? "MMC"  :
                          (type == CARD_SD)   ? "SDSC" :
                          (type == CARD_SDHC) ? "SDHC" : "UNKNOWN";
    uint64_t sizeMB = SD_MMC.cardSize() / (1024ULL * 1024ULL);

    // Quick write / readback / cleanup test
    const char* testPath = "/nx_bringup.tmp";
    const char* payload  = "NX-Edge-MK1-SDMMC-4BIT-OK";
    bool rwOk = false;

    File f = SD_MMC.open(testPath, FILE_WRITE);
    if (f) {
        f.print(payload);
        f.close();

        File r = SD_MMC.open(testPath, FILE_READ);
        if (r) {
            String readBack = r.readString();
            r.close();
            rwOk = (readBack == payload);
        }
        SD_MMC.remove(testPath);
    }

    snprintf(buf, sizeof(buf), "%s %llu MB | 4-bit R/W verify %s",
             typeStr,
             static_cast<unsigned long long>(sizeMB),
             rwOk ? "OK" : "FAIL");
    printStatus("MicroSD (4-bit SDMMC)", rwOk ? "PASS" : "FAIL", buf);
    return rwOk;
}

void testIndicators() {
    Serial.println("  [TEST] Indicators: Blinking User LED (D3) + RGB cycle on U8 (VN rail ON -> OFF)...");
    NXEdge.setUserLED(true);
    NXEdge.setNeoPixelPower(true);

    NXEdge.setPixel(32, 0, 0, false);  delay(200);
    NXEdge.setPixel(0, 32, 0, false);  delay(200);
    NXEdge.setPixel(0, 0, 32, false);  delay(200);

    NXEdge.clearPixel(true);  // Cuts VN rail to 0.0V
    NXEdge.setUserLED(false);
    printStatus("LEDs & VN Rail Switch", "PASS", "D3 & U8 RGB cycled; VN rail cut back to 0V");
}

void testAudio() {
    Serial.println("\n[AUDIO] Unmuting MAX98357A (GPIO45 HIGH -> Mono Mix) & playing chime...");
    Serial.println("        REMINDER: Connect a 4-8 Ohm speaker ONLY to J2 (BTL output, NOT headphones!)");
    NXEdge.audio.playChime(0.20f);
    Serial.printf("[AUDIO] Chime finished. Amp muted (GPIO45 = %s).\n",
                  NXEdge.audio.isEnabled() ? "HIGH" : "LOW / 0.6 uA shutdown");
}

void testDualAntennaWiFi() {
    Serial.println("\n[RF] Dual-Antenna BGS12WN6 Wi-Fi Scan Comparison...");
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    const NXEdgeAntenna modes[2] = {
        NXEdgeAntenna::OnboardCeramic,
        NXEdgeAntenna::ExternalUFL
    };
    const char* labels[2] = {
        "Onboard Ceramic (NN02-201, RF_CTRL=LOW)",
        "External U.FL   (AE2,      RF_CTRL=HIGH)"
    };

    for (int m = 0; m < 2; ++m) {
        NXEdge.setAntenna(modes[m]);
        delay(50);
        int n = WiFi.scanNetworks(false, false);
        Serial.printf("  %s -> %d network(s) found:\n", labels[m], n);
        int show = (n < 5) ? n : 5;
        for (int i = 0; i < show; ++i) {
            Serial.printf("    %d. %-28s  %4d dBm  (ch %2d)\n",
                          i + 1,
                          WiFi.SSID(i).c_str(),
                          WiFi.RSSI(i),
                          WiFi.channel(i));
        }
        WiFi.scanDelete();
    }

    // Restore default onboard ceramic antenna
    NXEdge.setAntenna(NXEdgeAntenna::OnboardCeramic);
    WiFi.mode(WIFI_OFF);
    Serial.println("[RF] Restored default Onboard Ceramic antenna.");
}

void showLiveTelemetry() {
    Serial.println("\n[LIVE] Streaming telemetry every 500 ms (press any key to stop)...");
    while (!Serial.available()) {
        float v = NXEdge.fuelGauge.isConnected() ? NXEdge.fuelGauge.getVoltage() : NAN;
        float p = NXEdge.fuelGauge.isConnected() ? NXEdge.fuelGauge.getPercent() : NAN;
        float r = NXEdge.fuelGauge.isConnected() ? NXEdge.fuelGauge.getChargeRate() : NAN;

        Serial.printf("  USB=%s | VBAT=%.3fV | SOC=%5.1f%% | Rate=%+5.2f%%/h | BOOT=%s | ~INT(IMU/RTC/FG)=%d/%d/%d\n",
                      NXEdge.isUSBConnected() ? "YES" : "NO ",
                      v, p, r,
                      NXEdge.isBootButtonPressed() ? "DOWN" : "up  ",
                      digitalRead(NXEdgePins::IMU_INT),
                      digitalRead(NXEdgePins::RTC_INT),
                      digitalRead(NXEdgePins::FUEL_ALERT));
        delay(500);
    }
    while (Serial.available()) {
        Serial.read();
    }
    Serial.println("[LIVE] Stopped.");
    printMenu();
}
