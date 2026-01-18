#include "stm32f1xx_hal.h"



void ftoa(float val,char* buf,uint8_t buf_len){
    uint8_t j=0;
    if(val < 0){
        buf[j++] ='-';
        val = -val;
    }
    uint16_t int_part =(int)val;
    float float_part = val - int_part;
    char temp[buf_len];
    uint8_t i=0;
    if(int_part == 0){
        buf[j++] = '0';
    }else{
        while(int_part != 0){
            temp[i++] = (int_part %10) + '0';
            int_part /=10;
        }
    }
    while(i > 0 && j < buf_len - 2) buf[j++] = temp[--i];
    buf[j++] = '.';
    while(j < buf_len - 1){
        float_part *=10;
        buf[j++] = (int)float_part  + '0';
        float_part -= (int)float_part;
    }
    buf[j] = '\0';
}


void itoa(int val,char* buf, uint8_t buf_len){
    uint8_t j=0;
    if(val < 0){
        buf[j++] ='-';
        val = -val;
    }
    char temp[buf_len];
    uint8_t i=0;
    if(val == 0){
        buf[j++] = '0';
    }else{
        while(val != 0){
            temp[i++] = (val % 10) + '0';
            val /= 10;
        }
    }
    while(i > 0 && j < buf_len - 1) buf[j++] = temp[--i];
    buf[j] = '\0';
}

int power(int base, uint8_t exp) {
    int res = 1;
    while (exp > 0) {
        if (exp % 2 == 1) res *= base;
        base *= base;
        exp /= 2;
    }
    return res;
}


float power_float(float base, int exp) {
    float res = 1.0f;
    int e = exp;
    if (e < 0) e = -e; // 取指数绝对值
    
    while (e > 0) {
        if (e % 2 == 1) res *= base;
        base *= base;
        e /= 2;
    }
    
    if (exp < 0) return 1.0f / res;
    return res;
}


