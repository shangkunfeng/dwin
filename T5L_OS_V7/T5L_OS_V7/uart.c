/******************************************************************************

         版权所有 (C), 2019, 北京迪文科技有限公司

 ******************************************************************************
	文 件 名  : uart.c
	版 本 号  : V2.0
	作  者  	: LYN
	生成日期  : 2021年6月29日
	功能描述  : 串口函数
	修改历史  :
	1.日  期  : 
		作  者  : 
		修改内容  : 
******************************************************************************/

#include "Uart.h"

/********************************/

//u8 Uart2_Rx_Buffer[Uart2_Rx_Lenth];	//接收缓冲
//u8 Uart2_Tx_Buffer[Uart2_Tx_Lenth];	//发送缓冲

struct Uartx_Define Uart2;
struct Uartx_Frame_Data Uart2_Frame;
struct Uartx_Define Uart4;
struct Uartx_Frame_Data Uart4_Frame;

/*****************************************************************************
	函 数 名 : void Uart2_Init(u32 baud_rate)
	功能描述 : 串口2初始化
	输入参数 :	baud_rate 波特率
	输出参数 : 
	修改历史 :
	1.日  期  : 2021年9月30日
		作  者  : LYN
		修  改  : cuijia
 *****************************************************************************/
void Uart2_Init(u32 baud_rate){
	u16 i;

	Uart2.id = 2;
	Uart2.Tx_Read = 0;
	Uart2.Tx_Write = 0;
	Uart2.Tx_Busy = 0;
	Uart2.Rx_Read = 0;
	Uart2.Rx_Write = 0;
	Uart2.Rx_Busy = 0;
	Uart2.Rx_Flag = Uart_Rev_Pre;
	
	for(i = 0; i < Uart2_Tx_Lenth; i++) Uart2.Tx_Buffer[i] = 0;
	for(i = 0; i < Uart2_Rx_Lenth; i++) Uart2.Rx_Buffer[i] = 0;
  i=1024-FOSC/64/baud_rate;
	MUX_SEL |= 0x40;	//引出uart2
	P0MDOUT &= 0xCF;	//P0 0001 0000
	P0MDOUT |= 0x10;
	ADCON = 0x80;			//UART2 8N1 115200
	SCON0 = 0x50;
	SREL0H = (u8)(i>>8);		//波特率 = FCLK/64*(1024-SREL)
	SREL0L = (u8)i;    // S_2/115200=224=0X03E4 1024-206438400/(64*115200)=0X03E4
  
	ES0 = 1;
}
/*****************************************************************************
	函 数 名 : void Uart4_Init(u32 baud_rate)
	功能描述 : 串口4初始化
	输入参数 :	baud_rate 波特率
	输出参数 : 
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修  改  : cuijia
 *****************************************************************************/
void Uart4_Init(u32 baud_rate){
	u16 i;

	Uart4.id = 2;
	Uart4.Tx_Read = 0;
	Uart4.Tx_Write = 0;
	Uart4.Tx_Busy = 0;
	Uart4.Rx_Read = 0;
	Uart4.Rx_Write = 0;
	Uart4.Rx_Busy = 0;
	Uart4.Rx_Flag = Uart_Rev_Pre;
	
	for(i = 0; i < Uart4_Tx_Lenth; i++) Uart4.Tx_Buffer[i] = 0;
	for(i = 0; i < Uart4_Rx_Lenth; i++) Uart4.Rx_Buffer[i] = 0;
	P0MDOUT |=0x03;
  i=FOSC/8/baud_rate;
	SCON2T= 0x80	;//发送使能和模式设置
	SCON2R= 0x80;//接受使能和模式设置 
	ES2R = 1;//中断接受使能
  ES2T = 1;//中断发送使能
	BODE2_DIV_H = (u8)(i>>8);		//波特率 = CPU 主频/(8*波特率) 
	BODE2_DIV_L = (u8)i;    // 
  
}
/*****************************************************************************
	函 数 名 : void Uart2_RX_ISR_PC(void) interrupt 13
	功能描述 : 串口2中断接收函数
	输入参数 :	
	输出参数 : 
	修改历史 :
	1.日  期  : 2021年6月29日
		作  者  : LYN
		修  改  : 创建
 *****************************************************************************/
