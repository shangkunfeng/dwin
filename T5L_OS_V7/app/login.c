#include "sys.h"
#include "login.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "uart.h"

xdata PAGE_DATA_t page_dat;
xdata NOW_USER_t now_dat = { "",""};
xdata PAGE_DATA_t editor_dat;
xdata u8 password[12] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};

xdata u8 user_index = 0;				// 一直指向下一个索引
xdata u8 page_index[4];			    // 翻页操作指针

xdata u8 norflash_cmd[8];

xdata void (*(funcPtr[19]))() = {
	// 编号01界面对应函数
	login, 						// 登录界面
	displayMenu, 				// 主菜单界面
	loginModePage,    			// 登录模式界面
	setPwdShow, 				// 设置密码
	releaseUser, 				// 释放用户
	backMainPage,				// 返回主菜单
	// 编号08界面对应函数
	addUserPage, 				// 添加用户界面
	editorUserPage, 			// 编辑用户界面
	deleteUserPage, 			// 删除用户界面
	showUserPage,               // 查看用户界面 对应增删改查
	// 编号09界面对应函数
	saveUser, 				    // 保存新增用户
	// 编号24界面对应函数
	saveEditorUser, 			// 保存编辑用户
	// 编号16界面对应函数
	jupmpDele,					// 跳转删除用户界面
	// 编号17界面对应函数
	confirmDele,                // 确认删除用户
	// 编号10界面对应函数
	prePage,					// 上一页
	nextPage,					// 下一页
	pageJmp, 					// 翻页
	// 编号25界面对应函数
	saveLoginInfo,				// 保存登录信息
}; //函数指针数组

void sys_delay_about_ms(u16 ms)
{
	u16 i,j;
	for(i=0;i<ms;i++)
			for(j=0;j<3000;j++);    
}

//向T5L内部自带的nor flash写入数据
//addr:nor flash的地址,必须为偶数,范围为:0x000000-0x027FFE,然后一个地址对应2个字节,即总容量为320KB
//buff:需要写入的缓冲区,长度至少大于len*2
//len:写入的字数,必须为偶数,而且写入的最大长度也有限制,这个跟CACHE_ADDR的值有关系
void norflash_write(u32 addr,u8* buff,u16 len)
{
	//1.先把buff中的数据写入到DGUSII可用变量区(CACHE_ADDR)缓存一下
	Write_Dgusii_Vp(0xD000,buff,len);
	
	//2.然后再把CACHE_ADDR处的内容写入到nor flash中
	norflash_cmd[0] = WRITE_MOD;//写操作
	norflash_cmd[1] = (addr>>16)&0xff;//nor flash地址
	norflash_cmd[2] = (addr>>8)&0xff;
	norflash_cmd[3] = addr&0xff;
	norflash_cmd[4] = (0xD000>>8)&0xff;//dgusii数据地址
	norflash_cmd[5] = 0xD000&0xff;
	norflash_cmd[6] = (len>>8)&0xff;//写入的数据长度
	norflash_cmd[7] = len&0xff;
	Write_Dgusii_Vp(0x08,norflash_cmd,4);
	
	//3.等待操作完成
	while(1)
	{
		Read_Dgusii_Vp(0x08,norflash_cmd,2);//只需读取0x0008变量的前2个字,然后判断D7是否为0
		if(norflash_cmd[0]==0)
			break;
		sys_delay_about_ms(1);//这个延时必须加,可以防止莫名其妙的错误
	}
}

