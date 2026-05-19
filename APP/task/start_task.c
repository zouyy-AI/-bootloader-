#include "framework.h"
#include "work.h"

#define NetReset_Pin  56

void cslock_init(void);
void swap_rx0_to_rx1(void);
void swap_rx1_to_rx0(void);

extern int cmd_cat_data( int argc,char** argv );

TaskHandle_t start_task_Handler;

void peripheral_deinit(void)
{
	/*关闭系统滴答定时器*/
	SysTick->CTRL = 0;
	SysTick->VAL = 0;

	/*关闭串口0*/
	uart->close(_e_uart0);
	NVIC_DisableIRQ(UART0_IRQn);
}

/**
 * @brief 跳转到应用程序主函数
 * @param addr 应用程序的起始地址
 * @note 在跳转到应用程序之前，需要关闭外设和中断，确保系统状态正确
 */
static void jump_to_App(uint32_t addr)
{
	/*跳转到应用程序之前，需要关闭外设和中断*/
	peripheral_deinit();	
	__disable_irq();

	/*获取地址的前4个字节作为栈指针，接下来的4个字节作为程序计数器(PC)，偏移4个字节*/ 
	/*应用程序的起始地址是复位中断服务程序的入口*/ 
	uint32_t sp = *((volatile uint32_t *)(addr));
	uint32_t pc = *((volatile uint32_t *)(addr +4));

	typedef void (* func_void_void)(void);	
	func_void_void ResetHandler = (func_void_void)pc;

	/*设置主栈指针 MSP 为应用程序的栈顶地址*/
	__set_MSP(sp);
	/*设置向量表偏移寄存器，使其指向应用程序的中断向量表，确保应用程序中断处理正确，避免跳转到bootloader的异常处理--*/
	SCB->VTOR = addr;

	/*跳转到应用程序的复位处理函数*/
	ResetHandler();	
	while(1) __NOP();
}

/**
 * @brief 根据配置运行不同的启动模式
 * @note 该函数根据存储的配置决定启动OTA模式还是应用程序模式
 *       并处理应用程序在不同分区间的切换逻辑
 */
void run_by_config(void)
{	
    // 默认设置为OTA启动模式
	uint8_t boot_mode = _e_boot_mode_ota;	
    // 检查启动代码和OTA请求标志，决定启动模式
	if((wdat->storage->bootcode == BootCode) && (wdat->storage->ota_req == 1))
	{
		boot_mode = _e_boot_mode_ota;    // 满足条件则进入OTA模式
	}
	else
	{
		boot_mode = _e_boot_mode_app;    // 否则进入应用程序模式
	}
    // 连接数据（具体功能需查看cmd_cat_data实现）
	cmd_cat_data(NULL,NULL);
    // 根据boot_mode的值进行不同处理
	switch(boot_mode)
	{
        // OTA模式处理
		case _e_boot_mode_ota:
			myprintf("------>_e_boot_mode_ota\n\r\n\r\n");		
			if(wdat->storage->download_addr && wdat->storage->download_upset)
			{
				myprintf("存在异常下载记录，重启后继续下载-----------download_upset = %d,download_addr = %d\r\n",wdat->storage->download_upset,wdat->storage->download_addr);
			}
			
			break;

		case _e_boot_mode_app:
			myprintf("------>_e_boot_mode_app\n\r\n\r\n");			
			thread_delay_ms(500); 			
			/*跳转到应用程序*/	

			
			switch(wdat->storage->app_mode)
			{
				case APPA_running:
					myprintf("--------------running A分区-----------\r\n");
					jump_to_App(_f_appa_start);
					break;

				case APPA_attemp_APPB:
					if(wdat->storage->f_attemp_updata == 0)
					{
						wdt->init(SystemCoreClock * 10);
						wdt->start();
						wdat->storage->f_attemp_updata = 1;		//尝试更新到B分区
						work_data_write();
						myprintf("--------------updata尝试到B分区-----------\r\n");						
						jump_to_App(_f_appb_start);	
					}
					else
					{
						wdat->storage->app_mode = APPA_running;
						wdat->storage->f_attemp_updata = 0;		//B分区更新失败，重置标志
						work_data_write();
						myprintf("--------------updata fail 回退到A分区-----------\r\n");
						jump_to_App(_f_appa_start);	//回退
					}
					break;

				case APPB_running:
					myprintf("--------------running B分区-----------\r\n");
					jump_to_App(_f_appb_start);
					break;

				case APPB_attemp_APPA:
					if(wdat->storage->f_attemp_updata == 0)
					{
						wdt->init(SystemCoreClock * 10);
						wdt->start();
						wdat->storage->f_attemp_updata = 1;		//尝试更新到A分区
						work_data_write();
						myprintf("--------------updata尝试到A分区-----------\r\n");
						jump_to_App(_f_appa_start);	
					}
					else
					{
						wdat->storage->f_attemp_updata = 0;		//A分区更新失败，重置标志
						wdat->storage->app_mode = APPB_running;
						work_data_write();
						myprintf("--------------updata fail 回退到B分区-----------\r\n");
						jump_to_App(_f_appb_start);	//回退
					}
					break;

				default:
					myprintf("app_mode %s,%s,%d\r\n",__FILE__,__LINE__,wdat->storage->app_mode);
					break;
			}
			
			
			break;
	}
}