void Uart2_TX_RX_ISR_PC(void) interrupt 4
{
	u8 res = 0;
	EA = 0;
	if(RI0 == 1){
		RI0 = 0;
		if(!Uart2.Rx_Busy){
			Uart2.Rx_Buffer[Uart2.Rx_Write] = SBUF0;
			Uart2.Rx_Write++;
			Uart2.Rx_Write %= Uart2_Rx_Lenth;
			if(Uart2.Rx_Write == Uart2.Rx_Read)
				Uart2.Rx_Busy = 1;
		}
	}else if(TI0 == 1){
		TI0 = 0;
		if(Uart2.Tx_Read != Uart2.Tx_Write){
			SBUF0 = Uart2.Tx_Buffer[Uart2.Tx_Read];
			Uart2.Tx_Read++;
			Uart2.Tx_Read %= Uart2_Tx_Lenth;
		}else{
			Uart2.Tx_Busy = 0;
		}
	}
	EA = 1;
}
/*****************************************************************************
	函 数 名 : void Uart4_RX_ISR_PC(void) interrupt 11
	功能描述 : 串口 4中断接收函数
	输入参数 :	
	输出参数 : 
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修  改  : 创建
 *****************************************************************************/
void Uart4_RX_ISR_PC(void) interrupt 11
{
	u8 res = 0;
	EA = 0;
    SCON2R&=0xFE;
		if(!Uart4.Rx_Busy){
			Uart4.Rx_Buffer[Uart4.Rx_Write] = SBUF2_RX;
			Uart4.Rx_Write++;
			Uart4.Rx_Write %= Uart4_Rx_Lenth;
			if(Uart4.Rx_Write == Uart4.Rx_Read)
				Uart4.Rx_Busy = 1;
		}
	
	EA = 1;
}

/*****************************************************************************
	函 数 名 : void Uart4_TX_ISR_PC(void) interrupt 10
	功能描述 : 串口 4中断发送函数
	输入参数 :	
	输出参数 : 
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修  改  : cuijia
 *****************************************************************************/
void Uart4_TX_ISR_PC(void) interrupt 10
{
	u8 res = 0;
	EA = 0;
		SCON2T&=0xFE ; 
		if(Uart4.Tx_Read != Uart4.Tx_Write){
			SBUF2_TX = Uart4.Tx_Buffer[Uart4.Tx_Read];
			Uart4.Tx_Read++;
			Uart4.Tx_Read %= Uart4_Tx_Lenth;
		}else{
			Uart4.Tx_Busy = 0;
		}
	
	EA = 1;
}

/*****************************************************************************
	函 数 名 : void Uart2_Tx_write2buff(u8 dat)
	功能描述 : 装载串口2发送缓冲
	输入参数 :	dat:预发送的数据
	输出参数 :
	修改历史 :
	1.日  期  : 2020年6月29日
		作  者  : LYN
		修改内容  : 创建
 *****************************************************************************/
void Uart2_Tx_write2buff(u8 dat){
	Uart2.Tx_Buffer[Uart2.Tx_Write] = dat;					//装发送缓冲

	if(Uart2.Tx_Read > Uart2.Tx_Write){							//缓冲队列写指针回头，读指针在前
		while((Uart2.Tx_Write) + 1 == Uart2.Tx_Read);	//若缓冲区满，等待读指针前进
	}

	++Uart2.Tx_Write;													//写指针前进
	if(Uart2.Tx_Write >= Uart2_Tx_Lenth){			//写指针即将回头
		while(Uart2.Tx_Read == 0);							//若读指针在头，等待读指针前进
		Uart2.Tx_Write = 0;											//写指针回头
	}

	if(Uart2.Tx_Busy == 0){				//空闲
		Uart2.Tx_Busy = 1;					//标志忙
		TI0 = 1;										//触发发送中断
	}
}
#if 0
/********************************************************************************************
名称：uart2_sendstr(u8* Str,Len)
功能：串口2发送字符串
****/
void uart2_sendstr(u8* Str,Len)
{
    u8 i=0;
	 for(i=0;i<Len;i++)
	{
	    Uart2_Tx_write2buff(*Str++);
	}
}
#endif
/*****************************************************************************
	函 数 名 : void Uart4_Tx_write4buff(u8 dat)
	功能描述 : 装载串口4发送缓冲
	输入参数 :	dat:预发送的数据
	输出参数 :
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修改内容  : 创建
 *****************************************************************************/
