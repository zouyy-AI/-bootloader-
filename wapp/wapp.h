#ifndef __wapp_h__
#define __wapp_h__


#include "framework.h"
#include <stdlib.h>


typedef struct{
	uint32_t init;		//是否已经初始化
	uint32_t wlen;		//写入的长度
	uint32_t waddr;		//当前写入的地址
	const struct fal_partition * ptt;		//指向app的分区
	
	
}wapp_t;

typedef struct{
	void (*init)(wapp_t * wapp);
	void (*erase)(wapp_t * wapp);
	void (*program)(wapp_t * wapp , uint8_t * buf,uint32_t len);

}wapp_opt_t;

extern wapp_opt_t* wapp_opt ;
extern wapp_t* wapp;

#endif
