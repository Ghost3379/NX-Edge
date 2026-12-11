/**
 * @file BasicQuickstart.ino
 * @brief Minimal starter sketch for the NX-Edge MK1 development board.
 *
 * Arduino IDE Board Settings:
 *   - Board:             ESP32S3 Dev Module
 *   - Flash Size:        8MB (64Mb)
 *   - Flash Mode:        QIO 80MHz
 *   - PSRAM:             QSPI PSRAM  <-- IMPORTANT (APS6404L is Quad SPI, NOT OPI!)
 *   - USB CDC On Boot:   Enabled
 */

#include <Arduino.h>
#include <NXEdge.h>

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("\n=== NX-Edge Basic Quickstart ===");

    NXEdge.begin();

    // Verify onboard I2C peripherals (MAX17048, BNO085, RV-3028-C7)
    Serial.println("I2C Devices:");
    uint8_t count = NXEdge.scanI2C(Serial);
    Serial.printf("Found %u device(s).\n", count);

    // Battery & USB status
    Serial.printf("USB VBUS: %s\n", NXEdge.isUSBConnected() ? "Connected" : "Battery Only");
    if (NXEdge.fuelGauge.isConnected()) {
        Serial.printf("Battery:  %.3f V (%.1f%%)\n",
                      NXEdge.fuelGauge.getVoltage(),
                      NXEdge.fuelGauge.getPercent());
    }

    // Brief cyan flash on onboard NeoPixel, then cut VN rail to save power
    NXEdge.setPixel(0, 32, 32);
    delay(500);
    NXEdge.clearPixel(true);
}

void loop() {
    NXEdge.toggleUserLED();
    delay(500);
}
