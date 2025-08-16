// shared_mem.h
#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#define USER_COUNT                      511

typedef struct {
    char name[12];
    char password[12]; 
    char authority[8];
} PAGE_DATA_t;

typedef union {
    u8 buff[16352];      // 16KB缓冲区
    PAGE_DATA_t userArr[USER_COUNT];
} SHAREDMEMORY_t;

extern volatile SHAREDMEMORY_t xdata shared_memory; // 仅声明

#endif