#include "network.h"
#include "wapp.h"
#include "work.h"
extern file_info_t file_info ;
extern char* http_file_path ;
extern char* serve_ip;
extern pack_t * pack;
/*
align_file.exe 用于将文件向上对齐128字节
	220B的文件 经过align_file.exe 处理后 会在后面补0 直到256B
	
crc_bin_to_bin.exe 用于将文件每128字节进行crc校验 
	[128][128][128]
	经过处理后
	[128+2crc][128+2crc][128+2crc]
	处理后文件大小为(file_size/128)*130; 

*/

/*
GET /zxx/ota/app_charge_inner_hlw8012.bin
HTTP/1.1
HOST:www.armsoc.cn
Range:bytes=0-0


*/


uint16_t crc16_ibm(const void* dat , size_t size);


enum{
	_e_http_get_file_part_start = 0,		//分片获取开始
	_e_http_file_get_part_wait,
	_e_http_file_get_part_head,				//分片获取文件头部
	_e_http_file_get_part_data,				//分片获取数据
	
	_e_check_file_download_done,			//分片检查下载是否完成
};

static int tlen  = 0;
char str_range[32] = {0};
uint8_t writefl_buf[Ndev_RX_BUF_LEN] = {0};
int air_work_http_file_get_data( net_dev_t* netdev) 
{
	int fun_ret = 0;
	uint16_t crc = 0;
	uint32_t precent = 0;
	uint32_t dtick = 0;
	uint32_t speed = 0;
	uint32_t etick = 0;
	
	uint32_t upset_do = 0;
	uint32_t upset_addr = 0;
	uint32_t offset_pack = 0;
	uint8_t i = 0 , crc_count = 0;
	uint32_t read_size = 0;		
	uint32_t write_len = 0;
	uint8_t crc_err = 0;
	uint32_t Time_consum = 0;
	char* rxbuf = netdev->rxbuf;
	
	char* txbuf = netdev->txbuf;
		
	switch(netdev->msta)
	{
		case _e_http_get_file_part_start:
			NET_LINE();
			netdev_opt->clr_rxbuf( netdev );
			netdev_opt->clr_txbuf( netdev );

			// if(wdat->storage->download_upset )
			// {
				upset_do = wdat->storage->download_upset;
				upset_addr = wdat->storage->download_addr;
			// }
			// else
			// {
			// 	upset_do = file_info.recv_count;
			// 	upset_addr = file_info.recv_size;
			// }
				
			if(upset_do < (pack->tx_count - 1) || (pack->tx_remaining_pack == 0) )
				offset_pack = pack->tx_standard_pack;
			else if(upset_do == (pack->tx_count - 1) && (pack->tx_remaining_pack != 0))
				offset_pack = pack->tx_remaining_pack;
				myprintf("----------upset_do = %d,upset_addr = %d\r\n",upset_do,upset_addr);
			snprintf(txbuf,Ndev_TX_BUF_LEN,
					"GET %s HTTP/1.1\r\nHOST:%s\r\nRange:bytes=%d-%d\r\n\r\n\r\n",
					http_file_path,serve_ip,
					upset_addr,upset_addr + offset_pack - 1);
			memset( str_range,0,sizeof( str_range ) );
			snprintf(str_range,sizeof(str_range),"%d-%d",
					upset_addr,upset_addr + offset_pack - 1);
			NET_LOG("%s\r\n",txbuf);
			netdev_opt->send_str(netdev,txbuf);
			netdev->msta ++;
			// netdev->msta = 100;
			netdev->ssta = 0; 
			tlen = 0;
			netdev->otick = get_sys_ticks();
			NET_LINE();
			break;
		case _e_http_file_get_part_wait:
			
			
			//记录当前的滴答到otick
			netdev->otick = get_sys_ticks();
		
			//切换下一个状态
			netdev->msta++;
			netdev->ssta=0;
			NET_LINE();
			break;
		case _e_http_file_get_part_head:		/*判断http包头 bytes 0-0*/
			tlen = uart->read(netdev->dev,&( rxbuf[netdev->rx_len ]),1);
			netdev->rx_len += tlen;
		
			if(netdev->rx_len > Ndev_RX_BUF_LEN)
			{
				netdev->rx_len = 0;
				netdev->msta -= 2;
				NET_LINE();
				break;
			}
			
			netdev_opt->deal_cmd_timeout( netdev,2000,4,netdev->msta-2,__func__,__LINE__ );
			
			if(stropt->findstr(rxbuf,"\r\n\r\n") < 0)  break;
			
			if(stropt->findstr(rxbuf,str_range) < 0)  break;
			
			NET_LOG(rxbuf);	
			netdev->msta ++;
			netdev->ssta = 0;
			netdev_opt->clr_rxbuf(netdev);		/*获取下载内容时 清除缓冲区*/
			netdev->otick = get_sys_ticks();
			NET_LINE();
			break;
		case _e_http_file_get_part_data:

			// if(wdat->storage->download_upset)
				upset_do = wdat->storage->download_upset;
			// else
			// 	upset_do = file_info.recv_count;

			if(upset_do < (pack->tx_count - 1) || (pack->tx_remaining_pack == 0) )
			{
				crc_count = pack->stpa_crc_c;		//标准包crc校验次数
				read_size = pack->tx_standard_pack;
				write_len = pack->tx_standard_pack - (pack->stpa_crc_c * 2);
			}
			else if(upset_do == (pack->tx_count - 1) && (pack->tx_remaining_pack != 0))
			{
				crc_count = pack->repa_crc_c;		//剩余包CRC校验次数
				read_size = pack->tx_remaining_pack;
				write_len = pack->tx_remaining_pack - (pack->repa_crc_c * 2);
			}
			
			tlen = uart->read(netdev->dev,&( rxbuf[netdev->rx_len ]),read_size);
			netdev->rx_len += tlen;
			
			
			if(netdev->rx_len >= read_size)
			{//校验并写入
				for( i = 0;i < crc_count; i++)
				{
					crc = crc16_ibm(&rxbuf[130 * i],128);
					if(((uint8_t)(crc >> 8)) != rxbuf[129 + (130 * i)])
					{
						crc_err = 1;
						break;		//退出的for
					}
					if(((uint8_t)(crc >> 0)) != rxbuf[128 + (130 * i)])
					{
						crc_err = 1;
						break;		//退出的for
					}
					memcpy(writefl_buf + (128 * i),&rxbuf[130 * i],128);	//拷贝数据不写入！
				}
				if(crc_err)
				{
					netdev->msta = 0;
					netdev->ssta = 0;
					NET_LINE();
					break;		//退出的switch!
				}
				
				
				
				//数据合法 写入数据 
				wapp_opt->program(wapp,(uint8_t *)writefl_buf,write_len);
				file_info.recv_size += read_size;
				file_info.recv_count ++;

				wdat->storage->download_upset = file_info.recv_count;
				wdat->storage->download_addr = file_info.recv_size;
				work_data_write();		/*写入数据到存储区 以便重启后APP可以获取到最新的数据*/

				dtick = get_sys_ticks() - file_info.stick;
				speed = file_info.recv_size*1000/dtick;
				etick = (file_info.file_size - file_info.recv_size)/speed;
				precent = file_info.recv_size/file_info.one_percent_size;
				NET_LOG("\r\n[%02d%%][%8d/%8d] speed:%dB,time:%d\r\n",
				precent,file_info.recv_size,file_info.file_size,speed,etick);
				
				netdev->msta ++;
				netdev->ssta = 0;
				break;	
			}
			
			netdev_opt->deal_cmd_timeout( netdev,1000,4,netdev->msta-3,__func__,__LINE__ );
			
			break;
		case _e_check_file_download_done:
			if(file_info.recv_size >= file_info.file_size)		/*写入完成*/
			{
				NET_LOG("rec success!\r\n");
				netdev->msta = _e_dev_done_msta;
				netdev->ssta = 0;
				Time_consum = get_sys_ticks();
				Time_consum = Time_consum - file_info.stick;
				myprintf("Time-consuming:%d",Time_consum);
				if(wdat->storage->app_mode == APPA_running)
				{
					wdat->storage->app_mode = APPA_attemp_APPB;
				}
				else if(wdat->storage->app_mode == APPB_running)
				{
					wdat->storage->app_mode = APPB_attemp_APPA;
				}
				wdat->storage->f_attemp_updata = 0;
				wdat->storage->ota_req = 0;
				wdat->storage->download_upset = 0;
				wdat->storage->download_addr = 0;
				work_data_write();
			}
			else
			{
				netdev->msta =0;
				netdev->ssta = 0;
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


static uint16_t crc16_ibm(const void* data, size_t size)
{
    const uint8_t* bytes = (uint8_t*)data;
    uint16_t crc = 0;

    while (size--) {
        crc ^= *bytes++;
        for (int i = 0; i < 8; ++i) {
            crc = (crc >> 1) ^ ((crc & 0x01) ? 0xA001 : 0);
        }
    }

    return crc;
}
	
	
