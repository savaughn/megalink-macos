// DataRecord.h
#ifndef DATARECORD_H
#define DATARECORD_H

#include <stdint.h>
#include <time.h>

struct DataRecord {
    int is_dir;
    unsigned char* data;
    int data_len;
    char name[1024];
    struct tm ftime;
};

struct DataRecord* DataRecord_new_dir(const char* src, const char* dst, const char* path);
struct DataRecord* DataRecord_new_file(const char* src, const char* dst, const char* path);
struct DataRecord* DataRecord_new_from_efu(const unsigned char* datafile, int offset);
int DataRecord_isDir(struct DataRecord* rec);
void DataRecord_getRecName(struct DataRecord* rec, char* out, int outlen);
int DataRecord_getRecSize(struct DataRecord* rec);
unsigned char* DataRecord_getRecData(struct DataRecord* rec, int* out_len);
unsigned char* DataRecord_getFileData(struct DataRecord* rec, int* out_len);

uint32_t CRC32_calc(uint32_t crc_base, const uint8_t* data, int offset, int len);

#endif // DATARECORD_H
