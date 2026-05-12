#include <Arduino.h>
#include "AD9850.h"
#include "cd4052.h"
#include "cd4053.h"

#define USBCON
#define USBD_USE_CDC

#define WCLK   PC13
#define DATA PC15
#define RESET PC14
#define FQ_UD0 PB8
#define FQ_UD90 PB9
#define LED PC12
#define FREQUENCY_SINE 60000
#define ADC0_PIN PA1
#define ADC90_PIN PA0

#define PIN_CLK     PC1   // shift clock SH_CP
#define PIN_LATCH   PC2   // latch ST_CP
#define PIN_DATA    PC3   // serial data DS


#define EVEN_EVEN 0 // chẵn chẵn  
#define EVEN_ODD 1 // chẵn lẻ
#define ODD_ODD 2 // lẻ lẻ 
#define ELECTRODE16 0
#define ELECTRODE32 1
#define SEL_CUR_16ELEC_0 PB12
#define SEL_CUR_16ELEC_1 PB13
#define SEL_CUR_16or32ELEC0 PA8
#define SEL_CUR_16or32ELEC1 PA9



#define SEL_VOLT_16ELEC_0 PB14
#define SEL_VOLT_16ELEC_1 PB15
#define SEL_VOLT_16or32ELEC0 PC8
#define SEL_VOLT_16or32ELEC1 PC9

#define SEL_CUR_32ELEC_0 PB4
#define SEL_CUR_32ELEC_1 PB5

#define SEL_VOLT_32ELEC_0 PC4
#define SEL_VOLT_32ELEC_1 PC5

HardwareSerial debug(PC11, PC10);  // RX, TX

#define debug Serial
float data_ADC0[34][34];
AD9850_t ad0 = {
    .pinWCLK = WCLK,
    .pinFQUD = FQ_UD0,
    .pinDATA = DATA,
    .pinRESET = RESET
};
AD9850_t ad90 = {
    .pinWCLK = WCLK,
    .pinFQUD = FQ_UD90,
    .pinDATA = DATA,
    .pinRESET = RESET
};

CD4053_t select_cur_16or32elec = {
    .pinA = SEL_CUR_16or32ELEC0,
    .pinB = SEL_CUR_16or32ELEC1 
};
CD4053_t select_volt_16or32elec = {
    .pinA = SEL_VOLT_16or32ELEC0,
    .pinB = SEL_VOLT_16or32ELEC1
};


CD4052_t select_cur_odd_and_even_16 = {
    .pinA = SEL_CUR_16ELEC_0,
    .pinB = SEL_CUR_16ELEC_1
};

CD4052_t select_cur_odd_and_even_32 = {
    .pinA = SEL_CUR_32ELEC_0,
    .pinB = SEL_CUR_32ELEC_1
};


CD4052_t select_volt_odd_and_even_16 = {
    .pinA = SEL_VOLT_16ELEC_0,
    .pinB = SEL_VOLT_16ELEC_1
};

CD4052_t select_volt_odd_and_even_32 = {
    .pinA = SEL_VOLT_32ELEC_0,
    .pinB = SEL_VOLT_32ELEC_1
};


void readAdc(float in){
    float adcValue1 = analogRead(ADC0_PIN);
    float adcValue2 = analogRead(ADC0_PIN);
    float adcValue3 = analogRead(ADC0_PIN);
    double adcValue_0 = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 8000 ;  //6000
    // float adcValue1_90 = analogRead(ADC90_PIN);
    // float adcValue2_90 = analogRead(ADC90_PIN);
    // float adcValue3_90 = analogRead(ADC90_PIN);
    // double adcValue_90 = ( 3.2 * (adcValue1_90  + adcValue2_90 + adcValue3_90) ) / 8000 ;  //6000
    // double adcValue = sqrtf((adcValue_0 * adcValue_0) + (adcValue_90 * adcValue_90));
    debug.print(adcValue_0, 4);
    debug.flush();
    // debug.println();
    debug.print(" ");
    debug.flush();
}
void printBinary(uint32_t val, uint8_t bits) {
  for (int i = bits - 1; i >= 0; i--) {
    debug.print((val >> i) & 1);
    if (i % 4 == 0 && i != 0) debug.print(" "); // cách mỗi 4 bit
  }
  debug.println();
}


void load_channel(uint64_t pattern) {
  digitalWrite(PIN_LATCH, LOW); 
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 40);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 32);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 24);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 16);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 8);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern);
  digitalWrite(PIN_LATCH, HIGH);   
}

void load_channel_pls(uint64_t pattern) {
  digitalWrite(PIN_LATCH, LOW); 
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 40);
  
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 32);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 24);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 16);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern >> 8);
  shiftOut(PIN_DATA, PIN_CLK, MSBFIRST, pattern);
  digitalWrite(PIN_LATCH, HIGH);   
}


uint64_t shiftData = 0;
uint16_t pattern0_8[16] = {
    0b111000111, // 0  → 1 1 1 0 0 0 1 1 1
    0b111000101, // 1  → 1 1 1 0 0 0 1 0 1
    0b101000101, // 2  → 1 0 1 0 0 0 1 0 1
    0b101000110, // 3  → 1 0 1 0 0 0 0 1 1
    0b110000110, // 4  → 1 1 0 0 0 0 0 1 1
    0b110000100, // 5  → 1 1 0 0 0 0 0 0 1
    0b100000100, // 6  → 1 0 0 0 0 0 0 0 1
    0b100000011, // 7  → 1 0 0 0 0 0 1 1 0
    0b011000011, // 8  → 0 1 1 0 0 0 1 1 0
    0b011000001, // 9  → 0 1 1 0 0 0 1 0 0
    0b001000001, // 10 → 0 0 1 0 0 0 1 0 0
    0b001000010, // 11 → 0 0 1 0 0 0 0 1 0
    0b010000010, // 12 → 0 1 0 0 0 0 0 1 0
    0b010000000, // 13 → 0 1 0 0 0 0 0 0 0
    0b000000000, // 14 → 0 0 0 0 0 0 0 0 0
    0b000000111  // 15 → 0 0 0 0 0 0 1 1 1
};
uint16_t pattern24_32[16] = {
    0b111000111, // 0  → P8..P0 = 1 1 1 0 0 0 1 1 1
    0b111000101, // 1  → 1 1 1 0 0 0 1 0 1
    0b101000101, // 2  → 1 0 1 0 0 0 1 0 1
    0b101000110, // 3  → 1 0 1 0 0 0 0 1 1
    0b110000110, // 4  → 1 1 0 0 0 0 0 1 1
    0b110000100, // 5  → 1 1 0 0 0 0 0 0 1
    0b100000100, // 6  → 1 0 0 0 0 0 0 0 1
    0b100000011, // 7  → 1 0 0 0 0 0 1 1 0
    0b011000011, // 8  → 0 1 1 0 0 0 1 1 0
    0b011000001, // 9  → 0 1 1 0 0 0 1 0 0
    0b001000001, // 10 → 0 0 1 0 0 0 1 0 0
    0b001000010, // 11 → 0 0 1 0 0 0 0 1 0
    0b010000010, // 12 → 0 1 0 0 0 0 0 1 0
    0b010000000, // 13 → 0 1 0 0 0 0 0 0 0
    0b000000000, // 14 → 0 0 0 0 0 0 0 0 0
    0b000000111  // 15 → 0 0 0 0 0 0 1 1 1
};
uint64_t pattern0_23_32_3D[32] = {
0B000000000000000000000111,
0B000000000000000111000111,
0B000000000000000111000101,
0B000000000000000101000101,
0B000000000000000101000110,
0B000000000000000110000110,
0B000000000000000110000100,
0B000000000000000100000100,
0B000000000000000100000011,
0B000000000000000011000011,
0B000000000000000011000001,
0B000000000000000001000001,
0B000000000000000001000010,
0B000000000000000010000010,
0B000000000000000010000000,
0B000000000000000000000000,
0B000000000111000000000000,
0B000111000111000000000000,
0B000111000101000000000000,
0B000101000101000000000000,
0B000101000110000000000000,
0B000110000110000000000000,
0B000110000100000000000000,
0B000100000100000000000000,
0B000100000011000000000000,
0B000011000011000000000000,
0B000011000001000000000000,
0B000001000001000000000000,
0B000001000010000000000000,
0B000010000010000000000000,
0B000010000000000000000000,
0B000000000000000000000000
};
 // P24 -> P0
