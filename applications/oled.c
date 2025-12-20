#include "stm32f1xx_hal.h"
#include "oled_data.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_i2c.h"
#include "string.h"
#include "ring_buff.h"
#include "oled.h"
#include "peripheral_init.h"

void oled_send_command(uint8_t command);
void oled_clear(void);


rb_t rb_oled;
uint8_t oled_buf[RB_OLED_SIZE];

void rb_oled_handler(rb_t *rb){
    if(rb->read == rb->write){
        rb->isfree=1;
        return;
    }else{
        rb->isfree=0;
        uint8_t len;
        frame_head_t frame_head;
        static uint8_t temp_buf[OLED_READ_BUFF_SIZE];
        if(rb_read(rb,temp_buf,OLED_READ_BUFF_SIZE,&frame_head) == 0){
            rt_kprintf("oled rb read error\n");
            return;
        }
        if(frame_head.mode == IT) HAL_I2C_Master_Transmit_IT(&my_hi2c1.hi2c, 0x78, temp_buf, frame_head.data_len);
        if(frame_head.mode == DMA) HAL_I2C_Master_Transmit_DMA(&my_hi2c1.hi2c, 0x78, temp_buf, frame_head.data_len);
    }
}

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c){
    rb_ITcallback(&rb_oled);
}

void oled_init(){

    i2c_init(&my_hi2c1);
    rb_init(&rb_oled,oled_buf,RB_OLED_SIZE,rb_oled_handler);


    //初始化显示设置
    oled_send_command(0xAE); // 关显示
    oled_send_command(0x20); oled_send_command(0x10); // 页寻址
    oled_send_command(0xB0); // 起始页
    oled_send_command(0xC8); // 扫描方向
    oled_send_command(0x00); oled_send_command(0x10); // 列地址
    oled_send_command(0x40); // 起始行
    oled_send_command(0x81); oled_send_command(0x7F); // 对比度
    oled_send_command(0xA1); // 段重映射
    oled_send_command(0xA6); // 正常显示
    oled_send_command(0xA8); oled_send_command(0x3F); // 1/64占空比
    oled_send_command(0x8D); oled_send_command(0x14); // 打开充电泵
    oled_send_command(0xAF); // 开显示
    oled_clear();

}

void oled_send_command(uint8_t command){
    frame_head_t frame_head = {
        .data_len = 2,
        .mode = IT,
    };
    while(rb_write(&rb_oled,&frame_head,(uint8_t[]){ 0x00, command }) == -1){
        rt_kprintf(" rb command full\n");
    };
}

void oled_write( const uint8_t *str){
    uint8_t len=strlen((const char*)str);
    uint8_t data[121];//最大发送20个字符
    frame_head_t frame_head = {
        .data_len = 6*len+1,
        .mode = IT,
    };
    data[0]=0x40;
    for(int8_t i=0;i<len;i++){
        for(int8_t j=0;j<6;j++){
            data[6*i+j+1]=OLED_F6x8[str[i]-' '][j];
        }
    }
    while(rb_write(&rb_oled,&frame_head,data) == -1){
        rt_kprintf(" rb data full\n");
    };
}

void oled_set_cursor(uint8_t row,uint8_t col){
    uint8_t col_location=col*6-6;
    uint8_t row_location=row-1+0xB0;
    oled_send_command((col_location>>4)+0x10);
    oled_send_command(col_location%16);
    oled_send_command(row_location);
}

void oled_write_at(uint8_t row,uint8_t col,const uint8_t *str){
    oled_set_cursor(row,col);
    oled_write(str);
}

void oled_clear(void){
    frame_head_t frame_head = {
        .data_len = 129,
        .repeat = 1,
    };
    uint8_t data[129]; 
    data[0] = 0x40;    
    for(uint8_t i=1; i<129; i++) data[i] = 0x00;

    for(uint8_t page=0; page<8; page++){
        oled_send_command(0xB0 | page); 
        oled_send_command(0x00);        
        oled_send_command(0x10);      
        while(rb_write(&rb_oled,&frame_head,data) == -1){
           // rt_kprintf(" rb clear full\n");
        }
    }
}