//向T5L内部自带的nor flash读取数据
//addr:nor flash的地址,必须为偶数,范围为:0x000000-0x027FFE,然后一个地址对应2个字节,即总容量为320KB
//buff:需要读入的缓冲区,长度至少大于len*2
//len:读取的字数,必须为偶数,而且写入的最大长度也有限制,这个跟CACHE_ADDR的值有关系
void norflash_read(u32 addr,u8* buff,u16 len)
{
	//1.把nor flash中的内容读取到CACHE_ADDR
	norflash_cmd[0] = READ_MOD;//读操作
	norflash_cmd[1] = (addr>>16)&0xff;//nor flash地址
	norflash_cmd[2] = (addr>>8)&0xff;
	norflash_cmd[3] = addr&0xff;
	norflash_cmd[4] = (0xD000>>8)&0xff;//dgusii数据地址
	norflash_cmd[5] = 0xD000&0xff;
	norflash_cmd[6] = (len>>8)&0xff;//写入的数据长度
	norflash_cmd[7] = len&0xff;
	Write_Dgusii_Vp(0x08,norflash_cmd,4);
	
	//2.等待操作完成
	while(1)
	{
		Read_Dgusii_Vp(0x08,norflash_cmd,2);//只需读取0x0008变量的前4个字节,然后判断D7是否为0
		if(norflash_cmd[0]==0)
			break;
		sys_delay_about_ms(1);//这个延时必须加,可以防止莫名其妙的错误
	}
	//3.再把CACHE_ADDR处的数据读取到buff中
	Read_Dgusii_Vp(0xD000,buff,len);
}

void writeUserFlash(PAGE_DATA_t dat, u16 index){
	xdata u16 clearVaule = 0;
	Write_Dgusii_Vp(0xD000, (u8*)&(clearVaule), 2);
	norflash_write(16 * index, (u8*)&dat, 16);
	Write_Dgusii_Vp(0xD000, (u8*)&(clearVaule), 2);
}

void writeIndexFlash(u8 index){
	xdata u16 clearVaule = 0;
	xdata u8 arr[4];
	arr[0] = index;
	arr[1] = 0xff;
	arr[2] = 0xff;
	arr[3] = 0xff;
	norflash_write(464, arr, 2);
	Write_Dgusii_Vp(0xD000, (u8*)&(clearVaule), 2);
}

int findUser(){
	xdata char editorname[12], memname[12];
	xdata char *ptr;
	xdata u16 index;
	xdata int i;
	// 获取索引值
	norflash_read(0, shared_memory.buff, 480);
	index = shared_memory.buff[928] | (shared_memory.buff[929] << 8);
	Read_Dgusii_Vp(0xf0d0, (u8*)&editor_dat, 16);
	memcpy(editorname, editor_dat.name, 12);
	ptr = memchr(editorname, 0xff, 11);
	if(ptr != NULL){
		*ptr = '\0';
	}
	editorname[11] = '\0';
	for(i = 0; i < index; i++){
		memcpy(memname, shared_memory.userArr[i].name, 12);
		ptr = memchr(memname, 0xff, 11);
		if(ptr != NULL){
			*ptr = '\0';
		}
		memname[11] = '\0';
		if(!strcmp(editorname, memname)){
			memset(shared_memory.buff, 0x00, 960);
			Write_Dgusii_Vp(0xff00, (u8*)&i, 2);
			return i;
		}
	}
	memset(shared_memory.buff, 0x00, 960);
	return -1;
}

void addUser(void){
	xdata u8 arr[4];
	xdata u16 index;
	xdata int i;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0C};
	// 获取索引值
	norflash_read(464, arr, 2);
	index = arr[0];
	// 人数达到最大值 添加失败
	// 检查保存的用户是否已经存在 或者人数达到最大值
	i = findUser();
	if(i != -1 || index >= 28){
		Write_Dgusii_Vp(0x84,icl_cmd,2);
	}
	else{
		writeFlashAdd(0, index * 32, editor_dat);
	}
}

void deleterUser(void){
	xdata int i;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x13};
	// 检查保存的用户是否存在
	i = findUser();

	// 不可能返回0
	if(i == -1){
		Write_Dgusii_Vp(0x84,icl_cmd,2);
	}
	else{
		writeFlashDelete(0, i * 32);
	}
}

void editorUser(void){
	xdata int i;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x14};
	// 3.检查保存的用户是否已经存在
	i = findUser();
	if(i == 0 || i == -1){
		if(i == -1)
			icl_cmd[3] = 0x16;
		Write_Dgusii_Vp(0x84,icl_cmd,2);
	}
	else{
		writeFlashEdit(0, i * 32, editor_dat);
	}
}
/**
 * @brief 编辑用户 确保需要编辑的用户已经存在
 * TODO: 根据用户姓名判断用户是否存在
 * 
 * @param addr 片内norflash首地址
 * @param len 需要编辑用户的首地址
 * @param dat 编辑用户参数
 * @retval None 无返回值  根据操作结果跳转不同界面
 */