uint64_t pattern24_48_32_3D[32] = {
0B000000000000000000000111,
0B000000000000000111000111,
0B000000000000000111000101,
0B000000000000000101000101,
0B000000000000000101000110,
0B000000000000000110000110,
0B000000000000000110000100,
0B000000000000000100000100,
0B000000000000000100000011,
0B000000000000000011000011,
0B000000000000000011000001,
0B000000000000000001000001,
0B000000000000000001000010,
0B000000000000000010000010,
0B000000000000000010000000,
0B000000000000000000000000,
0B000000000111000000000000,
0B000111000111000000000000,
0B000111000101000000000000,
0B000101000101000000000000,
0B000101000110000000000000,
0B000110000110000000000000,
0B000110000100000000000000,
0B000100000100000000000000,
0B000100000011000000000000,
0B000011000011000000000000,
0B000011000001000000000000,
0B000001000001000000000000,
0B000001000010000000000000,
0B000010000010000000000000,
0B000010000000000000000000,
0B000000000000000000000000
};
uint64_t pattern0_23_32[32] = {
0b000000000000000111000111, //0 1
0b000000000000000111000101, //1 2
0b000000000000000101000101, //2 3
0b000000000000000101000110, //3 4
0b000000000000000110000110, //4 5
0b000000000000000110000100, //5 6
0b000000000000000100000100, //6 7
0b000000000000000100000011, //7 8
0b000000000000000011000011, //8 9
0b000000000000000011000001, //10 11
0b000000000000000001000001, //11 12
0b000000000000000001000010, //12 13
0b000000000000000010000010, //13 14
0b000000000000000010000000, //14 15
0b000000000000000000000000, //17 18
0b000000000111000000000000, //
0b000111000111000000000000, //
0b000111000101000000000000, //
0b000101000101000000000000, //
0b000101000110000000000000, //
0b000110000110000000000000, //
0b000110000100000000000000, //
0b000100000100000000000000, //
0b000100000011000000000000, //
0b000011000011000000000000, //
0b000011000001000000000000, //
0b000001000001000000000000, //
0b000001000010000000000000, //
0b000010000010000000000000, //
0b000010000000000000000000, //
0b000000000000000000000000, //
0b000000000000000000000111  //
};
 // P24 -> P0
uint64_t pattern24_48_32[32] = {
0b000000000000000111000111, //0 1
0b000000000000000111000101, //1 2
0b000000000000000101000101, //2 3
0b000000000000000101000110, //3 4
0b000000000000000110000110, //4 5
0b000000000000000110000100, //5 6
0b000000000000000100000100, //6 7
0b000000000000000100000011, //7 8
0b000000000000000011000011, //8 9
0b000000000000000011000001, //10 11
0b000000000000000001000001, //11 12
0b000000000000000001000010, //12 13
0b000000000000000010000010, //13 14
0b000000000000000010000000, //14 15
0b000000000000000000000000, //17 18
0b000000000111000000000000, //
0b000111000111000000000000, //
0b000111000101000000000000, //
0b000101000101000000000000, //
0b000101000110000000000000, //
0b000110000110000000000000, //
0b000110000100000000000000, //
0b000100000100000000000000, //
0b000100000011000000000000, //
0b000011000011000000000000, //
0b000011000001000000000000, //
0b000001000001000000000000, //
0b000001000010000000000000, //
0b000010000010000000000000, //
0b000010000000000000000000, //
0b000000000000000000000000, //
0b000000000000000000000111  //
};
uint64_t pattern24_48_even_even[32] = {
    0b000000000000000000101111,
    0b000000000000000000110101,
    0b000000000000000000100110,
    0b000000000000000000011100,
    0b000000000000000000001011,
    0b000000000000000000010001,
    0b000000000000000000000010,
    0b000000000111000000000000,
    0b000000111101000000000000,
    0b000000101110000000000000,
    0b000000110100000000000000,
    0b000000100011000000000000,
    0b000000011001000000000000,
    0b000000001010000000000000,
    0b000000010000000000000000,
    0b000000000000000000000111

};
uint64_t pattern0_23_even_even[32] = {
    0b000000000000000000101111,
    0b000000000000000000110101,
    0b000000000000000000100110,
    0b000000000000000000011100,
    0b000000000000000000001011,
    0b000000000000000000010001,
    0b000000000000000000000010,
    0b000000000111000000000000,
    0b000000111101000000000000,
    0b000000101110000000000000,
    0b000000110100000000000000,
    0b000000100011000000000000,
    0b000000011001000000000000,
    0b000000001010000000000000,
    0b000000010000000000000000,
    0b000000000000000000000111
};
uint64_t pattern0_23_evenOdd_skip4[32] = {
0b000000000000000110000111,
0b000000000000000111000100,
0b000000000000000100000101,
0b000000000000000101000011,
0b000000000000000011000110,
0b000000000000000110000001,
0b000000000000000001000100,
0b000000000000000100000010,
0b000000000000000010000011,
0b000000000000000011000000,
0b000000000000000000000001,
0b000000000111000001000000,
0b000111000000000000010000,
0b000000000101000010000000,
0b000101000000000000000000,
0b000000000110000000000000,
0b000110000111000000000000,
0b000111000100000000000000,
0b000100000101000000000000,
0b000101000011000000000000,
0b000011000110000000000000,
0b000110000001000000000000,
0b000001000100000000000000,
0b000100000010000000000000,
0b000010000011000000000000,
0b000011000000000000000000,
0b000000000001000000000000,
0b001000000000000000000111,
0b000000010000000111000000,
0b010000000000000000000101,
0b000000000000000101000000,
0b000000000000000000000110
};
uint64_t pattern24_47_evenOdd_skip4[32] = {
0b000000000000000110000111,
0b000000000000000111000100,
0b000000000000000100000101,
0b000000000000000101000011,
0b000000000000000011000110,
0b000000000000000110000001,
0b000000000000000001000100,
0b000000000000000100000010,
0b000000000000000010000011,
0b000000000000000011000000,
0b000000000000000000000001,
0b000000000111000001000000,
0b000111000000000000010000,
0b000000000101000010000000,
0b000101000000000000000000,
0b000000000110000000000000,
0b000110000111000000000000,
0b000111000100000000000000,
0b000100000101000000000000,
0b000101000011000000000000,
0b000011000110000000000000,
0b000110000001000000000000,
0b000001000100000000000000,
0b000100000010000000000000,
0b000010000011000000000000,
0b000011000000000000000000,
0b000000000001000000000000,
0b001000000000000000000111,
0b000000010000000111000000,
0b010000000000000000000101,
0b000000000000000101000000,
0b000000000000000000000110
};
uint64_t pattern24_47_evenOdd_skip6_16electrode[16]=
{
0B000000000000000000000111,
0B000000111000000000000101,
0B000000101000000000000110,
0B000000110000000000000100,
0B000000100000000000000011,
0B000000011000000000000001,
0B000000001000000000000010,
0B000000010000000000000000,
0B000000111000000000000000,
0B000000101000000000000111,
0B000000110000000000000101,
0B000000100000000000000110,
0B000000011000000000000100,
0B000000001000000000000011,
0B000000010000000000000001,
0B000000000000000000000010
};
uint64_t pattern0_23_evenOdd_skip6_16electrode[16]=
{
0B000000000000000000000111,
0B000000111000000000000101,
0B000000101000000000000110,
0B000000110000000000000100,
0B000000100000000000000011,
0B000000011000000000000001,
0B000000001000000000000010,
0B000000010000000000000000,
0B000000111000000000000000,
0B000000101000000000000111,
0B000000110000000000000101,
0B000000100000000000000110,
0B000000011000000000000100,
0B000000001000000000000011,
0B000000010000000000000001,
0B000000000000000000000010
};

uint16_t pattern0_8_08[16] = {
    0b111000111, // 0  → P8..P0 = 1 1 1 0 0 0 1 1 1
    0b111000101, // 1  → 1 1 1 0 0 0 1 0 1
    0b101000101, // 2  → 1 0 1 0 0 0 1 0 1
    0b101000110, // 3  → 1 0 1 0 0 0 0 1 1
    0b110000110, // 4  → 1 1 0 0 0 0 0 1 1
    0b110000100, // 5  → 1 1 0 0 0 0 0 0 1
    0b100000100, // 6  → 1 0 0 0 0 0 0 0 1
    0b100000111, // 7  → 1 0 0 0 0 0 1 1 0
};
uint16_t pattern24_32_08[16] = {
    0b111000111, // 0  → 1 1 1 0 0 0 1 1 1
    0b111000101, // 1  → 1 1 1 0 0 0 1 0 1
    0b101000101, // 2  → 1 0 1 0 0 0 1 0 1
    0b101000110, // 3  → 1 0 1 0 0 0 0 1 1
    0b110000110, // 4  → 1 1 0 0 0 0 0 1 1
    0b110000100, // 5  → 1 1 0 0 0 0 0 0 1
    0b100000100, // 6  → 1 0 0 0 0 0 0 0 1
    0b100000111, // 7  → 1 0 0 0 0 0 1 1 0
};