void Uart4_Tx_write4buff(u8 dat){
	Uart4.Tx_Buffer[Uart4.Tx_Write] = dat;					//装发送缓冲

	if(Uart4.Tx_Read > Uart4.Tx_Write){							//缓冲队列写指针回头，读指针在前
		while((Uart4.Tx_Write) + 1 == Uart4.Tx_Read);	//若缓冲区满，等待读指针前进
	}

	++Uart4.Tx_Write;													//写指针前进
	if(Uart4.Tx_Write >= Uart4_Tx_Lenth){			//写指针即将回头
		while(Uart4.Tx_Read == 0);							//若读指针在头，等待读指针前进
		Uart4.Tx_Write = 0;											//写指针回头
	}

	if(Uart4.Tx_Busy == 0){				//空闲
		Uart4.Tx_Busy = 1;					//标志忙
		SCON2T|=0x1 ; 										//触发发送中断
	}
}
/*****************************************************************************
	函 数 名 : void Uart2_Handle_Frame(void)
	功能描述 : 串口2数据处理
	输入参数 :
	输出参数 :
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修  改  : cuijia
 *****************************************************************************/
void Uart2_Handle_Frame(void) {
	u8 Temp_Buf_u8[Uartx_Frame_Data_Lenth], c;
	u16 i=0,Crc=0;

	while(Uart2.Rx_Busy || (Uart2.Rx_Write - Uart2.Rx_Read + Uart2_Rx_Lenth) % Uart2_Rx_Lenth){
		EA = 0;
		c = Uart2.Rx_Buffer[Uart2.Rx_Read++];			//读取数据
		Uart2.Rx_Read %= Uart2_Rx_Lenth;
		Uart2.Rx_Busy = 0;
		EA = 1;
		if(Uart2.Rx_Flag == Uart_Rev_Pre){						//开始接收帧数据
			Uart2_Frame.dataLen = 0;
			Uart2_Frame.dataCode = 0x00;
			Uart2_Frame.varAddr = 0x0000;
			Uart2_Frame.varIndex = 0;
			if(c == 0x5A) Uart2.Rx_Flag = Uart_Rev_GetFH1;
		}else if(Uart2.Rx_Flag == Uart_Rev_GetFH1){		//已检测到帧头1
			if(c == 0xA5){
				Uart2.Rx_Flag = Uart_Rev_GetFH2;
			}else{
				Uart2.Rx_Flag = Uart_Rev_Pre;
			}
		}else if(Uart2.Rx_Flag == Uart_Rev_GetFH2){		//已检测到帧头2
			if(c < 3 || c > Uartx_Frame_Data_Lenth){
				Uart2.Rx_Flag = Uart_Rev_Pre;
			}else{
				Uart2_Frame.dataLen = c;
				Uart2.Rx_Flag = Uart_Rev_GetLen;
			}
		}else if(Uart2.Rx_Flag == Uart_Rev_GetLen){		//已检测到长度
			if(c != 0x82 && c != 0x83){
				if(c==0x80||c==0x81){
					Uart2_Frame.dataCode = c;
					Uart2.Rx_Flag=Uart_Rev_GetAddr2;
					Uart2_Frame.dataLen+=2;
				}else
				  Uart2.Rx_Flag = Uart_Rev_Pre;
			}else{
				Uart2_Frame.dataCode = c;
				Uart2.Rx_Flag = Uart_Rev_GetCode;
			}
		}else if(Uart2.Rx_Flag == Uart_Rev_GetCode){	//已检测到操作指令
			Uart2_Frame.varAddr = ((u16)c) << 8;
			Uart2.Rx_Flag = Uart_Rev_GetAddr1;
		}else if(Uart2.Rx_Flag == Uart_Rev_GetAddr1){	//已检测到变量地址高位
			Uart2_Frame.varAddr |= c;
			Uart2.Rx_Flag = Uart_Rev_GetAddr2;
		}else if(Uart2.Rx_Flag == Uart_Rev_GetAddr2){	//已检测到变量地址低位
			Uart2_Frame.varData[Uart2_Frame.varIndex++] = c;
			if(Uart2_Frame.varIndex == Uart2_Frame.dataLen - 3){
				Uart2.Rx_Flag = Uart_Rev_Done;
				break;
			}
		}
	}
	
	if(Uart2.Rx_Flag == Uart_Rev_Done){				//处理一帧数据
		Uart2.Rx_Flag = Uart_Rev_Pre;
		if(Uart2_Frame.dataCode == 0x82){				//写地址变量
			if(Uart2_Frame.varAddr==6) //c代码下载
			{
			   Uart2_Frame.varData[1]=0xA5;
			}			
			Write_Dgusii_Vp_byChar(
				Uart2_Frame.varAddr,//+0x1000
				Uart2_Frame.varData,
				Uart2_Frame.dataLen - 3
			);
			Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = 3;
			Temp_Buf_u8[3] = 0x82;
			Temp_Buf_u8[4] = 0x4F;
			Temp_Buf_u8[5] = 0x4B;
			for(i = 0; i < 6; i++){
				Uart2_Tx_write2buff(Temp_Buf_u8[i]);			
			}
		}else if(Uart2_Frame.dataCode == 0x83){	//读地址变量
			Read_Dgusii_Vp(
				Uart2_Frame.varAddr,//+0x1000
				(u8*) &Temp_Buf_u8[7],
				Uart2_Frame.varData[0]
			);
			Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = (Uart2_Frame.varData[0] << 1) + 4;
			Temp_Buf_u8[3] = 0x83;
			Temp_Buf_u8[4] = Uart2_Frame.varAddr >> 8;
			Temp_Buf_u8[5] = Uart2_Frame.varAddr & 0x00FF;
			Temp_Buf_u8[6] = Uart2_Frame.varData[0];
	
			
	
			for(i = 0; i < Temp_Buf_u8[2] + 3; i++){
				Uart2_Tx_write2buff(Temp_Buf_u8[i]);
			}
//			Crc=crc16table(Temp_Buf_u8+3,Temp_Buf_u8[2]);
//			Uart2_Tx_write2buff(Crc& 0x00FF);
//			Uart2_Tx_write2buff(Crc>> 8);			
		}else if(Uart2_Frame.dataCode == 0x80){//页面切换
			c=Uart2_Frame.varData[2];
//			Write_Dgus(0x1000,c);
//			Write_Dgus(0x0085,c);
//			Write_Dgus(0x0084,0x5A01);
//      Temp_Buf_u8[0] = 0x5A;
//			Temp_Buf_u8[1] = 0x01;
//			Temp_Buf_u8[2] = 0;
//			Temp_Buf_u8[3] = c;//Uart2_Frame.varData[2]
//			Write_Dgusii_Vp_byChar(
//				0x0084,//+0x1000
//				Temp_Buf_u8,
//				4	);
		}else if(Uart2_Frame.dataCode == 0x81){//读当前页面
			Read_Dgusii_Vp(
				0x0014,
				(u8*) &Temp_Buf_u8[6],
				2
			);

	  	Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = 5;
			Temp_Buf_u8[3] = 0x81;
			Temp_Buf_u8[4] = 3;
			Temp_Buf_u8[5] = 2;
			for(i = 0; i < 8; i++){
				Uart2_Tx_write2buff(Temp_Buf_u8[i]);
			}
//			Crc=crc16table(Temp_Buf_u8+3,Temp_Buf_u8[2]);
//			Uart2_Tx_write2buff(Crc& 0x00FF);
//			Uart2_Tx_write2buff(Crc>> 8);			
		}
	}
	
}

