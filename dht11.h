#ifndef DHT11_H
#define DHT11_H

#include "main.h"
#include <stdint.h>

/* DHT11 数据脚：PA1（带底板模块一般已带上拉；裸传感器需 4.7k~10k 上拉到 3.3V） */
#define DHT11_PORT GPIOA
#define DHT11_PIN  GPIO_PIN_1

typedef struct {
    uint8_t humidity_int;
    uint8_t humidity_dec;
    uint8_t temperature_int;
    uint8_t temperature_dec;
} DHT11_Data;

/* 返回 0 成功，非 0 失败（超时/校验错）。两次调用间隔 >= 1s。 */
int DHT11_Read(DHT11_Data *out);

#endif