void writePattern_24_32_08(uint64_t &data, uint8_t index)
{
    uint16_t p = pattern24_32_08[index & 0x0F];

    // clear bit 24..32
    data &= ~(((uint64_t)0x1FF) << 24);

    // write pattern
    data |= ((uint64_t)p << 24);
}
void writePattern_0_8_08(uint64_t &data, uint8_t index)
{
    uint16_t p = pattern0_8_08[index & 0x0F];

    // clear bit 0..8
    data &= ~((uint64_t)0x1FF);

    // write pattern
    data |= (uint64_t)p;
}


void writePattern_24_48(uint64_t *pattern, uint64_t &data, uint8_t index)
{
    uint32_t p = pattern[index & 0x1F]; // 25-bit pattern
    // debug.printf("  in =%d   ", index);
    // Mask 25 bit = (1<<25) - 1 = 0x1FFFFFF
    const uint64_t MASK25 = ((uint64_t)0x1FFFFFF) << 24;

    // xóa vùng 24..48
    data &= ~MASK25;

    // ghi pattern vào
    data |= ((uint64_t)p << 24);
}

void writePattern_0_23(uint64_t *pattern, uint64_t &data, uint8_t index)
{
    uint32_t p = pattern[index & 0x1F];  // 24-bit pattern
    // debug.printf("  in =%d   ", index);
    // Mask 24 bit = (1<<24) - 1 = 0xFFFFFF
    const uint64_t MASK24 = (uint64_t)0xFFFFFF;   // vùng 0..23

    // Xóa vùng 0..23
    data &= ~MASK24;

    // Ghi pattern vào 0..23
    data |= (uint64_t)p;
}
void writePattern_24_32(uint64_t &data, uint8_t index)
{
    uint16_t p = pattern24_32[index & 0x0F];

    // clear bit 24..32
    data &= ~(((uint64_t)0x1FF) << 24);

    // write pattern
    data |= ((uint64_t)p << 24);
}
void writePattern_0_8(uint64_t &data, uint8_t index)
{
    uint16_t p = pattern0_8[index & 0x0F];

    // clear bit 0..8
    data &= ~((uint64_t)0x1FF);

    // write pattern
    data |= (uint64_t)p;
}
void shift595_write48(uint64_t value)
{
    digitalWrite(PIN_LATCH, LOW);

    for (int i = 47; i >= 0; i--) {
        digitalWrite(PIN_CLK, LOW);
        digitalWrite(PIN_DATA, (value >> i) & 1);
        digitalWrite(PIN_CLK, HIGH);
    }

    digitalWrite(PIN_LATCH, HIGH);
}
String cmd = "";
void setADCsample() {
    // Enable ADC clock
    __HAL_RCC_ADC1_CLK_ENABLE();

    // Set sample time for channel 0
    ADC1->SMPR2 &= ~(7 << ADC_SMPR2_SMP0_Pos);   // clear
    ADC1->SMPR2 |=  (7 << ADC_SMPR2_SMP0_Pos);   // 4 = 84 cycles
}
#define NUM_I 32
#define NUM_J 32
float iir_prev_ADC0[NUM_I][NUM_J] = {0};  // lưu giá trị trước đó
float alpha = 0.2;  // có thể chỉnh (0.1 → 0.3 là hợp lý)
void scanner16Electrode(){
      // ==================== chọn Even_16Elec_0 và Even_16ELec_1
    CD4053_init(&select_cur_16or32elec);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 2
    // ==================== chọn cấp dòng kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_cur_odd_and_even_16);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD); // cấp dòng chẵn lẻ cho U29 và U31
    // ===> EVEN_CUR_16ELEC_0, 1 phải thông với current plus, minus

    // ==================== chọn thu áp kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_volt_odd_and_even_16);
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // ==================== chọn thu áp kiểu 16 điện cực hay 32 điện cực 
    CD4053_init(&select_volt_16or32elec);  // U14
    CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
    CD4053_setY(&select_volt_16or32elec, ELECTRODE16);
    for (int i = 0; i < 16; i++)
    {
        writePattern_24_32(shiftData, i);
        for(int j = 0; j < 13;j++){
            int step_up = i + j + 2;
            if (step_up > 15)
                step_up = step_up - 16;  
            writePattern_0_8(shiftData, step_up);
            load_channel(shiftData);
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.3 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();
            debug.print(" ");
            debug.flush();
        }
        debug.println(" ");
        debug.flush();
        
    }
}

void debug__16(int i, int j){
    debug.println("");

    String input = debug.readStringUntil('\n'); 
    input.trim();
    sscanf(input.c_str(), "%d %d", &i, &j);
    debug.print("Start injecting/measuring index -> ");
    debug.print(i)    ;
    debug.print(" / ");
    debug.print(j)    ;
    debug.print(" <-");
    debug.println("") ;
      // ==================== chọn Even_16Elec_0 và Even_16ELec_1
    CD4053_init(&select_cur_16or32elec);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 2
    // ==================== chọn cấp dòng kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_cur_odd_and_even_16);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD); // cấp dòng chẵn lẻ cho U29 và U31
    // ===> EVEN_CUR_16ELEC_0, 1 phải thông với current plus, minus

    // ==================== chọn thu áp kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_volt_odd_and_even_16);
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // ==================== chọn thu áp kiểu 16 điện cực hay 32 điện cực 
    CD4053_init(&select_volt_16or32elec);  // U14
    CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
    CD4053_setY(&select_volt_16or32elec, ELECTRODE16);

    writePattern_24_32(shiftData, i);
    //AmplifyingCentre(i,j,0);
            int step_up = i + j + 2;
            if (step_up > 15)
                step_up = step_up - 16;  
            writePattern_0_8(shiftData, step_up);
            load_channel(shiftData);
            printBinary(shiftData,32);
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();
            debug.print(" ");
            debug.flush();
 
        debug.println(" ");

}


void scanner16Electrode_8(){
      // ==================== chọn Even_16Elec_0 và Even_16ELec_1
    CD4053_init(&select_cur_16or32elec);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 2
    // ==================== chọn cấp dòng kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_cur_odd_and_even_16);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD); // cấp dòng chẵn lẻ cho U29 và U31
    // ===> EVEN_CUR_16ELEC_0, 1 phải thông với current plus, minus

    // ==================== chọn thu áp kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_volt_odd_and_even_16);
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // ==================== chọn thu áp kiểu 16 điện cực hay 32 điện cực 
    CD4053_init(&select_volt_16or32elec);  // U14
    CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
    CD4053_setY(&select_volt_16or32elec, ELECTRODE16);
    for (int i = 8; i < 16; i++)
    {
        writePattern_24_32(shiftData, i);
        for(int j = 8; j < 13;j++){
            int step_up = i + j + 2;
            if (step_up > 15)
                step_up = step_up - 16;  
            writePattern_0_8(shiftData, step_up);
            load_channel(shiftData);
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();
            debug.print(" ");
            debug.flush();
        }
        debug.println(" ");
        debug.flush();
        
    }
}




uint64_t pattern0_23_even_odd_scan_16to32[] =
{
0b000111000111000000000000,
0b000111000101000000000000,
0b000101000101000000000000,
0b000101000110000000000000,
0b000110000110000000000000,
0b000110000100000000000000,
0b000100000100000000000000,
0b000100000011000000000000,
0b000011000011000000000000,
0b000011000001000000000000,
0b000001000001000000000000,
0b000001000010000000000000,
0b000010000010000000000000,
0b000010000000000000000000,
0b000000000000000000000000,
0b000000000111000000000000
};
uint64_t pattern24_48_even_odd_scan_16to32[] =
{
0b000111000111000000000000,
0b000111000101000000000000,
0b000101000101000000000000,
0b000101000110000000000000,
0b000110000110000000000000,
0b000110000100000000000000,
0b000100000100000000000000,
0b000100000011000000000000,
0b000011000011000000000000,
0b000011000001000000000000,
0b000001000001000000000000,
0b000001000010000000000000,
0b000010000010000000000000,
0b000010000000000000000000,
0b000000000000000000000000,
0b000000000111000000000000
};
void scanner16to32Electrode(){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
    CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    for(int i = 0; i < 16; i++){
        delayMicroseconds(500);
        writePattern_24_48(pattern24_48_even_odd_scan_16to32, shiftData, i);
        for(int j = 0; j < 13; j++){
            int step_up = i + j + 2;
            if(step_up >  15)step_up = step_up - 16;
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);

            delayMicroseconds(100);
            writePattern_0_23(pattern0_23_even_odd_scan_16to32, shiftData, step_up);
            load_channel(shiftData);
            
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();
            debug.print(" ");
            debug.flush();

        }
        debug.println(" ");
        debug.flush();

    }
}