void writeFlashEdit(u32 addr,u16 len, PAGE_DATA_t dat){
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0B};
  norflash_write(addr + len / 2, (u8*)&dat, 16);
	Write_Dgusii_Vp(0x84,icl_cmd,2);
}

void user_params_load(void){
	readFlash(0, (u8*)&shared_memory, 16);
	// 第一次上电创建超级用户
	if(strcmp(shared_memory.userArr[0].name, "admin")){	// 第一次使用 创建超级用户
		#define SAFE_COPY2(dsc, src, len) \
		   do{ \
		       strncpy(dsc, src, len - 1); \
			   dsc[len - 1] = '\0'; \
			}while(0) 
		SAFE_COPY2(shared_memory.userArr[0].name, "admin", 12);
		SAFE_COPY2(shared_memory.userArr[0].password, "123456", 12);
		SAFE_COPY2(shared_memory.userArr[0].authority, "1", 8);
		user_index++;
		writeUserFlash(shared_memory.userArr[0], 0);
		memset(shared_memory.buff, 0x00, 32);
		// 记录索引值
		writeIndexFlash(user_index);
	}
	// 初始化norflash 防止读取脏数据污染界面
	memset(&shared_memory.buff[32], 0xff, 864);
	norflash_write(0x10, &shared_memory.buff[32], 432);
}
void login(void){
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x01};
	xdata u16 value = 0x0000;
	
	// 清除标志位 方便下次操作
	Write_Dgusii_Vp(0xf080, (u8*)&value, sizeof(value) / 2);
	// 防止重复操作
	if(!((now_dat.presentUser[0] == ' ') || (now_dat.presentUser[0] == '\0') || (now_dat.presentUser[0] == (char)0xff))){
		return;
	}
	Read_Dgusii_Vp(0xf000, (u8*)&page_dat, 16);
	if(password[0] != 0xff){
		memcpy(page_dat.password, password, 12);
	}
	if(((now_dat.presentUser[0] == ' ') || (now_dat.presentUser[0] == '\0') || (now_dat.presentUser[0] == (char)0xff)) && searchUser(&page_dat)){
		Write_Dgusii_Vp(0xf060, (u8*)&now_dat, 10);
	}
	else{
		icl_cmd[3] = 0x03;
	}
	Write_Dgusii_Vp(0x84,icl_cmd,2);
}
void displayMenu(void){
	xdata u8 icl_cmd[4] = {0x5A, 0x01, 0x00, 0x08};
	xdata u16 value = 0x0000;
	xdata char *ptr = NULL;
	Write_Dgusii_Vp(0xf080, (u8*)&value, sizeof(value) / 2);
	ptr = memchr(now_dat.presentUser, 0xff, 12);
	if(ptr != NULL){
	    *ptr = '\0';
	}
	now_dat.presentUser[11] = '\0';
	ptr = memchr(now_dat.presentAuthority, 0xff, 8);
	if(ptr != NULL){
	    *ptr = '\0';
	}
	now_dat.presentAuthority[7] = '\0';
	if(strcmp(now_dat.presentUser, "admin") || strcmp(now_dat.presentAuthority, "1")){
		icl_cmd[3] = 0x17;
	}
	Write_Dgusii_Vp(0x84,icl_cmd,2);
}
/**
 * @brief 登录模式
 * TODO :设置登录模式界面 没有登录无法跳转 登录者非超级用户无法跳转
 * @param None
 * @return None
 * 
 */
void loginModePage(void){
	xdata u8 icl_cmd[] = {0x5A,0x01,0x00,0x19};
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&value, 2);
	if(strcmp(now_dat.presentUser, "admin") || strcmp(now_dat.presentAuthority, "1")){
		icl_cmd[3] = 0x07;
	}
	Write_Dgusii_Vp(0x84,icl_cmd,2);
}
/**
 * @brief 设置密码显示模式
 * TODO: 先获取密码 再设置密码显示格式
 * @param None
 * @return None
 * 
 */
