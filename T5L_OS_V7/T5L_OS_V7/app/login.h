#ifndef __LOGIN_H_
#define __LOGIN_H_

#include "t5los8051.h"
#include "sys.h"
#include "save_data_dgus.h"

typedef struct {
    char name[12];
    char password[12]; 
    char authority[8];
} PAGE_DATA_t;

typedef union {
    u8 buff[960];     
    PAGE_DATA_t userArr[30];
} SHAREDMEMORY_t;

extern volatile SHAREDMEMORY_t xdata shared_memory;

typedef struct{
	char presentUser[12];
	char presentAuthority[8];
}NOW_USER_t;

extern void (*(funcPtr[19]))(); //函数指针数组

void funcInit(void);

void  Read_Norflash(u16 lib_addr,u16 Dgus_addr,u16 len);
void  Write_Norflash(u16 lib_addr,u16 Dgus_addr,u16 len);

void norflash_write(u32 addr,u8* buff,u16 len);
void norflash_read(u32 addr,u8* buff,u16 len);

void writeText(void);

bit checkItem(void);

// 需要对norflash操作进一步封装
void addUser(void);
void deleterUser(void);
void editorUser(void);
void setUser(void);

void prePage(void);
void nextPage(void);
void pageJump(void);
void pageShow(u8 index);


// 封装flash操作函数
void writeUserFlash(PAGE_DATA_t dat, u16 index);
PAGE_DATA_t readUserFlash(u16 index);
void writeIndexFlash(u8 index);
u16 readIndexFlash(u16 index);
int findUser();


extern xdata PAGE_DATA_t page_dat, editor_dat;
extern xdata NOW_USER_t now_dat;

void sys_delay_about_ms(u16 ms);

// 加载用户数据
void user_params_load(void);

void readFlash(u32 addr,u8* buff,u16 len);
void writeFlashAdd(u32 addr,u16 len, PAGE_DATA_t dat);
void writeFlashDelete(u32 addr,u16 len);
void writeFlashEdit(u32 addr,u16 len, PAGE_DATA_t dat);

// 掉电保存目前用户数据
void saveUser(void);

void login(void);
void displayMenu(void);
void pageJmp(void);
void addUserPage(void);
void editorUserPage(void);
void deleteUserPage(void);
void showUserPage(void);
void jupmpDele(void);
void confirmDele(void);
void backMainPage(void);
bit searchUser(PAGE_DATA_t *dat);
void saveEditorUser(void);
void releaseUser(void);
void loginModePage(void);
void setPwdShow(void);
void saveLoginInfo(void);

#endif