void scanner16to32Electrode_debug(int i, int j){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
    CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    delayMicroseconds(500);
    writePattern_24_48(pattern24_48_even_odd_scan_16to32, shiftData, i);
    int step_up = i + j + 2;
    if(step_up >  15)step_up = step_up - 16;
    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    delayMicroseconds(100);
    writePattern_0_23(pattern0_23_even_odd_scan_16to32, shiftData, step_up);
    load_channel(shiftData);
    
    delayMicroseconds(100);
    float adcValue1 = analogRead(ADC0_PIN);
    float adcValue2 = analogRead(ADC0_PIN);
    float adcValue3 = analogRead(ADC0_PIN);
    float final_value = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
    debug.printf("< Injecting E%d E%d | Measuring E%d E%d | ", i*2, ((i+1)*2)%32, step_up*2, ((step_up+1)*2)%32);
    debug.flush();
    debug.print(final_value);
    debug.flush();
    debug.print("> ");
    debug.flush();



}



void scan2plate16_3d()
{
    for(int i = 0; i < 16; i++){
        CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
        CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
        CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
        CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
        // trên
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        delayMicroseconds(500);
        writePattern_24_48(pattern24_48_even_odd_scan_16to32, shiftData, i);
        for(int j = 0; j < 13; j++){
            int step_up = i + j + 2;
            if(step_up >  15)step_up = step_up - 16;
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);

            delayMicroseconds(100);
            writePattern_0_23(pattern0_23_even_odd_scan_16to32, shiftData, step_up);
            load_channel(shiftData);
            
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.print(" ");
        }

        // dưới 
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec, ELECTRODE16);
        writePattern_24_32(shiftData, i);
        for(int j = 0; j < 13;j++){
            int step_up = i + j + 2;
            if (step_up > 15)
                step_up = step_up - 16;  
            writePattern_0_8(shiftData, step_up);
            load_channel(shiftData);
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.print(" ");
        }
        debug.println(" ");
    }
}

uint64_t mang0_15[16] = {
0b000000000000000000000111,
0b000000000000000111000111,
0b000000000000000111000101,
0b000000000000000101000101,
0b000000000000000101000110,
0b000000000000000110000110,
0b000000000000000110000100,
0b000000000000000100000100,
0b000000000000000100000011,
0b000000000000000011000011,
0b000000000000000011000001,
0b000000000000000001000001,
0b000000000000000001000010,
0b000000000000000010000010,
0b000000000000000010000000,
0b000000000000000000000000
};
uint64_t mang16_31[16] = {
0b000000000111000000000000,
0b000111000111000000000000,
0b000111000101000000000000,
0b000101000101000000000000,
0b000101000110000000000000,
0b000110000110000000000000,
0b000110000100000000000000,
0b000100000100000000000000,
0b000100000011000000000000,
0b000011000011000000000000,
0b000011000001000000000000,
0b000001000001000000000000,
0b000001000010000000000000,
0b000010000010000000000000,
0b000010000000000000000000,
0b000000000000000000000000
};

void scanner32Electrode_3D(int _auto, int _i, int _j){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    for(int i = 0; i < 16; i++){
        int ind  = 0;
        // debug.printf("Stim E%d - E%d: \r\n", i - 1, i);
        // cấp dòng ở 1 cặp
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);

        delayMicroseconds(100);
        writePattern_24_48(mang0_15, shiftData, i);
        // đo hết 1 vòng 0-15
        for(int j = 0; j < 16; j++){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
            int step1 = i + j;
            if (step1 > 15) step1 -= 16;
            if(step1 == i || abs(step1 - i) == 1 || abs(step1 - i) == 15 )  continue;
            // debug.printf("%d     Meas E%d - E%d  !! ",ind++,  step1 - 1, step1);
            writePattern_0_23(mang0_15, shiftData, step1);
            load_channel(shiftData);
            delayMicroseconds(500);
            readAdc(1);
            // debug.println();
        }
        // đo sang vòng 16 -31
        for(int j = 0; j < 16; j++){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            // if(j == 16) debug.printf(" %d     Meas E%d - E%d  !! ", j * 2 - 1, j);
            // else debug.printf("%d      Meas E%d - E%d  !! ",ind++, j - 1, j);
            writePattern_0_23(mang16_31, shiftData, j);
            load_channel(shiftData);
            delayMicroseconds(500);
            readAdc(1);
            // debug.println();
        }
        debug.print("\r\n");
        debug.flush();

    }




    for(int i = 0; i < 16; i++){ // i = 14
        int ind = 0;
        // cấp dòng ở 1 cặp
        // if(i == 16) debug.printf("Stim E%d - E%d: \r\n", 31, i + 16);
        // else debug.printf("Stim E%d - E%d: \r\n", i - 1 + 16, i + 16);
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);

        delayMicroseconds(100);
        writePattern_24_48(mang16_31, shiftData, i);

        // đo hết 1 vòng 16 - 31
        for(int j = 16; j < 31; j++){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            int step1 = i + j;
            if (step1 > 31) step1 -= 16;
            if(step1 == i + 16|| abs(step1 - i - 16) == 1 || abs(step1 - i - 16) == 15 )  continue;
            // debug.printf("%d     Meas E%d - E%d  !! ",ind++,  step1 - 1, step1);
            writePattern_0_23(mang16_31, shiftData, step1 - 16);
            load_channel(shiftData);
            delayMicroseconds(500);
            readAdc(1.8);
            // debug.println();
        }
        // đo sang vòng 0 - 15
        for(int j = 0; j < 16; j++){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        
            // if(j == 0) debug.printf("%d      Meas E%d - E%d  !! ", 15, j);
            // else debug.printf("%d      Meas E%d - E%d  !! ",ind++, j - 1,j );
            writePattern_0_23(mang0_15, shiftData, j);
            load_channel(shiftData);
            delayMicroseconds(500);
            readAdc(1.8);
            // debug.println();
        }
        debug.print("\r\n");
        debug.flush();
    }
}
void scanner32Electrode(){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    for(int i = 0; i < 32; i++){
        if ((0<=i)&&(i<15)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if(i==15){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if((16<=i)&&(i<31)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        } 
        else if(i==31){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }
        delayMicroseconds(500);
        writePattern_24_48(pattern24_48_32, shiftData, i);
        for(int j = 0; j < 29; j++){
            int step_up = i + j + 2;
            if(step_up >  31)step_up = step_up - 32;
            
            if ((0<=step_up)&&(step_up<15)){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
            }
            else if(step_up==15){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            }
            else if((16<=step_up)&&(step_up<31)){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            } 
            else if(step_up==31){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
            }
            delayMicroseconds(100);
            writePattern_0_23(pattern0_23_32, shiftData, step_up);
            
            load_channel(shiftData);
            
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();
            debug.print(" ");
            debug.flush();
        }
        debug.println(" ");
        debug.flush();
    }
}

void scanner8Electrode(){
    // ==================== chọn Even_16Elec_0 và Even_16ELec_1
    CD4053_init(&select_cur_16or32elec);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 2
    // ==================== chọn cấp dòng kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_cur_odd_and_even_16);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD); // cấp dòng chẵn lẻ cho U29 và U31
    // ===> EVEN_CUR_16ELEC_0, 1 phải thông với current plus, minus

    // ==================== chọn thu áp kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_volt_odd_and_even_16);
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // ==================== chọn thu áp kiểu 16 điện cực hay 32 điện cực 
    CD4053_init(&select_volt_16or32elec);  // U14
    CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
    CD4053_setY(&select_volt_16or32elec, ELECTRODE16);
    delayMicroseconds(10000);

    for (int i = 0; i < 8; i++)
    {
        writePattern_24_32_08(shiftData, i);
        for(int j = 0; j < 5;j++){
           //AmplifyingCentre(i,j,isRef);
            int step_up = i + j + 2;
            if (step_up > 7)
                step_up = step_up - 8;  
            writePattern_0_8_08(shiftData, step_up);
            load_channel(shiftData);
            delayMicroseconds(1000);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.flush();

            debug.print(" ");
            debug.flush();

        }
        debug.println(" ");
        debug.flush();        
    }
}
void debug__8(int i, int j){
    debug.println("");

    String input = debug.readStringUntil('\n'); 
    input.trim();
    sscanf(input.c_str(), "%d %d", &i, &j);
    debug.print("Start injecting/measuring index -> ");
    debug.print(i);
    debug.print(" / ");
    debug.print(j);
    debug.print(" <-");
    debug.println("");
      // ==================== chọn Even_16Elec_0 và Even_16ELec_1
    CD4053_init(&select_cur_16or32elec);
    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 1
    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);  // current 16elec 2
    // ==================== chọn cấp dòng kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_cur_odd_and_even_16);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD); // cấp dòng chẵn lẻ cho U29 và U31
    // ===> EVEN_CUR_16ELEC_0, 1 phải thông với current plus, minus

    // ==================== chọn thu áp kiểu chẵn chẵn, chẵn lẻ, hoặc lẻ lẻ
    CD4052_init(&select_volt_odd_and_even_16);
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // ==================== chọn thu áp kiểu 16 điện cực hay 32 điện cực 
    CD4053_init(&select_volt_16or32elec);  // U14
    CD4053_setX(&select_volt_16or32elec, ELECTRODE16);
    CD4053_setY(&select_volt_16or32elec, ELECTRODE16);

    writePattern_24_32_08(shiftData, i);
    //AmplifyingCentre(i,j,0);
            int step_up = i + j + 2;
            if (step_up > 7)
                step_up = step_up - 8;  
            writePattern_0_8_08(shiftData, step_up);
            printBinary(shiftData, 24);
            load_channel(shiftData);
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[i][j]);
            debug.print(" ");
 
        debug.println(" ");

}

