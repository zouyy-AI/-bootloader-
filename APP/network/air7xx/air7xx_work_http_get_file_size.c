#include "network.h"

file_info_t file_info = {0,0,0,0,0};
pack_t my_pack = {0,0,0,0};

extern char* http_file_path ;
extern char* serve_ip;
pack_t * pack = &my_pack;

/*获取方式：
GET /zxx/ota/app_charge_inner_hlw8012.bin
HTTP/1.1
HOST:www.armsoc.cn
Range:bytes=0-0




返回： 
HTTP/1.1 206 Partial Content
Date: Tue, 07 Apr 2026 13:44:07 GMT
Server: Apache/2.4.58 (Ubuntu)
Last-Modified: Fri, 21 Nov 2025 14:23:25 GMT
ETag: "a078-6441b8e75bce2"
Accept-Ranges: bytes
Content-Length: 1
Content-Range: bytes 0-0/41080
Content-Type: application/octet-stream

?
*/
enum{
	_e_http_file_get_size_start = 0,
	_e_http_file_get_size_wait,
	_e_http_file_get_size_work,
	
};

#define one_pack_size 	130		/*128数据 + 2crc*/
#define packet_num 		85		/* 130 * 7 = 910 字节 一个包*/


//获取分包 file_info_t没用指针 值传递 因为这里没有操作file_info
void get_my_pack(file_info_t file_info,int one_size,pack_t * pack)
{
	pack->one_pack = one_size;		//协议规定 128数据+2crc
	
	pack->tx_standard_pack = pack->one_pack * packet_num;					//标准包大小
	pack->stpa_crc_c = pack->tx_standard_pack / pack->one_pack;
	
	pack->tx_remaining_pack = file_info.file_size % pack->tx_standard_pack;//剩余包大小
	pack->repa_crc_c = pack->tx_remaining_pack / pack->one_pack;
	
	if(pack->tx_remaining_pack == 0)
		pack->tx_count = (file_info.file_size / pack->tx_standard_pack);
	else
		pack->tx_count = (file_info.file_size / pack->tx_standard_pack) + 1;	//1代表剩余包
	
	
}

static int tlen  = 0;

int air_work_http_file_get_size( net_dev_t* netdev) 
{
	int fun_ret = 0;
	
	int ret = 0;
	
	char* rxbuf = netdev->rxbuf;
	
	char* txbuf = netdev->txbuf;
	
	if(file_info.get_flag)	return 1;
	
	switch(netdev->msta)
	{
		case _e_http_file_get_size_start:
			NET_LINE();
			netdev_opt->clr_rxbuf( netdev );
			netdev_opt->clr_txbuf( netdev );
		
			snprintf(txbuf,Ndev_TX_BUF_LEN,"GET %s HTTP/1.1\r\nHOST:%s\r\nRange:bytes=0-0\r\n\r\n\r\n",
			http_file_path,serve_ip);
			NET_LOG("%s\r\n",txbuf);
			netdev_opt->send_str(netdev,txbuf);
			netdev->msta ++;
			netdev->ssta = 0;
			tlen = 0;
			netdev->otick = get_sys_ticks();
			break;
		case _e_http_file_get_size_wait:
			netdev->ntick = get_sys_ticks();
			if( (netdev->ntick - netdev->otick) < 200 ) break;
			
			//记录当前的滴答到otick
			netdev->otick = get_sys_ticks();
		
			//切换下一个状态
			netdev->msta++;
			netdev->ssta=0;
		
			break;
		case _e_http_file_get_size_work:
			
			tlen = uart->read(netdev->dev,&( rxbuf[netdev->rx_len ]),64);
			
			
//			for(int i = 0;i<tlen;i++)
//			{
//				myprintf("%c",rxbuf[netdev->rx_len + i]);
//				
//			}
			
			netdev->rx_len += tlen;
			if(netdev->rx_len > Ndev_RX_BUF_LEN)
			{
				netdev->rx_len = 0;
				netdev->msta -= 2;
				NET_LINE();
				break;
			}
			
			netdev_opt->deal_cmd_timeout( netdev,2000,4,netdev-> msta-2,__func__,__LINE__ );
			
			/*判断是否http结束标志*/
			if(stropt->findstr(rxbuf,"\r\n\r\n") < 0)  break;
			
			//到这说明找到了结尾标志
			NET_LOG("\r");
			NET_LINE();
			/*借助txbuf充当缓冲区*/
			ret = stropt->intercept(rxbuf,txbuf,"bytes 0-0/","Content-Type");
			if(ret < 0)
			{
				NET_LOG("err unknow\r\n");
				netdev->msta -= 2;
			}
			else
			{
				NET_LOG("size = %s\r\n",txbuf); 		/*在内存中txbuf后面仍有之前存储的内容*/
				file_info.file_size = atol(txbuf);
				file_info.get_flag = 1;
				file_info.recv_size = 0;
				file_info.one_percent_size = file_info.file_size/100;
				file_info.stick = get_sys_ticks();
				myprintf("file_size = %d\r\n",file_info.file_size);
				get_my_pack(file_info,one_pack_size,pack);
				myprintf("单包:%d\n,标准包:个数:%d,大小:%d,校验次数:%d\n,剩余包:大小%d,校验次数:%d\r\n",
				pack->one_pack,pack->tx_count,
				pack->tx_standard_pack,pack->stpa_crc_c,
				pack->tx_remaining_pack,pack->repa_crc_c);
				netdev->msta = _e_dev_done_msta;
			}
			break;

		case _e_dev_done_msta:
			fun_ret = 1;
			break;
		
		case _e_dev_err_msta:
			fun_ret = -1;
			break;
        case (_e_dev_err_msta+1):
                fun_ret = -2;
                break;
		
		default:
			
			break;
		
		
	}
	
	
	
	
	
	return fun_ret;
	
}





