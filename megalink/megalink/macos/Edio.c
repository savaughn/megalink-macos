// Edio.c
// Complete implementation for Edio

#include "Edio.h"

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Edio {
	int fd; // serial port file descriptor
	char port_name[256];
	unsigned char force_rst;
};

struct Edio* Edio_new(const char* port_name) {
	struct Edio* edio = malloc(sizeof(struct Edio));
	strncpy(edio->port_name, port_name, sizeof(edio->port_name)-1);
	edio->port_name[sizeof(edio->port_name)-1] = 0;
	edio->fd = open(port_name, O_RDWR | O_NOCTTY | O_SYNC);
	if (edio->fd < 0) {
		perror("open serial port");
		free(edio);
		return NULL;
	}
	struct termios tty;
	memset(&tty, 0, sizeof tty);
	if (tcgetattr(edio->fd, &tty) != 0) {
		perror("tcgetattr");
		close(edio->fd);
		free(edio);
		return NULL;
	}
	cfsetospeed(&tty, B115200);
	cfsetispeed(&tty, B115200);
	tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
	tty.c_iflag &= ~IGNBRK;
	tty.c_lflag = 0;
	tty.c_oflag = 0;
	tty.c_cc[VMIN]  = 1;
	tty.c_cc[VTIME] = 5;
	tty.c_iflag &= ~(IXON|IXOFF|IXANY);
	tty.c_cflag |= (CLOCAL | CREAD);
	tty.c_cflag &= ~(PARENB | PARODD);
	tty.c_cflag &= ~CSTOPB;
	tty.c_cflag &= ~CRTSCTS;
	if (tcsetattr(edio->fd, TCSANOW, &tty) != 0) {
		perror("tcsetattr");
		close(edio->fd);
		free(edio);
		return NULL;
	}
	edio->force_rst = EDIO_HOST_RST_OFF;
	return edio;
}

void Edio_delete(struct Edio* edio) {
	if (edio) {
		if (edio->fd >= 0) close(edio->fd);
		free(edio);
	}
}

// Serial helpers
static int edio_write(struct Edio* edio, const void* buf, size_t len) {
	return write(edio->fd, buf, len);
}
static int edio_read(struct Edio* edio, void* buf, size_t len) {
	return read(edio->fd, buf, len);
}

// Example: tx8, rx8
void Edio_tx8(struct Edio* edio, unsigned char val) {
	edio_write(edio, &val, 1);
}
int Edio_rx8(void* edio_ptr) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	unsigned char val = 0;
	if (edio_read(edio, &val, 1) == 1) return val;
	return -1;
}

// Example: tx32, rx32
void Edio_tx32(struct Edio* edio, int val) {
	unsigned char buff[4];
	buff[0] = (val >> 24) & 0xFF;
	buff[1] = (val >> 16) & 0xFF;
	buff[2] = (val >> 8) & 0xFF;
	buff[3] = val & 0xFF;
	edio_write(edio, buff, 4);
}
int Edio_rx32(void* edio_ptr) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	unsigned char buff[4];
	if (edio_read(edio, buff, 4) == 4) {
		return buff[3] | (buff[2] << 8) | (buff[1] << 16) | (buff[0] << 24);
	}
	return -1;
}

// Example: txData
void Edio_txData(struct Edio* edio, const unsigned char* buff, int offset, int len) {
	edio_write(edio, buff + offset, len);
}

// Example: rxData
void Edio_rxData(struct Edio* edio, unsigned char* buff, int offset, int len) {
	int got = 0;
	while (got < len) {
		int r = edio_read(edio, buff + offset + got, len - got);
		if (r <= 0) break;
		got += r;
	}
}

// Example: txString
void Edio_txString(struct Edio* edio, const char* str) {
	int len = strlen(str);
	Edio_tx16(edio, len);
	edio_write(edio, str, len);
}