void current_one_channel(int i){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    if ((0<=i)&&(i<15)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if(i==15){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if((16<=i)&&(i<31)){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    } 
    else if(i==31){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    }
    delayMicroseconds(2000);
    debug.printf("E%d, E%d:  ", i, i + 1);
    writePattern_24_48(pattern24_48_32, shiftData, i);
    for(int j = 0; j < 29; j++){
        int step_up = i + j + 2;
        if(step_up >  31)step_up = step_up - 32;
        
        if ((0<=step_up)&&(step_up<15)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
        else if(step_up==15){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        else if((16<=step_up)&&(step_up<31)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        } 
        else if(step_up==31){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }

        writePattern_0_23(pattern0_23_32, shiftData, step_up);
        
        load_channel(shiftData);
        
        delayMicroseconds(1000);
        float adcValue1 = analogRead(ADC0_PIN);
        float adcValue2 = analogRead(ADC0_PIN);
        float adcValue3 = analogRead(ADC0_PIN);
        data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
        debug.print(data_ADC0[i][j]);
        debug.print(" ");
    }
    debug.println(" ");
    delay(800);
}
void debug_oneVolt_oneCurrent(int i, int j)
{
        if ((0<=i)&&(i<14)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if(i==14){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }
        else if((16<=i)&&(i<30)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        } 
        else if(i==30){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        writePattern_24_48(pattern24_48_32, shiftData, i);
        int step_up = i + j + 2;
        if(step_up >  31)step_up = step_up - 32;
        
        if ((0<=step_up)&&(step_up<14)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
        else if(step_up==14){ // 14 - 16
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        else if((16<=step_up)&&(step_up<30)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        else if(i==30){ // 30 -0
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }

        writePattern_0_23(pattern0_23_32, shiftData, step_up);
        debug.println(shiftData, BIN);
        load_channel(shiftData);
        
        delayMicroseconds(100);
        float adcValue1 = analogRead(ADC0_PIN);
        float adcValue2 = analogRead(ADC0_PIN);
        float adcValue3 = analogRead(ADC0_PIN);
        data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
        debug.printf("dong: %d, ap: %d \r\n", i, step_up);
}
void debugSelectVolt_Cur16Or32(int indexCur, int indexVolt)
{
    if ((0<=indexCur)&&(indexCur<15)){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if(indexCur==15){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    }
    else if((16<=indexCur)&&(indexCur<31)){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    } 
    else if(indexCur==31){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }

    if ((0<=indexVolt)&&(indexVolt<15)){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }
    else if(indexVolt==15){ // 14 - 16
        CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    }
    else if((16<=indexVolt)&&(indexVolt<31)){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    }
    else if(indexVolt==31){ // 30 -0
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }
    debug.printf("indexCur = %d, indexVolt = %d \r\n", indexCur, indexVolt);
}
void debugSelectCur_n_volt_even_or_odd(int index1){
    debug.printf("indexEvenOdd = %d\r\n", index1);
    CD4052_setChannel(&select_cur_odd_and_even_16,index1);
    CD4052_setChannel(&select_cur_odd_and_even_32,index1);
    CD4052_setChannel(&select_volt_odd_and_even_16,index1);
    CD4052_setChannel(&select_volt_odd_and_even_32,index1);


}
void debug_one_current_channel(int i){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    debug.printf("E%d, E%d", i, i + 2);
    if ((0<=i)&&(i<15)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if(i==15){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if((16<=i)&&(i<31)){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    } 
    else if(i==31){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    }
    writePattern_24_48(pattern24_48_32, shiftData, i);
    load_channel(shiftData);
    debug.println(shiftData, BIN);
}
void debug_one_voltage_channel(int i)
{
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    debug.printf("E%d, E%d", i, i + 1);
    if ((0<=i)&&(i<15)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }
    else if(i==15){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    }
    else if((16<=i)&&(i<31)){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    } 
    else if(i==31){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }
    writePattern_0_23(pattern0_23_32, shiftData, i);
    load_channel(shiftData);
    debug.println(shiftData, BIN);
}
void current_one_channel_meas_voltage_one_channel(int i, int j){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    if ((0<=i)&&(i<15)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if(i==15){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
    }
    else if((16<=i)&&(i<31)){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    } 
    else if(i==31){
        CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
        CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
    }
    delayMicroseconds(2000);
    writePattern_24_48(pattern24_48_32, shiftData, i);
    int step_up = i + j + 2;
    if(step_up >  31)step_up = step_up - 32;
    debug.printf("Cấp dòng E%d, E%d:  , Thu áp E%d, E%d  \r\n", i, i + 1 , step_up, step_up + 1);
    if ((0<=step_up)&&(step_up<15)){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }
    else if(step_up==15){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    }
    else if((16<=step_up)&&(step_up<31)){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
    } 
    else if(step_up==31){
        CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
        CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
    }

    writePattern_0_23(pattern0_23_32, shiftData, step_up);
    
    load_channel(shiftData);
    
    delayMicroseconds(1000);
    float adcValue1 = analogRead(ADC0_PIN);
    float adcValue2 = analogRead(ADC0_PIN);
    float adcValue3 = analogRead(ADC0_PIN);
    data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
    debug.print(data_ADC0[i][j]);
    debug.print(" ");
    debug.println(" ");
    delay(800);

}
void selectCurrent(int _i)
{
    // debug.printf("Current, E%d, E%d\n", _i, _i + 5);
    if ((0<=_i)&&(_i<=10)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if((_i>=11) && _i <= 15){
            if(_i == 11 || _i == 13 || _i == 15){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
            }else if(_i == 12 || _i == 14){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if((16<=_i)&&(_i<27)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        } 
        else if((_i>=27) && (_i<=31)){
            if(_i == 28 || _i == 30){
                // CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_16, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
            }else if(_i == 27 ||_i == 29 || _i == 31){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }
}
void selectVoltage(int step_up){
        //int step_up = _i + _j + 2;
        if(step_up >  31)step_up = step_up - 32;
        // debug.printf("Volt, E%d, E%d:   ",step_up, step_up+5);
        if ((0<=step_up)&&(step_up<=10)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
        else if((step_up>= 11) && (step_up <= 15)){
            if(step_up == 11 || step_up == 13 || step_up == 15){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                
            }else if(step_up == 12 || step_up == 14){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        else if((16<=step_up)&&(step_up<27)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        } 
        else if((step_up>=27) && (step_up <= 31)){
             if(step_up == 28 || step_up == 30){
                CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
            }else if(step_up == 27 ||step_up == 29 || step_up == 31){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
}
uint64_t pattern24_47_evenOdd_skip4_16electrode[16]=
{
0b000000000000000000001111,
0b000000000000000000010101,
0b000000000000000000000110,
0b000000000111000000100000,
0b000000000101000000011000,
0b000000000110000000001000,
0b000000000100000000010000,
0b000000000011000000000000,
0b000000001111000000000000,
0b000000010101000000000000,
0b000000000110000000000000,
0b000000000100000000111000,
0b000000000011000000101000,
0b000000000001000000110000,
0b000000000010000000100000,
0b000000000000000000011000
};

uint64_t pattern0_23_evenOdd_skip4_16electrode[16]=
{
0b000000000000000000001111,
0b000000000000000000010101,
0b000000000000000000000110,
0b000000000111000000100000,
0b000000000101000000011000,
0b000000000110000000001000,
0b000000000100000000010000,
0b000000000011000000000000,
0b000000001111000000000000,
0b000000010101000000000000,
0b000000000110000000000000,
0b000000000100000000111000,
0b000000000011000000101000,
0b000000000001000000110000,
0b000000000010000000100000,
0b000000000000000000011000

};
void scan16_skip4(int _auto, int _i, int _j){
    int n_el = 16;
    int n_el_step  = n_el - 1;
    
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
    if(_auto == 1){
        for(int i = 0; i < 16; i++){
            if(i >= 0 && i <= 2){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }else if(i>=3 && i <= 7){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }else if(i >= 8 && i <= 10){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }else if(i >= 11 && i <= 15){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            delayMicroseconds(500);
            writePattern_24_48(pattern24_47_evenOdd_skip4_16electrode, shiftData, i);
            for(int j = 0; j < 15; j++){
                int step_up = i + j + 1;
                if(step_up > 15)step_up -= 16;
                if(j == 4 || j == 10) continue;
                if(step_up >= 0 && step_up <= 2){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }else if(step_up>=3 && step_up <= 7){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }else if(step_up >= 8 && step_up <= 10){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }else if(step_up >= 11 && step_up <= 15){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }
                delayMicroseconds(100);
                writePattern_0_23(pattern0_23_evenOdd_skip4_16electrode, shiftData,step_up);
                delayMicroseconds(100);
                load_channel(shiftData);
                delayMicroseconds(100);
                float adcValue1 = analogRead(ADC0_PIN);
                float adcValue2 = analogRead(ADC0_PIN);
                float adcValue3 = analogRead(ADC0_PIN);
                data_ADC0[i][step_up] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
                debug.print(data_ADC0[i][step_up]);
                debug.flush();
                debug.print(" ");
                debug.flush();
            }
            debug.println(" ");
            debug.flush();
        }
    }else {
        if(_i >= 0 && _i <= 2){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }else if(_i>=3 && _i <= 7){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }else if(_i >= 8 && _i <= 10){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }else if(_i >= 11 && _i <= 15){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        debug.printf("Current, E%d, E%d  ", _i * 2, _i * 2 + 10);
        delayMicroseconds(500);
        writePattern_24_48(pattern24_47_evenOdd_skip4_16electrode, shiftData, _i);
        int step_up = _i + _j + 1;
        if(_j == 4 || _j == 10) return;
        if(step_up >= 0 && step_up <= 2){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }else if(step_up>=3 && step_up <= 7){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }else if(step_up >= 8 && step_up <= 10){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }else if(step_up >= 11 && step_up <= 15){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        debug.printf("Volt, E%d, E%d:   ",step_up * 2, step_up * 2 + 10);
        delayMicroseconds(100);
        writePattern_0_23(pattern0_23_evenOdd_skip4_16electrode, shiftData,step_up);
        delayMicroseconds(100);
        load_channel(shiftData);
        delayMicroseconds(100);
        float adcValue1 = analogRead(ADC0_PIN);
        float adcValue2 = analogRead(ADC0_PIN);
        float adcValue3 = analogRead(ADC0_PIN);
        data_ADC0[_i][step_up] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
        debug.print(data_ADC0[_i][step_up]);
        debug.flush();
        debug.print(" ");
        debug.flush();
        debug.println(" ");
    }
}
int next = 0;
void scanner32_skip4(int _auto, int _i, int _j)
{
    // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
    // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
    // CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
    // CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
    if(_auto == 1){
        for(int i = 0; i < 32; i++){
            if ((0<=i)&&(i<=10)){
                    CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if((i>=11) && i <= 15){
                if(i == 11 || i == 13 || i == 15){
                    // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                    // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
                    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
                }else if(i == 12 || i == 14){
                    // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                    // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                    CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
                }
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if((16<=i)&&(i<27)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            } 
            else if((i>=27) && (i<=31)){
                if(i == 28 || i == 30){
                    // CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                    // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
                    CD4052_setChannel(&select_cur_odd_and_even_16, ODD_ODD);
                    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
                }else if(i == 27 ||i == 29 || i == 31){
                    // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                    // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                    CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
                }
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }
            delayMicroseconds(500);
            writePattern_24_48(pattern24_47_evenOdd_skip4, shiftData, i);
            //=========================================================================\\\\\\\/
            for(int j = 0; j < 32; j++){
                if(j == 3 || j == 25 || j ==30)continue;
                int step_up = i + j + 2;
                if(step_up >  31)step_up = step_up - 32;
                debug.printf("Volt, E%d, E%d, Current: E%d, E%d    ", i, i + 5, step_up, step_up+5);
                if ((0<=step_up)&&(step_up<=10)){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }
                else if((step_up>= 11) && (step_up <= 15)){
                    if(step_up == 11 || step_up == 13 || step_up == 15){
                        CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                        CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                        
                    }else if(step_up == 12 || step_up == 14){
                        CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                        CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                    }
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }
                else if((16<=step_up)&&(step_up<27)){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                } 
                else if((step_up>=27) && (step_up <= 31)){
                    if(step_up == 28 || step_up == 30){
                        CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                        CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
                    }else if(step_up == 27 ||step_up == 29 || step_up == 31){
                        CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                        CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                    }
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }
                delayMicroseconds(500);
                writePattern_0_23(pattern0_23_evenOdd_skip4, shiftData, step_up);
                load_channel(shiftData);
                // debug.printf("[%d,%d]",step_up, step_up+5);
                delayMicroseconds(100);
                float adcValue1 = analogRead(ADC0_PIN);
                float adcValue2 = analogRead(ADC0_PIN);
                float adcValue3 = analogRead(ADC0_PIN);
                data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
                debug.print(data_ADC0[i][j]);
                debug.println(" ");
                
                // delay(500);
            }
            debug.println(" ");
        }
    }else{
        if ((0<=_i)&&(_i<=10)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if((_i>=11) && _i <= 15){
            if(_i == 11 || _i == 13 || _i == 15){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_ODD);
            }else if(_i == 12 || _i == 14){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }
        else if((16<=_i)&&(_i<27)){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        } 
        else if((_i>=27) && (_i<=31)){
            if(_i == 28 || _i == 30){
                // CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                // CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_16, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
            }else if(_i == 27 ||_i == 29 || _i == 31){
                // CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                // CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
                CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_cur_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }
        delayMicroseconds(500);
        writePattern_24_48(pattern24_47_evenOdd_skip4, shiftData, _i);
        if(_j == 3 || _j == 25 || _j ==30){
            // debug.print(" bo qua    ");
            return;
        }
        int step_up = _i + _j + 2;
        // debug.printf("Volt, E%d, E%d, Current: E%d, E%d    ", _i, _i + 5, step_up, step_up+5);

        if(step_up >  31)step_up = step_up - 32;
        // debug.printf("Volt, E%d, E%d, Current: E%d, E%d    ", _i, _i + 5, step_up, step_up+5);
        if ((0<=step_up)&&(step_up<=10)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
        else if((step_up>= 11) && (step_up <= 15)){
            if(step_up == 11 || step_up == 13 || step_up == 15){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_ODD);
                CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_ODD);
                
            }else if(step_up == 12 || step_up == 14){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD  );
            }
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        else if((16<=step_up)&&(step_up<27)){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        } 
        else if((step_up>=27) && (step_up <= 31)){
             if(step_up == 28 || step_up == 30){
                CD4052_setChannel(&select_volt_odd_and_even_16, ODD_ODD);
                CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
            }else if(step_up == 27 ||step_up == 29 || step_up == 31){
                CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
                CD4052_setChannel(&select_volt_odd_and_even_32, ODD_ODD);
            }
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }
        delayMicroseconds(100);
        writePattern_0_23(pattern0_23_evenOdd_skip4, shiftData, step_up);
        
        load_channel(shiftData);
        
        delayMicroseconds(100);
        float adcValue1 = analogRead(ADC0_PIN);
        float adcValue2 = analogRead(ADC0_PIN);
        float adcValue3 = analogRead(ADC0_PIN);
        data_ADC0[_i][step_up] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
        debug.print(data_ADC0[_i][step_up]);
        debug.print(" ");
    }
    
}
void scan16_skip6(int _auto, int _i, int _j){
    int n_el = 16;
    int n_el_step  = n_el - 1;
    
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
    if(_auto == 1){
        for(int i = 0; i < 16; i++){
            if(i == 0){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }else if(i>=1 && i <= 7){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }else if(i == 8){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }else if(i >= 9 && i <= 15){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }
            delayMicroseconds(500);
            writePattern_24_48(pattern24_47_evenOdd_skip6_16electrode, shiftData, i);
            for(int j = 0; j < 15; j++){
                int step_up = i + j + 1;
                if(step_up > 15)step_up -= 16;
                if(j == 6 || j == 8) continue;
                if(step_up == 0){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }else if(step_up>=1 && step_up <= 7){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }else if(step_up == 8){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }else if(step_up >= 9 && step_up <= 15){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }

                delayMicroseconds(100);
                writePattern_0_23(pattern0_23_evenOdd_skip6_16electrode, shiftData,step_up);
                delayMicroseconds(100);
                load_channel(shiftData);
                delayMicroseconds(500);
                float adcValue1 = analogRead(ADC0_PIN);
                float adcValue2 = analogRead(ADC0_PIN);
                float adcValue3 = analogRead(ADC0_PIN);
                data_ADC0[i][step_up] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
                debug.print(data_ADC0[i][step_up]);
                debug.flush();
                debug.print(" ");
                debug.flush();
            }
            debug.println(" ");
            debug.flush();
        }
    }else {
        if(_i == 0){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
        }else if(_i>=1 && _i <= 7){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }else if(_i == 8){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }else if(_i >= 9 && _i <= 15){
            CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
            CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
        }
        debug.printf("Current, E%d, E%d  ", _i * 2, _i * 2 + 14);
        debug.flush();
        delayMicroseconds(500);
        writePattern_24_48(pattern24_47_evenOdd_skip6_16electrode, shiftData, _i);
        int step_up = _i + _j + 1;
        if(_j == 6 || _j == 8) return;
        if(step_up == 0){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
        }else if(step_up>=1 && step_up <= 7){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }else if(step_up == 8){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }else if(step_up >= 9 && step_up <= 15){
            CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
            CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
        }
        debug.printf("Volt, E%d, E%d:   ",step_up * 2, step_up * 2 + 14);
        debug.flush();
        delayMicroseconds(100);
        writePattern_0_23(pattern0_23_evenOdd_skip6_16electrode, shiftData,step_up);
        delayMicroseconds(100);
        load_channel(shiftData);
        delayMicroseconds(100);
        float adcValue1 = analogRead(ADC0_PIN);
        float adcValue2 = analogRead(ADC0_PIN);
        float adcValue3 = analogRead(ADC0_PIN);
        data_ADC0[_i][step_up] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
        debug.print(data_ADC0[_i][step_up]);
        debug.flush();
        debug.print(" ");
        debug.flush();
        debug.println(" ");
        debug.flush();

    }
}

void scan_16_even_even(int _auto, int _i, int _j){
    CD4052_setChannel(&select_volt_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_volt_odd_and_even_32, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_16, EVEN_EVEN);
    CD4052_setChannel(&select_cur_odd_and_even_32, EVEN_EVEN);
    if( _auto == 1){
        for(int i = 0; i < 16; i++){
            if ((0<=i)&&(i<7)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if(i==7){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if((8<=i)&&(i<15)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            } 
            else if(i==15){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }
            delayMicroseconds(500);
            writePattern_24_48(pattern24_48_even_even, shiftData, i);
            for(int j = 0; j < 13; j++){
                int step_up = i + j + 2;
                if(step_up >  15)step_up = step_up - 16;
                if ((0<=step_up)&&(step_up<7)){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }
                else if(step_up==7){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                }
                else if((8<=step_up)&&(step_up<15)){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
                } 
                else if(step_up==15){
                    CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                    CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
                }
                delayMicroseconds(100);
                writePattern_0_23(pattern0_23_even_even, shiftData, step_up);             
                load_channel(shiftData);
                
                delayMicroseconds(100);
                float adcValue1 = analogRead(ADC0_PIN);
                float adcValue2 = analogRead(ADC0_PIN);
                float adcValue3 = analogRead(ADC0_PIN);
                data_ADC0[i][j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
                debug.print(data_ADC0[i][j]);
                debug.print(" ");
            }
            debug.println(" ");
        }
    }else{
            if ((0<=_i)&&(_i<7)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if(_i==7){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE16);
            }
            else if((8<=_i)&&(_i<15)){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE32);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            } 
            else if(_i==15){
                CD4053_setX(&select_cur_16or32elec,ELECTRODE16);
                CD4053_setY(&select_cur_16or32elec,ELECTRODE32);
            }
            delayMicroseconds(500);
            writePattern_24_48(pattern24_48_even_even, shiftData, _i);
            debug.printf("cấp dòng: E%d, E%d  ", _i * 2 , _i * 2 + 2);
            printBinary(pattern24_48_even_even[_i], 24);
            int step_up = _i + _j + 2;
            if(step_up >  15)step_up = step_up - 16;
            debug.printf("Thu dòng: E%d, E%d  ", step_up * 2, step_up * 2 + 2);
            
            if ((0<=step_up)&&(step_up<7)){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
            }
            else if(step_up==7){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE16);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            }
            else if((8<=step_up)&&(step_up<15)){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE32);
            } 
            else if(step_up==15){
                CD4053_setX(&select_volt_16or32elec,ELECTRODE32);
                CD4053_setY(&select_volt_16or32elec,ELECTRODE16);
            }
            delayMicroseconds(100);
            writePattern_0_23(pattern0_23_even_even, shiftData, step_up);
            printBinary(pattern0_23_even_even[step_up], 24);
            load_channel(shiftData);
            printBinary(shiftData, 48);
            
            delayMicroseconds(100);
            float adcValue1 = analogRead(ADC0_PIN);
            float adcValue2 = analogRead(ADC0_PIN);
            float adcValue3 = analogRead(ADC0_PIN);
            data_ADC0[_i][_j] = ( 3.2 * (adcValue1  + adcValue2 + adcValue3) ) / 6000 ;  //6000
            debug.print(data_ADC0[_i][_j]);
            debug.println(" ");
    }
}
enum MODE{
    MODE_IDLE,
    MODE_SCAN_32,
    MODE_SCAN_8,
    MODE_DEBUG_8,
    MODE_DEBUG_16,
    MODE_SCAN_16_EVEN_EVEN,
    MODE_SCAN_16_EVEN_ODD,
    MODE_SCAN_16_EVEN_ODD_8,
    MODE_SCAN_32_SKIP_4,
    MODE_DEBUG_32_SKIP_4,
    MODE_SCAN_16_SKIP_4,
    MODE_DEBUG_16_SKIP_4,
    MODE_SCAN_16_SKIP_6,
    MODE_DEBUG_16_SKIP_6,
    MODE_SCAN_16to32_EVEN_ODD,
    MODE_3D,
    MODE_DEBUG_3D,
    GET_REFERENCE
};
MODE mode = MODE_IDLE;

void setup() 
{
  debug.begin(19200);
  pinMode(PIN_LATCH, OUTPUT);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_CLK, OUTPUT);
  pinMode(LED, OUTPUT);
  digitalWrite(PIN_LATCH, LOW);
  digitalWrite(PIN_DATA, LOW);
  digitalWrite(PIN_CLK, LOW);
  pinMode(SEL_CUR_16or32ELEC0, OUTPUT);
  pinMode(SEL_CUR_16or32ELEC1, OUTPUT);
  pinMode(PB12, OUTPUT);
  pinMode(PB13, OUTPUT);
  analogReadResolution(12);
  setADCsample();
  // =================== cấu hình 2x AD9850 phi = 0 va phi = 90 ======================//
  AD9850_init(&ad0);
  AD9850_init(&ad90);
  AD9850_reset(&ad0);
  AD9850_reset(&ad90);

  CD4053_init(&select_cur_16or32elec);
  CD4052_init(&select_cur_odd_and_even_16);
  CD4052_init(&select_cur_odd_and_even_32);
  CD4052_init(&select_volt_odd_and_even_16);
  CD4052_init(&select_volt_odd_and_even_32);
  CD4053_init(&select_volt_16or32elec);
  CD4053_init(&select_cur_16or32elec);
  CD4053_setX(&select_cur_16or32elec,1);
  CD4053_setY(&select_cur_16or32elec,1);

  AD9850_send(&ad0,    FREQUENCY_SINE,  0); 
  AD9850_send(&ad90,   FREQUENCY_SINE,  8); 
  AD9850_send(&ad0,    FREQUENCY_SINE,  0); 
  AD9850_send(&ad90,   FREQUENCY_SINE,  8); 
  AD9850_send(&ad0,    FREQUENCY_SINE,  0); 
  AD9850_send(&ad90,   FREQUENCY_SINE,  8); 
  delay(1000);
//   scanner32_skip4(1,0,0);
}
int mode_scan = 0;
int modeExcMeas = 0;
char buffer[50];
int idx = 0;
int a = 0, b = 0;
int flag ;
void loop() {
    
    while (debug.available() ) {
        char c = debug.read();
        if (c == '\n' || c == '\r') {
            buffer[idx] = '\0';
            //debug.print("CMD = ");
            //debug.println(buffer);
            if(strcmp(buffer, "ref") == 0) {
                mode = GET_REFERENCE;
            }
            if (strcmp(buffer, "32") == 0) {
                debug.println("================== Scan 32 ===============================");
                debug.flush();
                mode = MODE_SCAN_32;
            }
            else if (strcmp(buffer, "l") == 0) {
                debug.flush();
                mode = MODE_SCAN_16_EVEN_ODD;
            }
            else if (strcmp(buffer, "8") == 0) {
                debug.println("================== Scan 8 ===============================");
                debug.flush();
                mode = MODE_SCAN_8;
            }            
            else if (strcmp(buffer, "debug8") == 0) {
                debug.println("================== Debug 8 ===============================");
                debug.flush();
                mode = MODE_DEBUG_8;
            }
            else if (strcmp(buffer, "debug16") == 0) {
                debug.println("================== Debug 16 ===============================");
                debug.flush();
                mode = MODE_DEBUG_16;
            }
            else if (strcmp(buffer, "16evenodd") == 0) {
                debug.println();
                debug.flush();
                mode = MODE_SCAN_16_EVEN_ODD;
            }
            else if (strcmp(buffer, "16evenodd8") == 0) {
                debug.println("================ Scan 16 even odd 8 ========================");
                debug.flush();
                mode = MODE_SCAN_16_EVEN_ODD_8;
            }
            else if (strcmp(buffer, "16to32evenodd") == 0) {
                debug.println("================ Scan 16 to 32 even odd ========================");
                debug.flush();
                mode = MODE_SCAN_16to32_EVEN_ODD;
            }
            else if (strcmp(buffer, "16eveneven") == 0) {
                debug.println("================ Scan 16 even even =======================");
                debug.flush();
                mode = MODE_SCAN_16_EVEN_EVEN;
            }
            else if (strcmp(buffer, "stop") == 0) {
                debug.println("================ Stop scan ===============================");
                debug.flush();
                mode = MODE_IDLE;
            }
            else if (strcmp(buffer, "32skip4") == 0) {
                debug.println("================ Scan 32 skip 4 ===============================");
                debug.flush();
                mode = MODE_SCAN_32_SKIP_4;
            }else if (strcmp(buffer, "debug32_4") == 0) {
                debug.println("================ Scan 32 skip 4 ===============================");
                debug.flush();
                mode = MODE_DEBUG_32_SKIP_4;
            }
            else if (strcmp(buffer, "16skip4") == 0) {
                debug.println("================ Scan 16 skip 4 ===============================");
                mode = MODE_SCAN_16_SKIP_4;
            }else if (strcmp(buffer, "debug16skip4") == 0) {
                debug.println("================ Debug 16 skip 4 ===============================");
                debug.flush();
                mode = MODE_DEBUG_16_SKIP_4;
            }else if (strcmp(buffer, "16skip6") == 0) {
                debug.println("================ Scan 16 skip 6 ===============================");
                debug.flush();
                mode = MODE_SCAN_16_SKIP_6;
            }else if (strcmp(buffer, "debug16skip6") == 0) {
                debug.println("================ Debug 16 skip 6 ===============================");
                debug.flush();
                mode = MODE_DEBUG_16_SKIP_6;
            }else if (strcmp(buffer, "L") == 0){
                next = 1;
                flag = 2;
            }else if (strcmp(buffer, "3d") == 0) {
                // debug.println("================ 3D ===============================");
                mode = MODE_3D;
            }else if (strcmp(buffer, "debug3d") == 0) {
                debug.println("================DEBUG 3D ===============================");
                mode = MODE_DEBUG_3D;
            }
            else {
                // int ta, tb;
                // if (sscanf(buffer, "%d %d", &ta, &tb) == 2) {
                //     a = ta;
                //     b = tb;
                //     debug.print("Parsed numbers: a = ");
                //     debug.print(a);
                //     debug.print(", b = ");
                //     debug.println(b);
                //     flag=1;
                // }
                // else {
                //     //debug.println("Unknown command!");
                //     int ok = 39;
                // }
                long frequency = atol(buffer);  
                if(frequency > 0){
                    AD9850_send(&ad0,    frequency,  0); 
                    AD9850_send(&ad90,   frequency,  8); 
                    debug.print("Set frequency: ");
                    debug.println(frequency);
                }
            }
            idx = 0;   // reset buffer
        }
        else {
            if (idx < sizeof(buffer) - 1) {
                buffer[idx++] = c;
            }
        }
    }
    if(mode == GET_REFERENCE){
        scanner16Electrode();
        mode = MODE_IDLE;
    }else if(mode == MODE_SCAN_16_EVEN_ODD){
        scanner16Electrode();
        mode = MODE_IDLE;
    }
    // if(flag == 1){
    //     if(mode == MODE_SCAN_32){
    //         scanner32Electrode();
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_SCAN_8){
    //         scanner8Electrode();
    //         //debug.println("=====================================");
    //     }        
    //     else if(mode == MODE_DEBUG_8){
    //         debug__8(a, b);
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_DEBUG_16){
    //         debug__16(a, b);
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_SCAN_16_EVEN_ODD){
    //         scanner16Electrode();
    //         //debug.println("=====================================");
    //     }else if(mode == MODE_SCAN_16_EVEN_ODD_8){
    //         scanner16Electrode_8();
    //         //debug.println("=====================================");
    //     }else if(mode == MODE_SCAN_16_EVEN_EVEN){
    //         scan_16_even_even(1, a, b);
    //        // debug.println("=====================================");
    //     }else if(mode == MODE_SCAN_32_SKIP_4){
    //         for(int i = 0; i < 32; i++){
    //             for(int j = 0; j < 32; j++){
    //                 scanner32_skip4(0,i,j);
    //             }
    //             debug.println(" ");
    //         }
    //         //debug.println("=====================================");
    //     }else if(mode == MODE_DEBUG_32_SKIP_4){
    //         scanner32_skip4(0,a,b);

    //         //.println("=====================================");
    //     }else if(mode == MODE_SCAN_16_SKIP_4){
    //         scan16_skip4(1,0,0);
    //         //debug.println("=====================================");
    //     }else if(mode == MODE_DEBUG_16_SKIP_4){
    //         scan16_skip4(0,a,b);
    //         //debug.println("=====================================");
    //     }else if(mode == MODE_DEBUG_16_SKIP_6){
    //         scan16_skip6(0,a,b);
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_SCAN_16_SKIP_6){
    //         scan16_skip6(1,0,0);
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_SCAN_16to32_EVEN_ODD){
    //         scanner16to32Electrode();
    //         //debug.println("=====================================");
    //     }
    //     else if(mode == MODE_3D){
    //         // debug.println("==========================================================================");
    //         scanner32Electrode_3D(1, 0, 0);
    //         // debug.println("==========================================================================");
    //         mode = MODE_IDLE;
    //     }else if(mode == MODE_DEBUG_3D){

    //         scanner32Electrode_3D(0, a, b);

    //         //debug.println("=====================================");
    //     }
    //     flag = 0;
    // }
    // else if(flag == 2){
    //     if(mode == MODE_SCAN_16_EVEN_ODD){
    //         scanner16Electrode();
    //     }
    //     debug.println();
    // }
}


// 2.35 0.71 0.42 0.21 0.19 0.10 0.08 0.25 0.04 0.17 0.41 0.57 1.80  
// 2.36 0.94 0.40 0.25 0.15 0.10 0.21 0.06 0.14 0.28 0.33 0.79 2.07  
// 3.01 0.80 0.37 0.22 0.15 0.12 0.10 0.11 0.14 0.19 0.30 0.59 1.95  
// 2.18 0.71 0.36 0.22 0.08 0.14 0.10 0.06 0.12 0.11 0.27 0.66 2.45  
// 2.66 0.85 0.40 0.23 0.14 0.12 0.13 0.12 0.16 0.21 0.34 0.91 3.17  
// 2.53 0.86 0.35 0.22 0.15 0.09 0.11 0.09 0.14 0.22 0.43 0.86 2.21  
// 2.56 0.80 0.33 0.20 0.14 0.12 0.11 0.12 0.14 0.23 0.41 0.74 2.70  
// 2.42 0.71 0.37 0.20 0.15 0.12 0.13 0.13 0.18 0.24 0.35 0.92 2.56  
// 2.06 0.78 0.43 0.21 0.20 0.12 0.05 0.06 0.19 0.23 0.44 0.86 2.56  
// 2.54 0.77 0.40 0.14 0.16 0.23 0.27 0.10 0.10 0.21 0.36 0.75 2.37  
// 2.81 0.79 0.46 0.19 0.02 0.00 0.14 0.14 0.18 0.21 0.37 0.68 2.20  
// 2.31 0.78 0.30 0.18 0.18 0.11 0.09 0.12 0.14 0.20 0.36 0.80 2.38  
// 2.19 0.60 0.32 0.28 0.13 0.09 0.11 0.11 0.14 0.22 0.43 0.82 2.75  
// 1.83 0.58 0.41 0.19 0.12 0.12 0.11 0.12 0.17 0.25 0.38 0.85 2.47  
// 1.72 0.87 0.34 0.17 0.17 0.14 0.11 0.16 0.21 0.21 0.47 0.89 2.37  
// 2.52 0.75 0.33 0.24 0.17 0.12 0.14 0.16 0.15 0.24 0.34 0.67 1.95