void setPwdShow(void){
	xdata u16 mode;
	xdata u8 maskCode[9] = {0x2A,0x2A,0x2A,0x2A,0x2A,0x2A,0x2A,0x2A,0x2A};
	xdata char *ptr = NULL;
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xF080, (u8*)&value, 2);
	Read_Dgusii_Vp(0xF00C, (u8*)now_dat.presentAuthority, 2);
	// 确保只读一次原始密码
	if(password[0] == 0xff){
		Read_Dgusii_Vp(0xF006, password, 6);
		ptr = memchr(password, 0xff, 12);
		if(ptr != NULL){
	    	*ptr = '\0';
		}
		password[11] = '\0';
	}
	Read_Dgusii_Vp(0xF220, (u8*)&mode, 2);
	if(!mode){
		Write_Dgusii_Vp(0xF006, password, 6);
		password[0] = 0xff;
	}
	else{
		Write_Dgusii_Vp(0xF005, maskCode, 8);
		Write_Dgusii_Vp(0xF00C, (u8*)now_dat.presentAuthority, 2);
	}
}

/**
 * @brief 清除用户信息
 * ! 注意：此函数会清除当前登录用户的信息，请谨慎使用
 * TODO :确保登出此函数执行一次 
 */
void releaseUser(void){
	xdata u8 arr[] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff
	};
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&value, 2);
	// 清除原来的登录内存信息
	memset(&now_dat, 0xff, 20);
	memset(&page_dat, 0xff, 32);
	memset(&editor_dat, 0xff, 32);
	memset(shared_memory.buff, 0x00, 1024);
	// 清除界面信息
	Write_Dgusii_Vp(0xf000, arr, 16); // 清除登录用户信息
	Write_Dgusii_Vp(0xf060, arr, 10); // 清除现存的登录信息
}

void pageJmp(void){
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&value, sizeof(value) / 2);
	pageJump();
}
void addUserPage(void){
	xdata u16 temp = 0x0000;
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x09};
	xdata u8 index[4];
	xdata u8 buff[32] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff};
	norflash_read(464, index, 2);
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	Write_Dgusii_Vp(0xf0d0, buff, 16);
	if(index[0] >= 28){
		icl_cmd[3] = 0x0C;
	}
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
}
void  editorUserPage(void){
	xdata u16 temp = 0x0000;
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x18};
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
}
void deleteUserPage(void){
	xdata u16 temp = 0x0000;
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x10};
    Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
}
void showUserPage(void){
	xdata u16 temp = 0x0000;
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x0A};
    Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
	pageShow(1);
}
/**
 * @brief 保存增加用户
 * @params None
 * @retval None
 * 
 */
void saveUser(void){
	xdata u16 temp = 0x0000;
	// 检查是否有漏填项
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	if(checkItem()){
	    addUser();
	}
}
void saveEditorUser(void){
  xdata u16 temp = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	// 检查是否有漏填项
	if(checkItem()){
	    editorUser();
	}
}

void jupmpDele(void){
	xdata u16 temp = 0x0000;
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x11};
	xdata u8 arr[12];
	xdata u8 *ptr = NULL;
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	Read_Dgusii_Vp(0xf0d0, arr, 6);
	ptr = memchr(arr, 0xff, 12);
	if(ptr != NULL){
	    *ptr = '\0';
		if(!strcmp(arr, "admin"))
		{
		    icl_cmd[3] = 0x14;	// 禁止对超级用户操作
		}
	}
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
}
void confirmDele(void){
	xdata u16 temp = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&temp, 2);
	deleterUser();
}

bit checkItem(void){
	xdata char password[12];
	xdata char *ptr;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0F};
	Read_Dgusii_Vp(0xf0d0, (u8*)&editor_dat, 16);
	if((editor_dat.name[0] == ' ') || (editor_dat.password[0] == ' ') || (editor_dat.authority[0] == ' ') ||
		(editor_dat.name[0] == '\0') || (editor_dat.password[0] == '\0') || (editor_dat.authority[0] == '\0') || 
		(editor_dat.name[0] == (char)0xff)  || (editor_dat.password[0] == (char)0xff)  || (editor_dat.authority[0] == (char)0xff)){
		goto validation_failed;
	}
	// 检查密码是否符合要求6-9位
	memcpy(password, editor_dat.password, 12);
	ptr = memchr(password, 0xff, 12);
	if(ptr != NULL){
		*ptr = '\0';
	}
	if(strlen(password) < 5 || strlen(password) > 9){
		goto validation_failed;
	}
	// 检查权限是否合法
	if(!((editor_dat.authority[0] == '1') || (editor_dat.authority[0] == '2') || (editor_dat.authority[0] == '3'))){
		goto validation_failed;
	}
	return 1;
	validation_failed:
		Write_Dgusii_Vp(0x84,icl_cmd,2);
		return 0;
}