void Edio_tx16(struct Edio* edio, unsigned short val) {
	unsigned char buff[2];
	buff[0] = (val >> 8) & 0xFF;
	buff[1] = val & 0xFF;
	edio_write(edio, buff, 2);
}
unsigned short Edio_rx16(struct Edio* edio) {
	unsigned char buff[2];
	if (edio_read(edio, buff, 2) == 2) {
		return (buff[1] | (buff[0] << 8));
	}
	return 0;
}

// Protocol helpers
static void edio_txCMD(struct Edio* edio, unsigned char cmd_code) {
	unsigned char cmd[4];
	cmd[0] = '+';
	cmd[1] = '+' ^ 0xff;
	cmd[2] = cmd_code;
	cmd[3] = cmd_code ^ 0xff;
	edio_write(edio, cmd, 4);
}

int edio_getStatus(struct Edio* edio) {
	unsigned char resp[2];
	edio_txCMD(edio, EDIO_CMD_STATUS);
	if (edio_read(edio, resp, 2) != 2) return -1;
	if (resp[0] != EDIO_STATUS_KEY_OLD && resp[0] != EDIO_STATUS_KEY) {
		fprintf(stderr, "unexpected status response: %02X %02X\n", resp[0], resp[1]);
		return -1;
	}
	return resp[1];
}

static void edio_checkStatus(struct Edio* edio) {
	int resp = edio_getStatus(edio);
	if (resp != 0) {
		fprintf(stderr, "operation error: %02X\n", resp);
	}
}

static void edio_txDataACK(struct Edio* edio, const unsigned char* buff, int offset, int len) {
	while (len > 0) {
		unsigned char resp;
		if (edio_read(edio, &resp, 1) != 1) break;
		if (resp != 0) {
			fprintf(stderr, "tx ack error: %02X\n", resp);
			break;
		}
		int block = EDIO_ACK_BLOCK_SIZE;
		if (block > len) block = len;
		edio_write(edio, buff + offset, block);
		len -= block;
		offset += block;
	}
}

static char* edio_rxString(struct Edio* edio) {
	unsigned short len = Edio_rx16(edio);
	if (len == 0 || len > 4096) return NULL;
	char* str = malloc(len + 1);
	if (!str) return NULL;
	edio_read(edio, (unsigned char*)str, len);
	str[len] = 0;
	return str;
}

static struct EdioFileInfo edio_rxFileInfo(struct Edio* edio) {
	struct EdioFileInfo info = {0};
	info.size = Edio_rx32(edio);
	info.date = Edio_rx16(edio);
	info.time = Edio_rx16(edio);
	info.attrib = (unsigned char)Edio_rx8(edio);
	char* name = edio_rxString(edio);
	if (name) {
		strncpy(info.name, name, sizeof(info.name)-1);
		free(name);
	}
	return info;
}

// fileInfo
struct EdioFileInfo Edio_fileInfo(void* edio_ptr, const char* path) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	struct EdioFileInfo info = {0};
	edio_txCMD(edio, EDIO_CMD_F_FINFO);
	Edio_txString(edio, path);
	unsigned char resp = (unsigned char)Edio_rx8(edio);
	if (resp != 0) {
		fprintf(stderr, "file access error: %02X\n", resp);
		return info;
	}
	return edio_rxFileInfo(edio);
}

// fileOpen
void Edio_fileOpen(void* edio_ptr, const char* path, int mode) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	edio_txCMD(edio, EDIO_CMD_F_FOPN);
	Edio_tx8(edio, (unsigned char)mode);
	Edio_txString(edio, path);
	edio_checkStatus(edio);
}

