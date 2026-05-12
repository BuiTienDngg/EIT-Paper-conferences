#ifndef CD4052_H
#define CD4052_H

#include <Arduino.h>

typedef struct {
    uint32_t pinA;
    uint32_t pinB;
} CD4052_t;

// ========================
// PROTOTYPES
// ========================
void CD4052_init(CD4052_t *dev);
void CD4052_setChannel(CD4052_t *dev, uint8_t ch);

#endif
        