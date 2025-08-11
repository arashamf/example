
#ifndef __TYPEDEF_H__
#define __TYPEDEF_H__

#ifdef __cplusplus
extern "C" {
#endif

// Includes -----------------------------------------------------------------//
#include "main.h"

//Defines ------------------------------------------------------------------//
#define OFF                 0
#define ON                  1
#define COM_READ            0
#define COM_WRITE           1
#define SYNCHALFCHAR   0x81FF

//Exported types ----------------------------------------------------------//

#pragma pack(1)

typedef struct 
{
    uint16_t start_msg;
    uint8_t comm;
    uint8_t dummy;
    uint32_t addr;
    uint32_t value;
    uint32_t number;
} protodata_t;

typedef struct 
{
	union
	{
        protodata_t protodata;
		uint8_t rawbytes[16];
	} msg;

	uint8_t status;	
	
}UDP_MSG_t;

#pragma pack()

#ifdef __cplusplus
}
#endif

#endif 