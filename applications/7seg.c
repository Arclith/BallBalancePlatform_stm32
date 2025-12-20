#include "7seg.h"
#include "stm32_hal_legacy.h"
#include <ctype.h>
#include <string.h>
#include "max7219.h"


void seg7_init(seg7_struct_t *seg7){
    max7219_init(seg7);

    // 先关闭显示
    max7219_write(seg7, 0x0C, 0x00);

    // 初始化寄存器
    max7219_write(seg7, 0x09, 0xFF); // BCD 译码模式
    max7219_write(seg7, 0x0A, 0x07); // 中等亮度
    max7219_write(seg7, 0x0B, 0x07); // 扫描全部 8 位

    // 打开显示
    max7219_write(seg7, 0x0C, 0x01);

    // 关闭显示测试
    max7219_write(seg7, 0x0F, 0x00);
}


void seg7_chear(seg7_struct_t *seg7){
    for (uint8_t i = 1; i <= 8; i++)
        max7219_write(seg7, i, 0x0F); 
}


void seg7_showStrNumber(seg7_struct_t *seg7,uint8_t *str){
    uint8_t len=strlen((const char*)str);
    uint8_t j=1;
    uint8_t flag=0,flagt=0;//小数点标志量,传入小数点后置为1
    seg7_chear(seg7);//清除残留
    for(int8_t i=len-1;i>=0;i--){
        if(str[i]=='.'){
            flagt=1;//小数点结合位标志量
            flag=1;//小数点标志量
        }
        if(isdigit(str[i])){
            if(flagt==1){
                max7219_write(seg7,j-flag,(str[i]-'0')|0x80);
                flagt=0;
            }
            else max7219_write(seg7,j-flag,str[i]-'0');
        }
        if(str[i]=='-')
            max7219_write(seg7, j-flag,0x0A);
    j++;
    }
}

void seg7_addNumber(seg7_struct_t *seg7,uint8_t number);