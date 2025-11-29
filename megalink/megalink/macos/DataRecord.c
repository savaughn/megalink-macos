// DataRecord.c
// Ported from DataRecord.cs

#include "DataRecord.h"
#include "CRC32.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static void copy32(unsigned char* dst, int offset, int val) {
    dst[offset++] = (val >> 0) & 0xff;
    dst[offset++] = (val >> 8) & 0xff;
    dst[offset++] = (val >> 16) & 0xff;
    dst[offset++] = (val >> 24) & 0xff;
}

static int read32(const unsigned char* src, int offset) {
    int val = 0;
    offset += 3;
    for (int i = 0; i < 4; i++) {
        val <<= 8;
        val |= src[offset--];
    }
    return val;
}

static struct tm getDateTime(unsigned short date, unsigned short time) {
    struct tm dt = {0};
    dt.tm_mday = date & 31;
    dt.tm_mon = ((date >> 5) & 15) - 1;
    dt.tm_year = (date >> 9) + 1980 - 1900;
    dt.tm_hour = time >> 11;
    dt.tm_min = (time >> 5) & 0x3F;
    dt.tm_sec = (time & 0x1F) * 2;
    return dt;
}

struct DataRecord* DataRecord_new_dir(const char* src, const char* dst, const char* path) {
    struct DataRecord* rec = malloc(sizeof(struct DataRecord));
    rec->is_dir = 1;
    rec->data = NULL;
    rec->data_len = 0;
    struct stat st;
    stat(path, &st);
    rec->ftime = *localtime(&st.st_ctime);
    snprintf(rec->name, sizeof(rec->name), "%s", path);
    // Replace src with dst in name
    if (strncmp(rec->name, src, strlen(src)) == 0) {
        memmove(rec->name, dst, strlen(dst));
        strcat(rec->name, path + strlen(src));
    }
    for (char* p = rec->name; *p; ++p) if (*p == '\\') *p = '/';
    return rec;
}

struct DataRecord* DataRecord_new_file(const char* src, const char* dst, const char* path) {
    struct DataRecord* rec = malloc(sizeof(struct DataRecord));
    rec->is_dir = 0;
    struct stat st;
    stat(path, &st);
    rec->data_len = st.st_size;
    rec->data = malloc(rec->data_len);
    FILE* f = fopen(path, "rb");
    fread(rec->data, 1, rec->data_len, f);
    fclose(f);
    rec->ftime = *localtime(&st.st_mtime);
    snprintf(rec->name, sizeof(rec->name), "%s", path);
    if (strncmp(rec->name, src, strlen(src)) == 0) {
        memmove(rec->name, dst, strlen(dst));
        strcat(rec->name, path + strlen(src));
    }
    for (char* p = rec->name; *p; ++p) if (*p == '\\') *p = '/';
    return rec;
}

struct DataRecord* DataRecord_new_from_efu(const unsigned char* datafile, int offset) {
    struct DataRecord* rec = malloc(sizeof(struct DataRecord));
    int idx = offset;
    rec->is_dir = datafile[idx++] == 0 ? 0 : 1;
    unsigned char path_len = datafile[idx++];
    idx += 2;
    unsigned short date = (datafile[idx++] << 0);
    date |= (datafile[idx++] << 8);
    unsigned short time = (datafile[idx++] << 0);
    time |= (datafile[idx++] << 8);
    int data_len = read32(datafile, idx); idx += 4;
    int crc = read32(datafile, idx); idx += 4;
    unsigned char* fname = malloc(path_len+1);
    memcpy(fname, datafile + idx, path_len);
    fname[path_len] = 0;
    idx += path_len;
    int crc_calc = CRC32_calc(0, datafile, idx, data_len);
    if (crc_calc != crc) {
        printf("rec crc error\n");
    }
    rec->data_len = data_len;
    rec->data = malloc(data_len);
    memcpy(rec->data, datafile + idx, data_len);
    rec->ftime = getDateTime(date, time);
    snprintf(rec->name, sizeof(rec->name), "%s", fname);
    free(fname);
    return rec;
}

int DataRecord_isDir(struct DataRecord* rec) { return rec->is_dir; }

void DataRecord_getRecName(struct DataRecord* rec, char* out, int outlen) {
    strncpy(out, rec->name, outlen-1);
    out[outlen-1] = '\0';
}

int DataRecord_getRecSize(struct DataRecord* rec) {
    int fname_len = strlen(rec->name);
    int hdr_size = 4 + 1 + 1 + 2 + 4 + 4;
    return hdr_size + fname_len + rec->data_len;
}

unsigned char* DataRecord_getRecData(struct DataRecord* rec, int* out_len) {
    int fname_len = strlen(rec->name);
    unsigned char path_len = (unsigned char)fname_len;
    unsigned short date = (rec->ftime.tm_mday | ((rec->ftime.tm_mon + 1) << 5) | ((rec->ftime.tm_year + 1900 - 1980) << 9));
    unsigned short time = ((rec->ftime.tm_sec / 2) | (rec->ftime.tm_hour << 11) | (rec->ftime.tm_min << 5));
    int size = DataRecord_getRecSize(rec);
    unsigned char* buff = malloc(size);
    int ptr = 0;
    buff[ptr++] = (rec->is_dir ? 1 : 0);
    buff[ptr++] = path_len;
    buff[ptr++] = 0;
    buff[ptr++] = 0;
    buff[ptr++] = (date & 0xff);
    buff[ptr++] = (date >> 8);
    buff[ptr++] = (time & 0xff);
    buff[ptr++] = (time >> 8);
    copy32(buff, ptr, rec->data_len); ptr += 4;
    int crc = CRC32_calc(0, rec->data, 0, rec->data_len);
    copy32(buff, ptr, crc); ptr += 4;
    memcpy(buff + ptr, rec->name, fname_len); ptr += fname_len;
    memcpy(buff + ptr, rec->data, rec->data_len); ptr += rec->data_len;
    if (out_len) *out_len = size;
    return buff;
}

unsigned char* DataRecord_getFileData(struct DataRecord* rec, int* out_len) {
    if (out_len) *out_len = rec->data_len;
    return rec->data;
}
