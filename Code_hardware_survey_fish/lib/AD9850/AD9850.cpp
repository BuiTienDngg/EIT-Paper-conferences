#include "AD9850.h"

void AD9850_pulse(uint8_t pin) {
    digitalWrite(pin, HIGH);
    delayMicroseconds(1);
    digitalWrite(pin, LOW);
    delayMicroseconds(1);
}

void AD9850_init(AD9850_t *dev) {
    pinMode(dev->pinWCLK, OUTPUT);
    pinMode(dev->pinFQUD, OUTPUT);
    pinMode(dev->pinDATA, OUTPUT);
    pinMode(dev->pinRESET, OUTPUT);

    digitalWrite(dev->pinWCLK, LOW);
    digitalWrite(dev->pinFQUD, LOW);
    digitalWrite(dev->pinDATA, LOW);
    digitalWrite(dev->pinRESET, LOW);

    AD9850_reset(dev);
}

void AD9850_reset(AD9850_t *dev) {
    digitalWrite(dev->pinRESET, HIGH);
    delayMicroseconds(5);
    digitalWrite(dev->pinRESET, LOW);
    delayMicroseconds(5);

    AD9850_pulse(dev->pinWCLK);
    AD9850_pulse(dev->pinFQUD);
}

void AD9850_send(AD9850_t *dev, uint32_t freq, uint8_t phase) {
    // f_word = (freq * 2^32) / 125MHz
    uint32_t fword = (uint32_t)((((uint64_t)freq) << 32) / 125000000ULL);

    // Gửi 32 bit tần số LSB trước
    for (int i = 0; i < 32; i++) {
        digitalWrite(dev->pinDATA, (fword >> i) & 0x01);
        AD9850_pulse(dev->pinWCLK);
    }

    // Control byte: phase offset
    uint8_t ctrl = (phase & 0x1F) << 3;   // phase * 11.25°

    for (int i = 0; i < 8; i++) {
        digitalWrite(dev->pinDATA, (ctrl >> i) & 0x01);
        AD9850_pulse(dev->pinWCLK);
    }

    // Cập nhật
    AD9850_pulse(dev->pinFQUD);
}
