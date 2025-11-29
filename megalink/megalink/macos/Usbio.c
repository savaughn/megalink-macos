// Usbio.c
// Ported from Usbio.cs

#include "Usbio.h"
#include "Edio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

struct Usbio {
    void* edio;
};

struct Usbio* Usbio_new(void* edio) {
    struct Usbio* usb = malloc(sizeof(struct Usbio));
    usb->edio = edio;
    return usb;
}

void Usbio_copyFile(struct Usbio* usb, const char* src, const char* dst) {
    // Trim src and dst
    char src_buf[1024], dst_buf[1024];
    snprintf(src_buf, sizeof(src_buf), "%s", src);
    snprintf(dst_buf, sizeof(dst_buf), "%s", dst);
    // Remove leading/trailing whitespace
    char *src_trim = src_buf, *dst_trim = dst_buf;
    while (*src_trim == ' ' || *src_trim == '\t') src_trim++;
    while (*dst_trim == ' ' || *dst_trim == '\t') dst_trim++;
    size_t src_len = strlen(src_trim);
    size_t dst_len = strlen(dst_trim);
    while (src_len > 0 && (src_trim[src_len-1] == ' ' || src_trim[src_len-1] == '\t')) src_trim[--src_len] = 0;
    while (dst_len > 0 && (dst_trim[dst_len-1] == ' ' || dst_trim[dst_len-1] == '\t')) dst_trim[--dst_len] = 0;

    struct stat st;
    if (stat(src_trim, &st) == 0 && S_ISDIR(st.st_mode)) {
        Usbio_copyFolder(usb, src_trim, dst_trim);
        return;
    }

    // If dst ends with /, append filename
    if (dst_trim[dst_len-1] == '/' || dst_trim[dst_len-1] == '\\') {
        char filename[256];
        const char *slash = strrchr(src_trim, '/');
        if (!slash) slash = strrchr(src_trim, '\\');
        snprintf(filename, sizeof(filename), "%s", slash ? slash+1 : src_trim);
        strncat(dst_trim, filename, sizeof(dst_buf) - strlen(dst_trim) - 1);
    }

    printf("copy file: %s to %s\n", src_trim, dst_trim);

    unsigned char *src_data = NULL;
    size_t src_size = 0;

    if (strncasecmp(src_trim, "sd:", 3) == 0) {
        // SD: source, use Edio API
        const char *sd_src = src_trim + 3;
        size_t file_size = Edio_fileInfo(usb->edio, sd_src).size;
        src_data = malloc(file_size);
        Edio_fileOpen(usb->edio, sd_src, EDIO_FAT_READ);
        Edio_fileRead(usb->edio, src_data, 0, file_size);
        Edio_fileClose(usb->edio);
        src_size = file_size;
    } else {
        // Local file
        FILE *f = fopen(src_trim, "rb");
        if (!f) return;
        fseek(f, 0, SEEK_END);
        src_size = ftell(f);
        fseek(f, 0, SEEK_SET);
        src_data = malloc(src_size);
        fread(src_data, 1, src_size, f);
        fclose(f);
    }

    if (strncasecmp(dst_trim, "sd:", 3) == 0) {
        // SD: destination, use Edio API
        const char *sd_dst = dst_trim + 3;
        Edio_fileOpen(usb->edio, sd_dst, EDIO_FAT_CREATE_ALWAYS | EDIO_FAT_WRITE);
        Edio_fileWrite(usb->edio, src_data, 0, src_size);
        Edio_fileClose(usb->edio);
    } else {
        // Local file
        FILE *f = fopen(dst_trim, "wb");
        if (!f) { free(src_data); return; }
        fwrite(src_data, 1, src_size, f);
        fclose(f);
    }
    free(src_data);
}

void Usbio_makeDir(struct Usbio* usb, const char* path) {
    char path_buf[1024];
    snprintf(path_buf, sizeof(path_buf), "%s", path);
    char *trim = path_buf;
    while (*trim == ' ' || *trim == '\t') trim++;
    size_t len = strlen(trim);
    while (len > 0 && (trim[len-1] == ' ' || trim[len-1] == '\t')) trim[--len] = 0;

    if (strncasecmp(trim, "sd:", 3) != 0) {
        fprintf(stderr, "incorrect dir path: %s\n", trim);
        return;
    }
    printf("make dir: %s\n", trim);
    const char *sd_path = trim + 3;
    Edio_dirMake(usb->edio, sd_path);
}

