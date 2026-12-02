#include "usbd_cdc_if.h"

#define CDC_TX_RING_SIZE  1024U
#define CDC_TX_CHUNK_MAX  64U

static uint8_t UserRxBufferFS[APP_RX_DATA_SIZE];
static uint8_t UserTxBufferFS[CDC_TX_CHUNK_MAX];

static uint8_t tx_ring[CDC_TX_RING_SIZE];
static volatile uint16_t tx_head = 0U;
static volatile uint16_t tx_tail = 0U;

static USBD_CDC_LineCodingTypeDef line_coding = {
  .bitrate    = 115200U,
  .format     = 0x00U,
  .paritytype = 0x00U,
  .datatype   = 0x08U
};

extern USBD_HandleTypeDef hUsbDeviceFS;

static int8_t CDC_Init_FS(void);
static int8_t CDC_DeInit_FS(void);
static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length);
static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len);
static int8_t CDC_TransmitCplt_FS(uint8_t *Buf, uint32_t *Len, uint8_t epnum);

USBD_CDC_ItfTypeDef USBD_Interface_fops_FS =
{
  CDC_Init_FS,
  CDC_DeInit_FS,
  CDC_Control_FS,
  CDC_Receive_FS,
  CDC_TransmitCplt_FS
};

static int8_t CDC_Init_FS(void)
{
  USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, 0U);
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
  return (int8_t)USBD_OK;
}

static int8_t CDC_DeInit_FS(void)
{
  return (int8_t)USBD_OK;
}

static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
  (void)length;
  switch (cmd)
  {
    case CDC_SET_LINE_CODING:
      line_coding.bitrate    = (uint32_t)(pbuf[0] | (pbuf[1] << 8) | (pbuf[2] << 16) | (pbuf[3] << 24));
      line_coding.format     = pbuf[4];
      line_coding.paritytype = pbuf[5];
      line_coding.datatype   = pbuf[6];
      break;

    case CDC_GET_LINE_CODING:
      pbuf[0] = (uint8_t)(line_coding.bitrate);
      pbuf[1] = (uint8_t)(line_coding.bitrate >> 8);
      pbuf[2] = (uint8_t)(line_coding.bitrate >> 16);
      pbuf[3] = (uint8_t)(line_coding.bitrate >> 24);
      pbuf[4] = line_coding.format;
      pbuf[5] = line_coding.paritytype;
      pbuf[6] = line_coding.datatype;
      break;

    default:
      break;
  }
  return (int8_t)USBD_OK;
}

static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len)
{
  (void)Buf;
  (void)Len;
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &UserRxBufferFS[0]);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
  return (int8_t)USBD_OK;
}

uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len)
{
  USBD_CDC_HandleTypeDef *hcdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
  if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED || hcdc == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }
  if (hcdc->TxState != 0U)
  {
    return (uint8_t)USBD_BUSY;
  }
  USBD_CDC_SetTxBuffer(&hUsbDeviceFS, Buf, Len);
  return USBD_CDC_TransmitPacket(&hUsbDeviceFS);
}

void CDC_Console_Poll(void)
{
  USBD_CDC_HandleTypeDef *hcdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
  if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED || hcdc == NULL || hcdc->TxState != 0U)
  {
    return;
  }

  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  if (tx_head == tx_tail || hcdc->TxState != 0U)
  {
    if (!primask) { __enable_irq(); }
    return;
  }

  uint16_t len = 0U;
  while (tx_tail != tx_head && len < CDC_TX_CHUNK_MAX)
  {
    UserTxBufferFS[len++] = tx_ring[tx_tail];
    tx_tail = (uint16_t)((tx_tail + 1U) % CDC_TX_RING_SIZE);
  }

  if (!primask) { __enable_irq(); }

  if (len > 0U)
  {
    USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, len);
    USBD_CDC_TransmitPacket(&hUsbDeviceFS);
  }
}

void CDC_Console_PutChar(uint8_t ch)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  uint16_t next = (uint16_t)((tx_head + 1U) % CDC_TX_RING_SIZE);
  if (next == tx_tail)
  {
    /* Drop oldest byte if host is not draining */
    tx_tail = (uint16_t)((tx_tail + 1U) % CDC_TX_RING_SIZE);
  }
  tx_ring[tx_head] = ch;
  tx_head = next;

  if (!primask) { __enable_irq(); }

  if (ch == '\n')
  {
    CDC_Console_Poll();
  }
}

static int8_t CDC_TransmitCplt_FS(uint8_t *Buf, uint32_t *Len, uint8_t epnum)
{
  (void)Buf;
  (void)Len;
  (void)epnum;
  CDC_Console_Poll();
  return (int8_t)USBD_OK;
}
