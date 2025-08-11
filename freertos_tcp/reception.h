#ifndef __reception_h__
#define __reception_h__

#ifdef __cplusplus
extern "C" {
#endif

// Includes---------------------------------------------------------------------------------//
#include "main.h"

//Prototypes---------------------------------------------------------------------------------//
void create_UDPQueue  ( void);
void create_xTimers  ( void);
void udp_tread  (void const *argument);
void parse_UDPgetmsg (void const *argument);

#ifdef __cplusplus
}
#endif

#endif