void Usbio_copyFolder(struct Usbio* usb, const char* src, const char* dst) {
    char src_buf[1024], dst_buf[1024];
    snprintf(src_buf, sizeof(src_buf), "%s", src);
    snprintf(dst_buf, sizeof(dst_buf), "%s", dst);
    size_t src_len = strlen(src_buf);
    size_t dst_len = strlen(dst_buf);
    if (src_buf[src_len-1] != '/') strncat(src_buf, "/", sizeof(src_buf)-src_len-1);
    if (dst_buf[dst_len-1] != '/') strncat(dst_buf, "/", sizeof(dst_buf)-dst_len-1);

    DIR *dir = opendir(src_buf);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char sub_src[1024], sub_dst[1024];
        snprintf(sub_src, sizeof(sub_src), "%s%s", src_buf, entry->d_name);
        snprintf(sub_dst, sizeof(sub_dst), "%s%s", dst_buf, entry->d_name);
        struct stat st;
        if (stat(sub_src, &st) == 0 && S_ISDIR(st.st_mode)) {
            Usbio_copyFolder(usb, sub_src, sub_dst);
        } else {
            Usbio_copyFile(usb, sub_src, sub_dst);
        }
    }
    closedir(dir);
}

void Usbio_loadGame(struct Usbio* usb, const char* path, int usr_fpga) {
    // Ported from C#
    int offset = 0;
    int sms = 0;
    size_t path_len = strlen(path);
    if (path_len >= 4) {
        const char *ext = path + path_len - 4;
        sms = (strcasecmp(ext, ".sms") == 0 || strcasecmp(ext, ".gg") == 0);
    }
    // Read file
    FILE *f = fopen(path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    size_t data_len = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(data_len);
    fread(data, 1, data_len, f);
    fclose(f);
    if (data_len > EDIO_MAX_ROM_SIZE) { free(data); return; }
    if (data_len % 1024 == 512 && sms) offset = 512;
    int dst_addr = EDIO_ADDR_ROM;
    if (path_len >= 4 && strcasecmp(path + path_len - 4, ".nes") == 0) dst_addr += 0x10000;

    Edio_hostReset(usb->edio, EDIO_HOST_RST_SOFT);
    Edio_memWR(usb->edio, dst_addr, data, offset, data_len - offset);
    Edio_hostReset(usb->edio, EDIO_HOST_RST_OFF);
    int resp = Edio_rx8(usb->edio);
    if (resp != 'r') { free(data); return; }
    // hostTest
    Edio_fifoWR(usb->edio, "*t");
    resp = Edio_rx8(usb->edio);
    if (resp != 'k') { free(data); return; }
    if (usr_fpga) Edio_fifoWR(usb->edio, "*u");
    Edio_fifoWR(usb->edio, "*g");
    Edio_fifoTX32(usb->edio, data_len - offset);
    // USB:filename
    const char *filename = strrchr(path, '/');
    if (!filename) filename = path;
    else filename++;
    char usb_name[256];
    snprintf(usb_name, sizeof(usb_name), "USB:%s", filename);
    Edio_fifoTxString(usb->edio, usb_name);
    free(data);
}

void Usbio_appInstall(struct Usbio* usb, const char* path) {
    Edio_fifoWR(usb->edio, "*i");
    Edio_fifoTxString(usb->edio, path);
    int resp = Edio_rx8(usb->edio);
    if (resp != 0) {
        fprintf(stderr, "app installation error: %02X\n", resp);
    }
}

void Usbio_appStart(struct Usbio* usb) {
    Edio_fifoWR(usb->edio, "*s");
}

void Usbio_reset(struct Usbio* usb) {
    Edio_hostReset(usb->edio, EDIO_HOST_RST_SOFT);
    usleep(10000); // 10ms
    Edio_configReset(usb->edio);
    Edio_hostReset(usb->edio, EDIO_HOST_RST_OFF);
    int resp = Edio_rx8(usb->edio);
    if (resp != 'r') {
        fprintf(stderr, "unexpected usb status: %02X\n", resp);
    }
}

void Usbio_vramDump(struct Usbio* usb, unsigned char* vram, unsigned char* palette) {
    Edio_fifoWR(usb->edio, "*v");
    int dump_addr = Edio_rx32(usb->edio);
    Edio_memRD(usb->edio, dump_addr, vram, 0, 0x10000);
    Edio_memRD(usb->edio, dump_addr + 0x10000, palette, 0, 128);
}
