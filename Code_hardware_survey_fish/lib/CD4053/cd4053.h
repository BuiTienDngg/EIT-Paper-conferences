#ifndef CD4053_H
#define CD4053_H

#include <Arduino.h>

typedef struct {
    uint16_t pinA;   // Channel X select
    uint16_t pinB;   // Channel Y select
    uint16_t pinC;   // Channel Z select
} CD4053_t;

// PROTOTYPES
void CD4053_init(CD4053_t *dev);

void CD4053_setX(CD4053_t *dev, uint8_t ch);   // 0 hoặc 1
void CD4053_setY(CD4053_t *dev, uint8_t ch);
void CD4053_setZ(CD4053_t *dev, uint8_t ch);

// set cả 3 kênh: bit0 = X, bit1 = Y, bit2 = Z
void CD4053_setXYZ(CD4053_t *dev, uint8_t xyz);

#endif
