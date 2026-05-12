#include "CD4052.h"

void CD4052_init(CD4052_t *dev) {
    pinMode(dev->pinA, OUTPUT);
    pinMode(dev->pinB, OUTPUT);
    digitalWrite(dev->pinA, LOW);
    digitalWrite(dev->pinB, LOW);
}

void CD4052_setChannel(CD4052_t *dev, uint8_t ch) {
    ch &= 0x03; 
    digitalWrite(dev->pinA, (ch & 0x01) ? HIGH : LOW);
    digitalWrite(dev->pinB, (ch & 0x02) ? HIGH : LOW);
}