/*****************************************************************************
	函 数 名 : Read_0xF00()
	功能描述 : 串口2数据自动上传
	输入参数 :
	输出参数 :
	修改历史 :
	1.日  期  : 2021年10月13日
		作  者  : 
		修  改  : cuijia
 *****************************************************************************/

void Read_0xF00()
{	
	u16 i;
	u8 Temp_Buf_u8[100];
	
	Read_Dgusii_Vp(0x0F00,(u8*)&Temp_Buf_u8[3],2);
	if(Temp_Buf_u8[3] == 0x5A)
	{
		Temp_Buf_u8[3] = 0x00;
		Write_Dgusii_Vp_byChar(0x0F00,(u8*)&Temp_Buf_u8[3],2);

		Temp_Buf_u8[0] = 0x5A;
		Temp_Buf_u8[1] = 0xA5;
		Temp_Buf_u8[2] = (Temp_Buf_u8[6]<<1)+4;
		Temp_Buf_u8[3] = 0x83;
		//Temp_Buf_u8[4] 
		//Temp_Buf_u8[5]
		//Temp_Buf_u8[6] 
		Read_Dgusii_Vp(Temp_Buf_u8[4]<<8|Temp_Buf_u8[5],(u8*)&Temp_Buf_u8[7],Temp_Buf_u8[6]);
		for(i=0;i<Temp_Buf_u8[2]+3;i++)
		{
			Uart2_Tx_write2buff(Temp_Buf_u8[i]);
			Uart4_Tx_write4buff(Temp_Buf_u8[i]);
		}

	}
}
/*****************************************************************************
	函 数 名 : void Uart4_Handle_Frame(void)
	功能描述 : 串口4数据处理
	输入参数 :
	输出参数 :
	修改历史 :
	1.日  期  : 2022年3月9日
		作  者  : LYN
		修  改  : cuijia
 *****************************************************************************/
