#include "wapp.h"
#include "work.h"


/*
write 写数据到app区域

*/

static wapp_t m_wapp;
wapp_t* wapp = &m_wapp;

static void init(wapp_t * wapp)
{
	if(wapp->init != 0)	return;
	
	//获取想要操作的分区
	if(wdat->storage->app_mode == APPB_running)
	{
		wapp->ptt = fal_partition_find( "appA" );
		myprintf("appA updating............................\r\n");
	}
	else if(wdat->storage->app_mode == APPA_running)
	{
		wapp->ptt = fal_partition_find( "appB" );
		myprintf("appB updating............................\r\n");
	}
	else
	{
		wapp->ptt =  fal_partition_find( "appA" );
		myprintf("............................%d\r\n",wdat->storage->app_mode);
	}
	if( NULL == wapp->ptt )
	{//成立，说明获取失败
		myprintf("err:%s,%s,%d\r\n",__FILE__,__func__,__LINE__);
		myprintf("可能正在回滚............................\r\n");
	}
	
	wapp->wlen = 0;
	wapp->waddr = 0;
	
	wapp->init = 1;
}	

static void erase(wapp_t * wapp)
{
	if(wapp->init == 0)	return;
	myprintf("erase fal_partition %s\r\n",wapp->ptt->name);
	fal_partition_erase_all(wapp->ptt);
	myprintf("erase end\r\n");
	
}

static void program(wapp_t * wapp , uint8_t * buf,uint32_t len)
{
	fal_partition_write(wapp->ptt,wapp->waddr,buf,len);
	wapp->waddr += len;
	
}

static wapp_opt_t do_wapp_opt = {
	.init = init,
	.erase = erase,
	.program = program,
	
};

wapp_opt_t* wapp_opt = &do_wapp_opt;