void readFlash(u32 addr,u8* buff,u16 len){
	norflash_read(addr, buff, len);
}

/**
 * @brief  写入数据库
 * ! norflash写数据过程操作：
 * ToDo 第一步：读取norflash内容
 * ToDo 第二步：擦除norflash内容
 * ToDo 第三步：写入norflash处理后的内容
 * @param addr 数据库地址
 * @param buff 缓存地址
 * @param len 缓存数据长度
 * @param dat 新添加的数据
 */
void writeFlashAdd(u32 addr,u16 len, PAGE_DATA_t dat){
	xdata u16 temp = len / 2;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0B};
	if(temp & 0x01){
		temp += 1;
	}
	norflash_read(addr, shared_memory.buff, temp);
	memcpy(shared_memory.buff + len, (u8*)&dat, 32);
	user_index++;
	shared_memory.buff[928] = user_index;
	norflash_write(addr, shared_memory.buff, 480);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
	memset(shared_memory.buff, 0x00, 960);
	writeIndexFlash(user_index);
}

void writeFlashDelete(u32 addr, u16 len){
	xdata int i = 0;
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x12};
	readFlash(addr, shared_memory.buff, 480);
	len = len / 32;
	for(i = len;i <= 29; i++){
		memcpy(shared_memory.userArr[i].name,shared_memory.userArr[i+1].name, 12);
		memcpy(shared_memory.userArr[i].password,shared_memory.userArr[i+1].password, 12);
		memcpy(shared_memory.userArr[i].authority,shared_memory.userArr[i+1].authority, 8);
	}
	norflash_write(addr, shared_memory.buff, 480);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
	user_index--;
	memset(shared_memory.buff, 0x00, len * 32);
	writeIndexFlash(user_index);
}

/**
 * @brief 上一页
 * @param 无
 * @retval 无 
 * 
 */
void prePage(void){
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0A};
	xdata u8 arr[4], page[4];
	xdata u16 value = 0x0000;
	norflash_read(464, arr, 2);
	// 获取总页数 从第一页开始
	// 存储数据在0
	Write_Dgusii_Vp(0xf080, (u8*)&value, sizeof(value) / 2);
	arr[3] = 0x00;
	arr[2] = 0x00;
	arr[1] = arr[0] % 5 == 0 ? arr[0] / 5: arr[0] / 5 + 1;
	arr[0] = 0x00;
	Write_Dgusii_Vp(0xf212, &arr, 2);

	Read_Dgusii_Vp(0xf1a0, &page, 2);
	page[0] = 0x00;
	page[1] = page[1] - 1 == 0 ? 1 : page[1] - 1;
	page[2] = 0x00;
	page[3] = 0x00;
	Write_Dgusii_Vp(0xf1a0, &page, 2);

	Write_Dgusii_Vp(0xf1a0, &page, 2);
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
	pageShow(page[1]);
}
/**
 * @brief 下一页
 * @param 无
 * @retval 无
 * 
 */
void nextPage(void){
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0A};
	xdata u8 arr[4], page[4];
	xdata u8 index, temp;
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&value, sizeof(value) / 2);
	norflash_read(464, arr, 2);
	index = arr[0];
	// 获取输入的值 判断大小
	Read_Dgusii_Vp(0xf1a0, page, 2);
	temp = page[1];
	temp++;
	arr[0] = 0x00;
	arr[1] = index % 5 == 0 ? index / 5: index / 5 + 1;
	arr[2] = 0x00;
	arr[3] = 0x00;
	Write_Dgusii_Vp(0xf212, arr, 2);
	if(temp * 5 > index){
		temp = arr[1];
	}
	page[0] = 0x00;
	page[1] = temp;
	page[2] = 0x00;
	page[3] = 0x00;
	Write_Dgusii_Vp(0xf1a0, page, 2);
	pageShow(page[1]);
}

