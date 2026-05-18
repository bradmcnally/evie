#include "config.h"

#if ENABLE_SCREENSHOTS

#include "screenshot.h"
#include <M5Cardputer.h>
#include <SD.h>
#include <SPI.h>
#include <PNGENC.h>

#define PNG_BUFFER_SIZE 16384
#define SD_SPI_SCK_PIN  40
#define SD_SPI_MISO_PIN 39
#define SD_SPI_MOSI_PIN 14
#define SD_SPI_CS_PIN   12

static bool sdReady = false;

static bool initSD() {
    if (sdReady) return true;
    SPI.begin(SD_SPI_SCK_PIN, SD_SPI_MISO_PIN, SD_SPI_MOSI_PIN, SD_SPI_CS_PIN);
    if (SD.begin(SD_SPI_CS_PIN, SPI, 25000000)) {
        sdReady = true;
        return true;
    }
    return false;
}

bool takeScreenshot() {
    if (!initSD()) return false;

    const int displayWidth = 240;
    const int displayHeight = 135;

    uint8_t* pngBuffer = (uint8_t*)malloc(PNG_BUFFER_SIZE);
    if (!pngBuffer) return false;

    uint8_t* lineBuffer = (uint8_t*)malloc(displayWidth * 4);
    if (!lineBuffer) {
        free(pngBuffer);
        return false;
    }

    uint16_t* displayLine = (uint16_t*)malloc(displayWidth * 2);
    if (!displayLine) {
        free(lineBuffer);
        free(pngBuffer);
        return false;
    }

    PNGENC* png = new PNGENC();
    if (!png) {
        free(displayLine);
        free(lineBuffer);
        free(pngBuffer);
        return false;
    }

    int rc = png->open(pngBuffer, PNG_BUFFER_SIZE);
    if (rc != PNG_SUCCESS) {
        delete png;
        free(displayLine);
        free(lineBuffer);
        free(pngBuffer);
        return false;
    }

    rc = png->encodeBegin(displayWidth, displayHeight, PNG_PIXEL_TRUECOLOR_ALPHA, 32, NULL, 3);
    if (rc != PNG_SUCCESS) {
        png->close();
        delete png;
        free(displayLine);
        free(lineBuffer);
        free(pngBuffer);
        return false;
    }

    for (int y = 0; y < displayHeight; y++) {
        M5Cardputer.Display.readRect(0, y, displayWidth, 1, displayLine);

        for (int x = 0; x < displayWidth; x++) {
            uint16_t color565 = displayLine[x];
            color565 = (color565 >> 8) | (color565 << 8);

            uint8_t r = ((color565 >> 11) & 0x1F);
            r = (r << 3) | (r >> 2);
            uint8_t g = ((color565 >> 5) & 0x3F);
            g = (g << 2) | (g >> 4);
            uint8_t b = (color565 & 0x1F);
            b = (b << 3) | (b >> 2);

            lineBuffer[x * 4 + 0] = r;
            lineBuffer[x * 4 + 1] = g;
            lineBuffer[x * 4 + 2] = b;
            lineBuffer[x * 4 + 3] = 255;
        }

        rc = png->addLine(lineBuffer);
        if (rc != PNG_SUCCESS) {
            png->close();
            delete png;
            free(displayLine);
            free(lineBuffer);
            free(pngBuffer);
            return false;
        }
    }

    int pngSize = png->close();
    delete png;
    free(displayLine);
    free(lineBuffer);

    if (pngSize <= 0) {
        free(pngBuffer);
        return false;
    }

    if (!SD.exists("/meter/screenshots")) {
        SD.mkdir("/meter");
        SD.mkdir("/meter/screenshots");
    }

    int num = 0;
    char filename[48];
    do {
        snprintf(filename, sizeof(filename), "/meter/screenshots/screenshot_%04d.png", num);
        num++;
    } while (SD.exists(filename) && num < 10000);

    if (num >= 10000) {
        free(pngBuffer);
        return false;
    }

    File file = SD.open(filename, FILE_WRITE);
    if (!file) {
        free(pngBuffer);
        return false;
    }

    size_t written = file.write(pngBuffer, pngSize);
    file.close();
    free(pngBuffer);

    return written == (size_t)pngSize;
}

#endif // ENABLE_SCREENSHOTS