// fileRead
void Edio_fileRead(void* edio_ptr, unsigned char* buf, int offset, size_t len) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	edio_txCMD(edio, EDIO_CMD_F_FRD);
	Edio_tx32(edio, (int)len);
	
	while (len > 0) {
		int block = 4096;
		if (block > (int)len) block = (int)len;
		unsigned char resp = (unsigned char)Edio_rx8(edio);
		if (resp != 0) {
			fprintf(stderr, "file read error: %02X\n", resp);
			break;
		}
		edio_read(edio, buf + offset, block);
		offset += block;
		len -= block;
	}
}

// fileWrite
void Edio_fileWrite(void* edio_ptr, const unsigned char* buf, int offset, size_t len) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	edio_txCMD(edio, EDIO_CMD_F_FWR);
	Edio_tx32(edio, (int)len);
	edio_txDataACK(edio, buf, offset, (int)len);
	edio_checkStatus(edio);
}

// fileClose
void Edio_fileClose(void* edio_ptr) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	edio_txCMD(edio, EDIO_CMD_F_FCLOSE);
	edio_checkStatus(edio);
}

// dirMake
void Edio_dirMake(void* edio_ptr, const char* path) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	edio_txCMD(edio, EDIO_CMD_F_DIR_MK);
	Edio_txString(edio, path);
	int resp = edio_getStatus(edio);
	// Ignore error 8 (already exists)
	if (resp != 0 && resp != 8) {
		fprintf(stderr, "dirMake error: %02X\n", resp);
	}
}

// hostReset
void Edio_hostReset(void* edio_ptr, int mode) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	unsigned char rst = (unsigned char)mode;
	if (edio->force_rst != EDIO_HOST_RST_OFF && rst != EDIO_HOST_RST_OFF) {
		rst = edio->force_rst;
	}
	edio_txCMD(edio, EDIO_CMD_HOST_RST);
	Edio_tx8(edio, rst);
}

// memWR
void Edio_memWR(void* edio_ptr, int addr, const unsigned char* data, int offset, size_t len) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	if (len == 0) return;
	edio_txCMD(edio, EDIO_CMD_MEM_WR);
	Edio_tx32(edio, addr);
	Edio_tx32(edio, (int)len);
	Edio_tx8(edio, 0); // exec flag
	edio_write(edio, data + offset, len);
}

// memRD
void Edio_memRD(void* edio_ptr, int addr, unsigned char* buf, int offset, size_t len) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	if (len == 0) return;
	edio_txCMD(edio, EDIO_CMD_MEM_RD);
	Edio_tx32(edio, addr);
	Edio_tx32(edio, (int)len);
	Edio_tx8(edio, 0); // exec flag
	edio_read(edio, buf + offset, len);
}

// fifoWR
void Edio_fifoWR(void* edio_ptr, const char* cmd) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	size_t len = strlen(cmd);
	Edio_memWR(edio, EDIO_ADDR_FIFO, (const unsigned char*)cmd, 0, len);
}

// fifoTX32
void Edio_fifoTX32(void* edio_ptr, int val) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	unsigned char buff[4];
	buff[0] = (val >> 24) & 0xFF;
	buff[1] = (val >> 16) & 0xFF;
	buff[2] = (val >> 8) & 0xFF;
	buff[3] = val & 0xFF;
	Edio_memWR(edio, EDIO_ADDR_FIFO, buff, 0, 4);
}

// fifoTxString
void Edio_fifoTxString(void* edio_ptr, const char* str) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	size_t len = strlen(str);
	unsigned char len_bytes[2];
	len_bytes[0] = (len >> 8) & 0xFF;
	len_bytes[1] = len & 0xFF;
	Edio_memWR(edio, EDIO_ADDR_FIFO, len_bytes, 0, 2);
	Edio_memWR(edio, EDIO_ADDR_FIFO, (const unsigned char*)str, 0, len);
}

// configReset
void Edio_configReset(void* edio_ptr) {
	struct Edio* edio = (struct Edio*)edio_ptr;
	unsigned char buff[256] = {0};
	Edio_memWR(edio, EDIO_ADDR_CFG, buff, 0, sizeof(buff));
}