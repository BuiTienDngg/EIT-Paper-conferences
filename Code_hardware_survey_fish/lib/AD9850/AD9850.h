#ifndef AD9850_H
#define AD9850_H

#include <Arduino.h>

typedef struct {
    uint16_t pinWCLK;
    uint16_t pinFQUD;   // mỗi module AD9850 có 1 chân FQ_UD riêng
    uint16_t pinDATA;
    uint16_t pinRESET;
} AD9850_t;

// prototypes
void AD9850_init(AD9850_t *dev);
void AD9850_reset(AD9850_t *dev);
void AD9850_send(AD9850_t *dev, uint32_t freq, uint8_t phase);

// helper
void AD9850_pulse(uint8_t pin);

#endif
