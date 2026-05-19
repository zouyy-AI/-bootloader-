#ifndef __network_h__
#define __network_h__

#include "framework.h"

#define NET_LOG( X... )      myprintf(X)
#define NET_LINE() 			{NET_LOG( "%s,%d\r\n",__func__,__LINE__ );}




//Լ����״ֵ̬
#define _e_dev_done_msta 	0xD0
#define _e_dev_err_msta 	0xF0

//�������ĳߴ�
#define Ndev_RX_BUF_LEN	10240+1024
#define Ndev_TX_BUF_LEN	512

typedef int (*net_cycle_t)( void* ndev );
typedef int (*msg_cycle_t)( void* ndev,int argc,char** argv );

//�����豸�Ĺ�������
typedef struct{
	uint8_t msta;
	uint8_t ssta;
	
	uint8_t err_cntr;		//���������?
	uint8_t big_err;		//�����Ƿ����ش����?
	
	char* rxbuf;				//���ջ�����
	uint32_t rx_len;		//�����������ݵĳ���
	
	char* txbuf;				//���ͻ�����
	uint32_t tx_len;		//�����������ݵĳ���
	
	uint32_t otick;			
	uint32_t ntick;			
	
	int dev;						//���ں�
	int RstPin;					//��λ���ź�
	
}net_dev_t;


//�����豸�Ĺ�������
typedef struct{
	
	//����һ���豸
	int (*create_dev)( net_dev_t* netdev,int dev,int RstPin );
	//���״�?
	void (*clr_sta)( net_dev_t* netdev );
	
	//����������ݻ�����?
	void (*clr_rxbuf)( net_dev_t* netdev );
	
	//����������ݻ�����?
	void (*clr_txbuf)( net_dev_t* netdev );
	
	//��ӡ���ͻ�����������
	void (*ptf_txbuf)( net_dev_t* netdev,const char* call,int line );
	
	//��ӡ���ջ�����������
	void (*ptf_rxbuf)( net_dev_t* netdev,const char* call,int line );

	//����һ���ַ���
	void (*send_str)( net_dev_t* netdev,char* string );
	
	//�������ʱ
	int (*deal_cmd_timeout)( net_dev_t* netdev,uint32_t to,int max_err,int re_msta,const char* call,uint32_t line );

	
	//����: ��λ�豸
	int (*work_rst_dev)( net_dev_t* netdev );
	
	
	//����: ��ʼ���豸
	int (*work_init_dev)( net_dev_t* netdev );
	
	//����: �������绷��
	int (*work_connect_serv)( net_dev_t* netdev,char* usr,char* pwd,char* vision );

	int (*air_work_http_file_get_size)( net_dev_t* netdev ); 
	
	int (*air_work_http_file_get_data)( net_dev_t* netdev) ;

}netdev_opt_t;


#include "./air7xx/air7xx.h"





//������������Ĺ�������?
typedef struct{
	uint8_t msta;		//��״̬
	uint8_t ssta;		//��״̬
	uint8_t connect;	//���������Ƿ��Ѿ�����
	uint8_t rec;		//����

}wk_net_t;

typedef struct{
	uint32_t file_size;			//�����ļ��ĳߴ�
	uint32_t recv_count;		//��ȡ����
	uint32_t get_flag;			//�����ļ��Ƿ���?
	uint32_t recv_size;			//������ǰ��ȡ�˶����ֽ�
	uint32_t one_percent_size;	//����һ���ٷֵ� ���ߴ�
	uint32_t stick;
	
	
}file_info_t;

typedef struct{
	uint32_t one_pack;			//���� 130�ֽ�
	uint32_t tx_standard_pack;  //��׼�� 130*7 = 910�ֽ�
	uint32_t tx_remaining_pack;	//ʣ���?
	uint32_t tx_count;			//��������
	uint32_t stpa_crc_c;		//��׼��У����
	uint32_t repa_crc_c;		//ʣ���У����?
}pack_t;

extern void network_entry( void );


#endif


