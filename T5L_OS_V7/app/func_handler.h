//func_handler.h
#ifndef __FUNC_HANDLER_H
#define __FUNC_HANDLER_H
#include "t5los8051.h"
#include "sys.h"
#include "stdlib.h"
#include "uart.h"
#include  "led.h"
#include "save_data_dgus.h"
#include  "i2c.h"
#include  "Function_H.h"


extern bit FlagInitFinsh;
extern bit is_btn_scan;
extern idata u16 one_sec;
extern u8  xdata Flag_1s;
extern u16  xdata  mydata;

void btn_click_tick(void);
void MyInit(void);
void myfun1(void);
void btn_click_handler(u16 *value);
//ÑÓÊ±µÇÂ¼
void login_delay(void);   




#endif

