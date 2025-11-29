// Edio.h
// Stub header for Edio

#ifndef EDIO_H
#define EDIO_H

struct Edio;

// Edio constants (ported from Edio.cs)
#define EDIO_DEVID_MEGAPRO 0x18
#define EDIO_DEVID_MEGACORE 0x25

#define EDIO_STATUS_KEY_OLD 0xA5
#define EDIO_STATUS_KEY 0x5A
#define EDIO_PROTOCOL_ID 0x05

#define EDIO_ACK_BLOCK_SIZE 1024

#define EDIO_MAX_ROM_SIZE 0xF80000

#define EDIO_ADDR_ROM 0x0000000
#define EDIO_ADDR_SRAM 0x1000000
#define EDIO_ADDR_BRAM 0x1080000
#define EDIO_ADDR_CFG 0x1800000
#define EDIO_ADDR_SSR 0x1802000
#define EDIO_ADDR_FIFO 0x1810000

#define EDIO_SIZE_ROMX 0x1000000
#define EDIO_SIZE_SRAM 0x80000
#define EDIO_SIZE_BRAM 0x80000

#define EDIO_ADDR_FLA_MENU 0x00000
#define EDIO_ADDR_FLA_FPGA 0x40000
#define EDIO_ADDR_FLA_ICOR 0x80000

#define EDIO_FAT_READ 0x01
#define EDIO_FAT_WRITE 0x02
#define EDIO_FAT_OPEN_EXISTING 0x00
#define EDIO_FAT_CREATE_NEW 0x04
#define EDIO_FAT_CREATE_ALWAYS 0x08
#define EDIO_FAT_OPEN_ALWAYS 0x10
#define EDIO_FAT_OPEN_APPEND 0x30

#define EDIO_HOST_RST_OFF 0
#define EDIO_HOST_RST_SOFT 1
#define EDIO_HOST_RST_HARD 2

// Command codes
#define EDIO_CMD_STATUS 0x10
#define EDIO_CMD_GET_MODE 0x11
#define EDIO_CMD_IO_RST 0x12
#define EDIO_CMD_GET_VDC 0x13
#define EDIO_CMD_RTC_GET 0x14
#define EDIO_CMD_RTC_SET 0x15
#define EDIO_CMD_FLA_RD 0x16
#define EDIO_CMD_FLA_WR 0x17
#define EDIO_CMD_FLA_WR_SDC 0x18
#define EDIO_CMD_MEM_RD 0x19
#define EDIO_CMD_MEM_WR 0x1A
#define EDIO_CMD_MEM_SET 0x1B
#define EDIO_CMD_MEM_TST 0x1C
#define EDIO_CMD_MEM_CRC 0x1D
#define EDIO_CMD_FPG_USB 0x1E
#define EDIO_CMD_FPG_SDC 0x1F
#define EDIO_CMD_FPG_FLA 0x20
#define EDIO_CMD_RTC_CAL 0x21
#define EDIO_CMD_USB_WR 0x22
#define EDIO_CMD_FIFO_WR 0x23
#define EDIO_CMD_UART_WR 0x24
#define EDIO_CMD_REINIT 0x25
#define EDIO_CMD_SYS_INF 0x26
#define EDIO_CMD_GAME_CTR 0x27
#define EDIO_CMD_UPD_EXEC 0x28
#define EDIO_CMD_HOST_RST 0x29
#define EDIO_CMD_STATUS2 0x40
#define EDIO_CMD_DISK_INIT 0xC0
#define EDIO_CMD_DISK_RD 0xC1
#define EDIO_CMD_DISK_WR 0xC2
#define EDIO_CMD_F_DIR_OPN 0xC3
#define EDIO_CMD_F_DIR_RD 0xC4
#define EDIO_CMD_F_DIR_LD 0xC5
#define EDIO_CMD_F_DIR_SIZE 0xC6
#define EDIO_CMD_F_DIR_PATH 0xC7
#define EDIO_CMD_F_DIR_GET 0xC8
#define EDIO_CMD_F_FOPN 0xC9
#define EDIO_CMD_F_FRD 0xCA
#define EDIO_CMD_F_FRD_MEM 0xCB
#define EDIO_CMD_F_FWR 0xCC
#define EDIO_CMD_F_FWR_MEM 0xCD
#define EDIO_CMD_F_FCLOSE 0xCE
#define EDIO_CMD_F_FPTR 0xCF
#define EDIO_CMD_F_FINFO 0xD0
#define EDIO_CMD_F_FCRC 0xD1
#define EDIO_CMD_F_DIR_MK 0xD2
#define EDIO_CMD_F_DEL 0xD3
#define EDIO_CMD_USB_RECOV 0xF0
#define EDIO_CMD_RUN_APP 0xF1

#include <stddef.h>
#include <stdint.h>

struct EdioFileInfo {
	char name[256];
	int size;
	uint16_t date;
	uint16_t time;
	uint8_t attrib;
};

struct Vdc {
	uint16_t v50;
	uint16_t v25;
	uint16_t v12;
	uint16_t vbt;
};

// Edio API
struct Edio* Edio_new(const char* port_name);
void Edio_delete(struct Edio* edio);
int edio_getStatus(struct Edio* edio);

struct EdioFileInfo Edio_fileInfo(void* edio, const char* path);
void Edio_fileOpen(void* edio, const char* path, int mode);
void Edio_fileRead(void* edio, unsigned char* buf, int offset, size_t len);
void Edio_fileWrite(void* edio, const unsigned char* buf, int offset, size_t len);
void Edio_fileClose(void* edio);
void Edio_dirMake(void* edio, const char* path);
void Edio_hostReset(void* edio, int mode);
void Edio_memWR(void* edio, int addr, const unsigned char* data, int offset, size_t len);
void Edio_memRD(void* edio, int addr, unsigned char* buf, int offset, size_t len);
int Edio_rx8(void* edio);
void Edio_fifoWR(void* edio, const char* cmd);
void Edio_fifoTX32(void* edio, int val);
void Edio_fifoTxString(void* edio, const char* str);
void Edio_configReset(void* edio);
int Edio_rx32(void* edio);

// Additional helpers
void Edio_tx8(struct Edio* edio, unsigned char val);
void Edio_tx16(struct Edio* edio, unsigned short val);
unsigned short Edio_rx16(struct Edio* edio);
void Edio_tx32(struct Edio* edio, int val);
void Edio_txData(struct Edio* edio, const unsigned char* buff, int offset, int len);
void Edio_rxData(struct Edio* edio, unsigned char* buff, int offset, int len);
void Edio_txString(struct Edio* edio, const char* str);

#endif // EDIO_H
