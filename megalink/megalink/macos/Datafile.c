// Datafile.c
// Ported from Datafile.cs

#include "Datafile.h"
#include "DataRecord.h"
#include "CRC32.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <ctype.h>

#define MAX_EFU_SIZE 0x700000
#define MAX_RECS 0x10000

struct Datafile {
    struct DataRecord* recs[MAX_RECS];
    int rec_num;
    int file_num;
    int dir_num;
    struct tm curtime;
};

static void scanPath(struct Datafile* df, const char* src, const char* dst, const char* path);
static void makeFromEfu(struct Datafile* df, const char* efu_path);
static void makeFromEfuData(struct Datafile* df, const unsigned char* datafile, int len);
static int read32(const unsigned char* src, int offset);
static void copy32(unsigned char* dst, int offset, int val);

struct Datafile* Datafile_new_from_paths(const char* src, const char* dst) {
    struct Datafile* df = malloc(sizeof(struct Datafile));
    df->rec_num = 0;
    df->file_num = 0;
    df->dir_num = 0;
    time_t now = time(NULL);
    df->curtime = *localtime(&now);
    scanPath(df, src, dst, src);
    return df;
}

struct Datafile* Datafile_new_from_efu(const char* efu_path) {
    struct Datafile* df = malloc(sizeof(struct Datafile));
    time_t now = time(NULL);
    df->curtime = *localtime(&now);
    makeFromEfu(df, efu_path);
    return df;
}

struct Datafile* Datafile_new_from_data(const unsigned char* datafile, int len) {
    struct Datafile* df = malloc(sizeof(struct Datafile));
    time_t now = time(NULL);
    df->curtime = *localtime(&now);
    makeFromEfuData(df, datafile, len);
    return df;
}

static void scanPath(struct Datafile* df, const char* src, const char* dst, const char* path) {
    df->recs[df->rec_num++] = DataRecord_new_dir(src, dst, path);
    df->dir_num++;
    DIR* dir = opendir(path);
    if (!dir) return;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);
        struct stat st;
        if (stat(fullpath, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                scanPath(df, src, dst, fullpath);
            } else if (S_ISREG(st.st_mode)) {
                df->recs[df->rec_num++] = DataRecord_new_file(src, dst, fullpath);
                df->file_num++;
            }
        }
    }
    closedir(dir);
}

static void makeFromEfu(struct Datafile* df, const char* efu_path) {
    FILE* f = fopen(efu_path, "rb");
    if (!f) return;
    unsigned char* datafile = malloc(MAX_EFU_SIZE);
    int len = fread(datafile, 1, MAX_EFU_SIZE, f);
    fclose(f);
    makeFromEfuData(df, datafile, len);
    free(datafile);
}

static void makeFromEfuData(struct Datafile* df, const unsigned char* datafile, int len) {
    df->dir_num = read32(datafile, 4 * 4);
    df->file_num = read32(datafile, 4 * 5);
    df->rec_num = df->dir_num + df->file_num;
    int data_start = read32(datafile, 4 * 2);
    int data_size = read32(datafile, 4 * 3);
    int data_crc = read32(datafile, 4 * 6);
    int hdr_crc = read32(datafile, 4 * 7);
    int hdr_crc_calc = CRC32_calc(0, datafile, 0, 28);
    if (hdr_crc_calc != hdr_crc) {
        printf("hdr crc error\n");
        return;
    }
    int data_crc_calc = CRC32_calc(0, datafile, data_start, data_size);
    if (data_crc_calc != data_crc) {
        printf("data crc error\n");
        return;
    }
    for (int i = 0; i < df->rec_num; i++) {
        df->recs[i] = DataRecord_new_from_efu(datafile, data_start);
        data_start += DataRecord_getRecSize(df->recs[i]);
    }
}

