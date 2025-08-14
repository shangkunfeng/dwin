//func_handler.c
#include "func_handler.h"
#include "login.h"



bit is_btn_scan = 0;//是否要进行按钮点击扫描

idata u16 one_sec = 0;

bit FlagInitFinsh =0;
u16  xdata  mydata = 0;
u8  xdata Flag_1s=0;


//定时器调用
void btn_click_tick(void)
{
	#define BTN_SCAN_PERIOD		25   //按钮点击事件的扫描周期,单位ms
	static idata u8 tick = 0;
	tick++;
  if(tick==BTN_SCAN_PERIOD)
	{
		tick = 0;
		is_btn_scan = 1;//产生一个按钮点击扫描信号
		if(one_sec <=40)
		{
			one_sec++;
		}else if(one_sec >40)
	  {
			one_sec = 0;
			mydata++;
			if(mydata>100)
			{
				mydata = 0;
			}
			Flag_1s = 1;
		}
	}
}

// 变量初始化
void MyInit(void)
{
	FlagInitFinsh = 0;
	mydata = 0;
  Flag_1s = 0;
	FlagInitFinsh = 0;
}

//测试函数  显示定时器计数值，1S更新一次
void myfun1(void)
{
	if(Flag_1s == 1)
	{

		 Write_Dgusii_Vp_byChar(0x1600,(u8*)&mydata,4);//把count计数器的值更新到界面上
		 login_delay();
		 Flag_1s =0;
	
	}
}




//按键扫描
/**
 * @brief 按键扫描
 * !!!按键扫描函数,需要定时器定时调用
 * TODO: 按键扫描在主函数调用浪费CPU资源 使用定时器周期性扫描
 * @param void
 * @return void
 * 
 */
void btn_click_handler(u16 *value)
{
	#define  BTN_ADDRESS		0xf080
	u16 btnValue;
	u8 i = 0;
	
	if(is_btn_scan==0)//是否有扫描信号,没有的话就啥也不做,直接返回
		return;
	is_btn_scan = 0;//清除
	Read_Dgusii_Vp(BTN_ADDRESS,(u8*)&btnValue,1);
	*value = btnValue;
}

//void page_change(u16 Page);
void login_delay(void)
{
	u16 page1 = 1;
	if((mydata>3)&&(FlagInitFinsh!=1))
	{
		FlagInitFinsh =1;
	  Write_Dgus(0x85,page1); 
    Write_Dgus(0x84,0x5A01); 
	
	}

}	


