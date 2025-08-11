// Includes---------------------------------------------------------------------------------//
#include "reception.h"
#include "typedef.h"
#include "FreeRTOS_Sockets.h" 
#include "queue.h"
#include "timers.h"

//Defines------------------------------------------------------------------------------------//
#define UDP_PORT                7777
#define REQ_ASK                 0x01
#define REPLY_ASK               0x02
#define MAX_NUMB_UDP_BUFF       0x0F
#define GET_ANSWER              0x00
#define NOT_ANSWER              0x01

//variables----------------------------------------------------------------------------------//
uint8_t getBuffer[20];  
uint8_t putBuffer[20];  

struct freertos_sockaddr xSourceAddress;  //freertos_sockaddr structure that will be set to contain the IP address and port number of the socket that sent the data just received
socklen_t xAddressLength = sizeof(xSourceAddress);  //Not currently used, but should be set to sizeof( struct freertos_sockaddr ) to ensure future compatibility

UDP_MSG_t UDP_getMSG = {0};
size_t lenght_msg = sizeof (UDP_getMSG.msg.rawbytes);
UDP_MSG_t UDP_putMSG[MAX_NUMB_UDP_BUFF] = {0};

QueueHandle_t xQueueGetUDPmsg;
QueueHandle_t xQueuePutUDPmsg;
TimerHandle_t xTimerWait;

volatile uint8_t flag_Timeout = ON;

//Prototypes---------------------------------------------------------------------------------//
void vTIMWaitCallback( TimerHandle_t xTimer );
static int32_t vDatadReceive( Socket_t xSocket, uint8_t * Buff, size_t Buff_lenght )  ;
static int32_t vDatadTransmit( Socket_t xSocket, uint8_t * Buff, size_t Buff_lenght )  ;
static uint32_t reg_read (uint32_t addr);
static uint32_t reg_write (uint32_t addr, uint32_t value);

//-------------------------------------------------------------------------------------------//
void create_UDPQueue  ( void)
{
    xQueueGetUDPmsg = xQueueCreate( 2, sizeof(getBuffer) );
    xQueuePutUDPmsg = xQueueCreate( 5, sizeof(UDP_MSG_t*));
}

//-------------------------------------------------------------------------------------------//
void create_xTimers  ( void)
{
    xTimerWait = xTimerCreate("TIM_WAIT_UDP_ANSWER", 10, pdFALSE, (void *) 0, vTIMWaitCallback);
}

//-------------------------------------------------------------------------------------------//
void udp_tread (void const *argument)
{  
    UDP_MSG_t * handle_UDPmsg_answer = NULL;
    Socket_t xSocket;  //Variable to hold the created socket
    struct freertos_sockaddr xBindAddress;  
    xSocket = FreeRTOS_socket( FREERTOS_AF_INET,  FREERTOS_SOCK_DGRAM,  FREERTOS_IPPROTO_UDP );  //Create a **UDP** socket 
    
    if( xSocket != FREERTOS_INVALID_SOCKET )  //Check the socket was created successfully
    {  
        if( FreeRTOS_bind( xSocket, &xBindAddress, sizeof( &xBindAddress ) ) == 0 )  //If the bind was successful then 0 is returned 
        {
            while (1)
            {
               if ((vDatadReceive( xSocket, getBuffer, lenght_msg)) > 0 )
               {                    
                    putBuffer[0] = REQ_ASK;
                    vDatadTransmit( xSocket, putBuffer,  1) ;

                    if( xQueueSend( xQueueGetUDPmsg, getBuffer, (TickType_t)10 ) != pdPASS ); //отправка полученных данных в очередь

                    if( xQueueReceive( xQueuePutUDPmsg, handle_UDPmsg_answer,  (TickType_t )20 ) == pdPASS ) //ожидание подготовленного ответного сообщения
                    {
                        if (handle_UDPmsg_answer != NULL)
                        {
                            memcpy(putBuffer, handle_UDPmsg_answer->msg.rawbytes, lenght_msg); //копирование данных в буффер для отправки
                            while (1)
                            {
                                if (flag_Timeout == ON) //проверка флага таймаута
                                {
                                    vDatadTransmit( xSocket, putBuffer, lenght_msg); //отправка (повторная) ответного сообщения
                                    flag_Timeout = OFF; //сброс флага таймаута
                                    xTimerStart(xTimerWait, (TickType_t )10); //запуск программного таймера установки флага таймаута
                                }
                                if ((vDatadReceive( xSocket, getBuffer, lenght_msg)) > 0 ) //если данные получены
                                {
                                    if (putBuffer[0] == REPLY_ASK) //пришел ответный признак REPLY_ASK
                                    {
                                        xTimerStop(xTimerWait, (TickType_t )5); //остановка таймера
                                        flag_Timeout = ON; //установка флага таймаута
                                        handle_UDPmsg_answer->status = GET_ANSWER; //установка в массиве структур признака доставки сообщения
                                        handle_UDPmsg_answer = NULL;
                                        break; //выход из цикла
                                    }
                                }
                            }
                        }

                    }
               }
                vTaskDelay (5);
            }
        }        
        else
        {
            FreeRTOS_closesocket( xSocket);
            return; 
        }
    }  
} 

