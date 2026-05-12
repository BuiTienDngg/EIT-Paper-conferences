#include "CD4053.h"

void CD4053_init(CD4053_t *dev) {
    pinMode(dev->pinA, OUTPUT);
    pinMode(dev->pinB, OUTPUT);
    pinMode(dev->pinC, OUTPUT);

    // Mặc định chọn kênh 0 cho cả X,Y,Z
    digitalWrite(dev->pinA, LOW);
    digitalWrite(dev->pinB, LOW);
    digitalWrite(dev->pinC, LOW);
}

void CD4053_setX(CD4053_t *dev, uint8_t ch) {
    digitalWrite(dev->pinA, ch ? HIGH : LOW);
}

void CD4053_setY(CD4053_t *dev, uint8_t ch) {
    digitalWrite(dev->pinB, ch ? HIGH : LOW);
}

void CD4053_setZ(CD4053_t *dev, uint8_t ch) {
    digitalWrite(dev->pinC, ch ? HIGH : LOW);
}

void CD4053_setXYZ(CD4053_t *dev, uint8_t xyz) {
    digitalWrite(dev->pinA, (xyz & 0x01) ? HIGH : LOW);
    digitalWrite(dev->pinB, (xyz & 0x02) ? HIGH : LOW);
    digitalWrite(dev->pinC, (xyz & 0x04) ? HIGH : LOW);
}