void Uart4_Handle_Frame(void) {
	u8 Temp_Buf_u8[Uartx_Frame_Data_Lenth], c;
	u16 i=0,Crc=0;

	while(Uart4.Rx_Busy || (Uart4.Rx_Write - Uart4.Rx_Read + Uart4_Rx_Lenth) % Uart4_Rx_Lenth){
		EA = 0;
		c = Uart4.Rx_Buffer[Uart4.Rx_Read++];			//读取数据
		Uart4.Rx_Read %= Uart4_Rx_Lenth;
		Uart4.Rx_Busy = 0;
		EA = 1;
		if(Uart4.Rx_Flag == Uart_Rev_Pre){						//开始接收帧数据
			Uart4_Frame.dataLen = 0;
			Uart4_Frame.dataCode = 0x00;
			Uart4_Frame.varAddr = 0x0000;
			Uart4_Frame.varIndex = 0;
			if(c == 0x5A) Uart4.Rx_Flag = Uart_Rev_GetFH1;
		}else if(Uart4.Rx_Flag == Uart_Rev_GetFH1){		//已检测到帧头1
			if(c == 0xA5){
				Uart4.Rx_Flag = Uart_Rev_GetFH2;
			}else{
				Uart4.Rx_Flag = Uart_Rev_Pre;
			}
		}else if(Uart4.Rx_Flag == Uart_Rev_GetFH2){		//已检测到帧头2
			if(c < 3 || c > Uartx_Frame_Data_Lenth){
				Uart4.Rx_Flag = Uart_Rev_Pre;
			}else{
				Uart4_Frame.dataLen = c;
				Uart4.Rx_Flag = Uart_Rev_GetLen;
			}
		}else if(Uart4.Rx_Flag == Uart_Rev_GetLen){		//已检测到长度
			if(c != 0x82 && c != 0x83){
				if(c==0x80||c==0x81){
					Uart4_Frame.dataCode = c;
					Uart4.Rx_Flag=Uart_Rev_GetAddr2;
					Uart4_Frame.dataLen+=2;
				}else
				  Uart4.Rx_Flag = Uart_Rev_Pre;
			}else{
				Uart4_Frame.dataCode = c;
				Uart4.Rx_Flag = Uart_Rev_GetCode;
			}
		}else if(Uart4.Rx_Flag == Uart_Rev_GetCode){	//已检测到操作指令
			Uart4_Frame.varAddr = ((u16)c) << 8;
			Uart4.Rx_Flag = Uart_Rev_GetAddr1;
		}else if(Uart4.Rx_Flag == Uart_Rev_GetAddr1){	//已检测到变量地址高位
			Uart4_Frame.varAddr |= c;
			Uart4.Rx_Flag = Uart_Rev_GetAddr2;
		}else if(Uart4.Rx_Flag == Uart_Rev_GetAddr2){	//已检测到变量地址低位
			Uart4_Frame.varData[Uart4_Frame.varIndex++] = c;
			if(Uart4_Frame.varIndex == Uart4_Frame.dataLen - 3){
				Uart4.Rx_Flag = Uart_Rev_Done;
				break;
			}
		}
	}
	
	if(Uart4.Rx_Flag == Uart_Rev_Done){				//处理一帧数据
		Uart4.Rx_Flag = Uart_Rev_Pre;
		if(Uart4_Frame.dataCode == 0x82){				//写地址变量
			if(Uart4_Frame.varAddr==6) //c代码下载
			{
			   Uart4_Frame.varData[1]=0xA5;
			}	
			Write_Dgusii_Vp_byChar(
				Uart4_Frame.varAddr,//+0x1000
				Uart4_Frame.varData,
				Uart4_Frame.dataLen - 3
			);
			Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = 3;
			Temp_Buf_u8[3] = 0x82;
			Temp_Buf_u8[4] = 0x4F;
			Temp_Buf_u8[5] = 0x4B;
			for(i = 0; i < 6; i++){
				Uart4_Tx_write4buff(Temp_Buf_u8[i]);			
			}
		}else if(Uart4_Frame.dataCode == 0x83){	//读地址变量
			Read_Dgusii_Vp(
				Uart4_Frame.varAddr,//+0x1000
				(u8*) &Temp_Buf_u8[7],
				Uart4_Frame.varData[0]
			);
			Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = (Uart4_Frame.varData[0] << 1) + 4;
			Temp_Buf_u8[3] = 0x83;
			Temp_Buf_u8[4] = Uart4_Frame.varAddr >> 8;
			Temp_Buf_u8[5] = Uart4_Frame.varAddr & 0x00FF;
			Temp_Buf_u8[6] = Uart4_Frame.varData[0];
					
	
			for(i = 0; i < Temp_Buf_u8[2] + 3; i++){
				Uart4_Tx_write4buff(Temp_Buf_u8[i]);
			}
//			Crc=crc16table(Temp_Buf_u8+3,Temp_Buf_u8[2]);
//			Uart4_Tx_write4buff(Crc& 0x00FF);
//			Uart4_Tx_write4buff(Crc>> 8);			
		}else if(Uart4_Frame.dataCode == 0x80){//页面切换
			c=Uart4_Frame.varData[2];
//			Write_Dgus(0x1000,c);
//			Write_Dgus(0x0085,c);
//			Write_Dgus(0x0084,0x5A01);
//      Temp_Buf_u8[0] = 0x5A;
//			Temp_Buf_u8[1] = 0x01;
//			Temp_Buf_u8[2] = 0;
//			Temp_Buf_u8[3] = c;//Uart4_Frame.varData[2]
//			Write_Dgusii_Vp_byChar(
//				0x0084,//+0x1000
//				Temp_Buf_u8,
//				4	);
		}else if(Uart4_Frame.dataCode == 0x81){//读当前页面
			Read_Dgusii_Vp(
				0x0014,
				(u8*) &Temp_Buf_u8[6],
				2
			);

	  	Temp_Buf_u8[0] = 0x5A;
			Temp_Buf_u8[1] = 0xA5;
			Temp_Buf_u8[2] = 5;
			Temp_Buf_u8[3] = 0x81;
			Temp_Buf_u8[4] = 3;
			Temp_Buf_u8[5] = 2;
			for(i = 0; i < 8; i++){
				Uart4_Tx_write4buff(Temp_Buf_u8[i]);
			}
//			Crc=crc16table(Temp_Buf_u8+3,Temp_Buf_u8[2]);
//			Uart4_Tx_write4buff(Crc& 0x00FF);
//			Uart4_Tx_write4buff(Crc>> 8);			
		}
	}
}