//-------------------------------------------------------------------------------------------//
void parse_UDPgetmsg (void const *argument)
{
    protodata_t * protoHandle = NULL;
    uint32_t buff_value = 0;
    uint32_t pack_number;
    uint32_t reg_adress;

    while (1)
    {
        if(xQueueGetUDPmsg != NULL )
        {
            if( xQueueReceive( xQueueGetUDPmsg, getBuffer,  (TickType_t )10 ) == pdPASS )
            {
                if (((uint16_t)getBuffer[0] | ((uint16_t)getBuffer[1]<<8)) == SYNCHALFCHAR) //если первое полуслово это константа 0x81FF
                {
                    memcpy(UDP_getMSG.msg.rawbytes, getBuffer, lenght_msg); //копирование из буфера приёма getBuffer в структуру UDP_MSG
                    protoHandle = &UDP_getMSG.msg.protodata; //указатель на структуру для сокращения записи
                    reg_adress = protoHandle->addr; //чтение адреса регистра
                    pack_number = protoHandle->number; //чтение номера пакета
                    if (protoHandle->comm == COM_WRITE)  //если пришла команда записи в регистр
                    {               
                        buff_value = protoHandle->value;
                        reg_write (reg_adress, buff_value);    
                    }
                    else 
                    {
                        if (protoHandle->comm == COM_READ) {    //если пришла команда чтения регистра
                            buff_value = reg_read (reg_adress);
                        }
                    }

                    if ((protoHandle->comm == COM_READ) || (protoHandle->comm == COM_WRITE))
                    {
                        for (uint8_t count = 0; count < MAX_NUMB_UDP_BUFF; count++)
                        {
                            if ((UDP_putMSG[count].status) == GET_ANSWER) //поиск ненужной структуры в массиве
                            {
                                protoHandle = &UDP_putMSG[count].msg.protodata; //указатель на структуру для сокращения записи
                                protoHandle->addr = reg_adress; //запись в стркуктуру ответного сообщения всех полученных данных
                                protoHandle->value = buff_value;
                                protoHandle->number = (++pack_number); //инкремент номера пакета
                                UDP_putMSG[count].status = NOT_ANSWER;  //установка статуса ответного сообщения - не доставлено
                                if( xQueueSend( xQueuePutUDPmsg, &UDP_putMSG[count], (TickType_t)10 ) != pdPASS ); //отпрака в очередь указателя на ответное сообщение
                                break;   
                            }                            
                        }
                    }
                }
            }
            
        }
        else
        {
             vTaskDelay(5);
        }
    }
}

//-------------------------------------------------------------------------------------------//
void vTIMWaitCallback( TimerHandle_t xTimer )
{
    flag_Timeout = ON;
}

//-------------------------------------------------------------------------------------------//
static int32_t vDatadReceive( Socket_t xSocket, uint8_t * Buff, size_t Buff_lenght )  
{  

    int32_t StatusReturn = 0;   
    StatusReturn = FreeRTOS_recvfrom( xSocket,  Buff,  Buff_lenght,  0,  &xSourceAddress,  &xAddressLength  );  
    return StatusReturn;
}  

//-------------------------------------------------------------------------------------------//
static int32_t vDatadTransmit( Socket_t xSocket, uint8_t * Buff, size_t Buff_lenght )  
{  
    int32_t StatusReturn = 0;  
    StatusReturn = FreeRTOS_sendto( xSocket, Buff,  Buff_lenght , 0,  &xSourceAddress, xAddressLength);  
    return StatusReturn;
}

//-------------------------------------------------------------------------------------------//
static uint32_t reg_read (uint32_t addr)
{
    
  return (uint32_t)(READ_REG(*((uint32_t *)addr)) & 0xFFFF);
}

//-------------------------------------------------------------------------------------------//
static uint32_t reg_write (uint32_t addr, uint32_t value)
{
    WRITE_REG((*((uint32_t *)addr)), (value & 0xFFFF));
    return 1;
}