unsigned char* Datafile_getData(struct Datafile* df, int dev_target, int* out_len) {
    int hdr_size = 64;
    int ptr = 0;
    unsigned char* buff = malloc(MAX_EFU_SIZE);
    // dirs
    for (int i = 0; i < df->rec_num; i++) {
        if (!DataRecord_isDir(df->recs[i])) continue;
        unsigned char* rec_data = DataRecord_getRecData(df->recs[i], NULL);
        int rec_len = DataRecord_getRecSize(df->recs[i]);
        memcpy(buff + ptr, rec_data, rec_len);
        ptr += rec_len;
        free(rec_data);
    }
    // files
    for (int i = 0; i < df->rec_num; i++) {
        if (DataRecord_isDir(df->recs[i])) continue;
        unsigned char* rec_data = DataRecord_getRecData(df->recs[i], NULL);
        int rec_len = DataRecord_getRecSize(df->recs[i]);
        memcpy(buff + ptr, rec_data, rec_len);
        ptr += rec_len;
        free(rec_data);
    }
    int df_size = ptr;
    if (df_size % 16 != 0) {
        df_size = df_size / 16 * 16 + 16;
    }
    df_size += hdr_size;
    unsigned char* datafile = malloc(df_size);
    for (int i = 0; i < df_size; i++) datafile[i] = 0xff;
    int crc = CRC32_calc(0, buff, 0, ptr);
    struct tm* ct = &df->curtime;
    unsigned short date = (ct->tm_mday | (ct->tm_mon + 1) << 5 | (ct->tm_year + 1900 - 1980) << 9);
    unsigned short time = ((ct->tm_sec / 2) | (ct->tm_hour << 11) | (ct->tm_min << 5));
    ptr = 0;
    copy32(datafile, ptr, dev_target); ptr += 4;
    datafile[ptr++] = (date & 0xff);
    datafile[ptr++] = (date >> 8);
    datafile[ptr++] = (time & 0xff);
    datafile[ptr++] = (time >> 8);
    copy32(datafile, ptr, hdr_size); ptr += 4;
    copy32(datafile, ptr, df_size); ptr += 4;
    copy32(datafile, ptr, df->dir_num); ptr += 4;
    copy32(datafile, ptr, df->file_num); ptr += 4;
    copy32(datafile, ptr, crc); ptr += 4;
    crc = CRC32_calc(0, datafile, 0, ptr);
    copy32(datafile, ptr, crc); ptr += 4;
    memcpy(datafile + hdr_size, buff, df_size - hdr_size);
    free(buff);
    if (out_len) *out_len = df_size;
    return datafile;
}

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

int Datafile_getRecnum(struct Datafile* df) { return df->rec_num; }
int Datafile_getFilenum(struct Datafile* df) { return df->file_num; }
int Datafile_getDirnum(struct Datafile* df) { return df->dir_num; }

unsigned char* Datafile_getFileData(struct Datafile* df, const char* path, int* out_len) {
    char path_lc[1024];
    strncpy(path_lc, path, sizeof(path_lc)-1);
    path_lc[sizeof(path_lc)-1] = '\0';
    for (char* p = path_lc; *p; ++p) *p = tolower(*p);
    for (int i = 0; i < df->rec_num; i++) {
        char rec_path[1024];
        DataRecord_getRecName(df->recs[i], rec_path, sizeof(rec_path));
        for (char* p = rec_path; *p; ++p) *p = tolower(*p);
        if (strcmp(path_lc, rec_path) == 0) {
            return DataRecord_getFileData(df->recs[i], out_len);
        }
    }
    return NULL;
}

void Datafile_setVerStamp(unsigned char* datafile, unsigned short date) {
    int ptr = 32;
    datafile[ptr++] = (date & 0xff);
    datafile[ptr++] = (date >> 8);
}

unsigned short Datafile_getVerStamp(const unsigned char* datafile) {
    unsigned short date = 0;
    int ptr = 32;
    date |= (datafile[ptr++] << 0);
    date |= (datafile[ptr++] << 8);
    return date;
}