/***
* @brief  登录页面跳转
* @param  无
* @retval 无
*/
void pageJump(void){
	xdata u8 arr[4];
	xdata u8 index, temp;
	xdata u8 page[4];
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0A};
	norflash_read(464, arr, 2);
	// 获取总页数 从第一页开始
	// 存储数据在0
	index = arr[0];
	// 获取输入的值 判断大小
	Read_Dgusii_Vp(0xf1a0, page, 2);
	temp = page[1];
	if(temp == 0){
		temp = 1;
	}
	if(temp * 5 > index){
		temp = index % 5 == 0 ? index / 5 : index / 5 + 1;
	}
	// 大端存储  低字节放在高位地址
	page[0] = 0x00;
	page[1] = temp;
	page[2] = 0x00;
	page[3] = 0x00;
	Write_Dgusii_Vp(0xf1a0, &page, 2);
	// 总页数
	page[1] = index % 5 == 0 ? index / 5 : index / 5 + 1; 
	Write_Dgusii_Vp(0xf212, page, 2);
	// 需要跳转触发
	pageShow(temp);
}

/***
 * @brief  显示页面
 * @param  index 页面索引
 * @retval 无
 */
void pageShow(u8 index){
	norflash_read(80 * (index - 1), shared_memory.buff, 80);
	Write_Dgusii_Vp(0xf1c0, shared_memory.buff, 80);
	memset(shared_memory.buff, 0x00, 160);
	return;
} 

void backMainPage(void){
	xdata u8 temp[4];
	xdata u8 icl_cmd[4] = {0x5A,0x01,0x00,0x0D};
	xdata u16 value = 0x0000;
	Write_Dgusii_Vp(0xf080, (u8*)&value, 2);
	Read_Dgusii_Vp(0xf060, temp, 2);
	if(!((temp[0] == ' ') || (temp[0] == '\0') ||  (temp[0] == (char)0xff))){
		icl_cmd[3] = 0x02;
	}
	Write_Dgusii_Vp(0x84,icl_cmd,2);
}

bit searchUser(PAGE_DATA_t* dat){
	xdata u8 i;
	xdata char name[12];
	xdata char password[12];
	xdata char authority[8];
	xdata char userName[12];
	xdata char userPassword[12];
	xdata char userAuthority[8];

	// 辅助函数：安全复制并处理0xFF终止符
    #define SAFE_COPY(dst, src, len) do { \
        char *p = memchr(src, 0xFF, len); \
        if (p) *p = '\0'; \
        strncpy(dst, src, len); \
        dst[len-1] = '\0'; \
    } while(0)
    
    SAFE_COPY(name, dat->name, sizeof(name));
    SAFE_COPY(password, dat->password, sizeof(password));
    SAFE_COPY(authority, dat->authority, sizeof(authority));
	readFlash(0, shared_memory.buff, 480);
	for(i = 0; i < 28; i++){
		SAFE_COPY(userName, shared_memory.userArr[i].name, sizeof(userName));
		SAFE_COPY(userPassword, shared_memory.userArr[i].password, sizeof(userPassword));
		SAFE_COPY(userAuthority, shared_memory.userArr[i].authority, sizeof(userAuthority));
		if(!strcmp(password, userPassword) && !strcmp(name, userName) && !strcmp(authority, userAuthority)){
			// 清除原来的登录信息
			memset(&now_dat, 0xff, 20);
			memcpy(now_dat.presentUser, page_dat.name, 12);
			memcpy(now_dat.presentAuthority, page_dat.authority,8);
			memset(shared_memory.buff, 0x00, 1024);
			return 1;
		}
	}
	return 0;
}

void saveLoginInfo(void){
	xdata u16 value = 0x0000;
	xdata u8 arr[20] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};
	xdata u8 icl_cmd[] = {0x5A, 0x01, 0x00, 0x01};
	xdata u8 temp[4];
	Write_Dgusii_Vp(0xf080, (u8*)&value, 2); 
	Read_Dgusii_Vp(0xf040, temp, 2);
	if(temp[0]){
		norflash_write(480, (u8*)&now_dat, 10);
	}
	else{
	    norflash_write(480, arr, 10);
	}
	Write_Dgusii_Vp(0x84, icl_cmd, 2);
}
