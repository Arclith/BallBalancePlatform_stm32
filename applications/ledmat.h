#ifndef __ledmat_H__
#define __ledmat_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include "max7219.h"

extern const uint8_t ledmat_sign[5][8];


typedef max7219_struct_t ledmat_struct_t;

void ledmat_init(ledmat_struct_t *ledmat);
void lemmat_chear(ledmat_struct_t *ledmat);
void ledmat_showSign(ledmat_struct_t *ledmat, const uint8_t *sign);



#ifdef __cplusplus
}
#endif

#endif /* __ledmat_H__ */

