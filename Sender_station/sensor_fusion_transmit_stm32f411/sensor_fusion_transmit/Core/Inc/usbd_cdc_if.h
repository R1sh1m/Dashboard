#ifndef __USBD_CDC_IF_H
#define __USBD_CDC_IF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_cdc.h"

#define APP_RX_DATA_SIZE  256U
#define APP_TX_DATA_SIZE  256U

extern USBD_CDC_ItfTypeDef USBD_Interface_fops_FS;

uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);
void CDC_Console_PutChar(uint8_t ch);
void CDC_Console_Poll(void);

#ifdef __cplusplus
}
#endif

#endif /* __USBD_CDC_IF_H */