void start_task(void* arg)
{


    printf("%s\r\n",__func__); 


	
    /*重新初始化串口0，确保串口正常工作*/
    uart->close(_e_uart0);
    uart->init(_e_uart0,115200);
    uart->open(_e_uart0);

    cslock_init();


	work_data_init();
	/*读取config配置，如果是ota请求，则进行ota更新，否则直接跳转到应用程序*/
	run_by_config();	
	
    host_task_create();
    listen_task_create();
    crtl_task_create();

    led_board_opt->init();
    led_board_opt->set_fuse( __OFF );
    led_board_opt->set_net( __OFF );
    led_board_opt->set_sock( 0 , 0 );
    led_board_opt->set_sock( 1 , 0 );

    /*等待一段时间，确保所有硬件初始化完成*/
    vTaskDelay(1000);

    //设置GPIO输出模式
	gpio->set_mode( IO_ELC0,PIN_MODE_OUTPUT );
	gpio->set_mode( IO_ELC1,PIN_MODE_OUTPUT );
	gpio->write( IO_ELC0,PIN_LOW );
	gpio->write( IO_ELC1,PIN_LOW );


	utc_t utc={ 2025,1,1,0,0,0 };
	rtc->stop( );
	rtc->init( &utc );
	rtc->start();
    while(1)
    {
        network_entry();
        vTaskDelay(1);

    }
}
void start_taks_create(void)
{
    printf("%s\r\n",__func__); 
    xTaskCreate(start_task,(const char *)"start_task", 1024, NULL, 4, &start_task_Handler);
}

/*----------------串口打印相关函数--------------------*/
static SemaphoreHandle_t cslock;    //串口打印互斥锁

static int flag_init = 0;            //串口锁初始化标志

//初始化串口锁
void cslock_init(void)
{
    if( flag_init == 1 ) return;
    cslock = xSemaphoreCreateMutex();
    if( cslock == NULL )
    {//创建失败
        printf( "err:%s\r\n",__func__ );
        while(1);
    }
    flag_init = 1;
}

//获取串口锁
void cslock_get(void)
{
    if( flag_init == 0 ) return;

    //尝试获取cslock信号量，超时时间为100个tick，成功返回TRUE
    int ret = xSemaphoreTake( cslock,0xFFFFFFFF );
    if( ret == pdTRUE )
    {//获取成功

    }
    else
    {//获取失败

    }
}

//释放串口锁
void cslock_free(void)
{
    if( flag_init == 0 ) return;
    xSemaphoreGive( cslock );
}

//带互斥锁的打印函数
void myprintf( char* format, ... )
{
    if( flag_init == 0 ) return;

    char buf[256];        //缓冲区大小为256字节

    va_list v_args;
    va_start( v_args,format );
    (void)vsnprintf( buf,sizeof(buf),format,v_args );

    va_end( v_args );

    //获取锁
    cslock_get();
    //调用printf输出到串口，保证多线程环境下不会出现打印混乱
    printf("%s",buf);
    //释放锁
    cslock_free();
}


/*
AT

OK
------
AT+RESET
OK
^boot.rom.'v....'!\n
RDY

^MODE: 17,17

+E_UTRAN Service

+CGEV: ME PDN ACT 1

------
查询制造商
AT+CGMI

+CGMI: "AirM2M"

OK

------
查询软件版本
AT+CGMR

+CGMR: "AirM2M_780EP_V1010_LTE_AT"

OK

------
查询SIM卡状态
AT+CPIN?

+CPIN: READY

OK

------
查询信号强度
AT+CSQ

+CSQ: 22,0

OK

------
查询网络注册状态
AT+CREG?

+CREG: 0,1

OK

------
查询GPRS附着状态
AT+CGATT?

+CGATT: 1

OK

------
设置透明传输模式
AT+CIPMODE=1


OK

------
设置单连接模式
AT+CIPMUX=0

OK

------
设置APN

AT+CSTT="","",""

OK

------
激活移动场景，获取本地IP地址
AT+CIICR

OK

------
查询IP
AT+CIFSR

10.191.209.135
------
建立TCP连接
AT+CIPSTART="TCP","www.armsoc.cn","9002"

AT+CIPSTART="TCP","www.armsoc.cn","9002"

OK

CONNECT


air_work_http_file_get_data,111
air_work_http_file_get_data,117

[31%][   13000/   41080] speed:211B,time:133
air_work_http_file_get_data,57

ptf_rxbuf[air_deal_cmd_timeout,193]:

air_work_http_file_get_data,57

ptf_rxbuf[air_deal_cmd_timeout,193]:
CLOSED
BigErr:air_work_http_file_get_data,152
*/
