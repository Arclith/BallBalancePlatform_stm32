#include "max7219.h"
#include "ledmat.h"

/*各种符号对应max7219data寄存器数组*/
const uint8_t ledmat_sign[5][8] = {
    // + 号
    {0x18,0x18,0x18,0xFF,0xFF,0x18,0x18,0x18},
    // - 号
    {0x00,0x00,0x00,0xFF,0xFF,0x00,0x00,0x00},
    // × 号
    {0x81,0x42,0x24,0x18,0x18,0x24,0x42,0x81},
    // ÷ 号
    {0x00,0x00,0x18,0xFF,0xFF,0x18,0x00,0x00},
    // = 号
    {0x00,0x00,0xFF,0x00,0x00,0xFF,0x00,0x00}
};

/*点阵屏初始化函数*/
void ledmat_init(ledmat_struct_t *ledmat){
    max7219_init(ledmat);

    // 先关闭显示
    max7219_write(ledmat, 0x0C, 0x00);

    // 初始化寄存器
    max7219_write(ledmat, 0x09, 0x00); // 不译码
    max7219_write(ledmat, 0x0A, 0x01); // 中等亮度
    max7219_write(ledmat, 0x0B, 0x07); // 扫描全部 8 位

    // 打开显示
    max7219_write(ledmat, 0x0C, 0x01);

    // 关闭显示测试
    max7219_write(ledmat, 0x0F, 0x00);
    lemmat_chear(ledmat);
}

/*点阵屏清除函数*/
void lemmat_chear(ledmat_struct_t *ledmat){
    for (uint8_t i = 1; i <= 8; i++)
        max7219_write(ledmat, i, 0x00); 
}

/*点阵屏显示符号函数*/
void ledmat_showSign(ledmat_struct_t *ledmat, const uint8_t *ledmat_sign) {
    lemmat_chear(ledmat);
    for (uint8_t i = 0; i < 8; i++)
        max7219_write(ledmat, i + 1, ledmat_sign[i]);
}

