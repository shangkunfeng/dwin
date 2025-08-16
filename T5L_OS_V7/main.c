/******************************************************************************

                  版权所有 (C), 2019, 北京迪文科技有限公司

 ******************************************************************************
  文 件 名   : main.c
  版 本 号   : V2.0
  作    者   : LiuYanZhou
  生成日期   : 2019年10月6日
  功能描述   : 主函数，参数初始化，主循环中主要功能函数入口。
  修改历史   :
  1.日    期   : 
    作    者   : 
    修改内容   : 
******************************************************************************/

#include "t5los8051.h"
#include "sys.h"
#include "stdlib.h"
#include "uart.h"
#include  "led.h"
#include "save_data_dgus.h"
#include  "i2c.h"
#include "func_handler.h"
#include "login.h"
#include <stdio.h>
#include <string.h>

#define Dgus_Send_Page_Time_Set 0x7000
u16 Send_Page_Time_Count = 0, Pop_Time_Count = 0xFFFF;

extern void (*(funcPtr[17]))();
int i = 0;
xdata u16 btnValue;
volatile SHAREDMEMORY_t xdata shared_memory _at_ 0x4000;

void main(){
	
	INIT_CPU();  //系统初始化
	PORT_Init(); //IO口初始化
		
	T0_Init();//定时器0初始化
	//T1_Init();
	T2_Init();//定时器2初始化
	WDT_ON();		//打开开门狗	喂狗在定时器T2中	 
	Uart2_Init(115200);// 串口2初始化
	Uart4_Init(115200); //串口4初始化 
  	ws2812_writ_byte(8);	//LED初始化
	data_save_init();//数据改变自动保存初始化
	Uart2_Tx_write2buff(0x78);	//测试
	Write_Dgus(0x0084,0x01);

	// 用户初始化
	user_params_load();
	
	//test begin
//	MyInit();
	
	//test end
	
	//Write_Dgusii_Vp_byChar(0x1600,(u8*)&mydata,4);//把count计数器的值更新到界面上
	
	while(1){
		// test
		// myfun1();    //显示定时器计数  
		btn_click_handler(&btnValue);   //按键扫描
		if(btnValue){
		    funcPtr[btnValue - 1]();		//按键处理
		}

		Uart2_Handle_Frame();//串口2处理
		Uart4_Handle_Frame();//串口4处理
    	Read_0xF00();//数据自动上传
		data_change_sava();//数据改变自动保存
		Clock();
	}
}