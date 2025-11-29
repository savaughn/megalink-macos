// CmdProcessor.c
// Ported from CmdProcessor.cs

#include "Edio.h"
#include "Usbio.h"
#include "NetGate.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

// Stub for Edio and Usbio
static void* edio;
static void* usb;
static int arst_off = 0;

// Helper function prototypes
static int getNum(const char* num);
static int isMapperFile(const char* path);
void cmd_loadGame(const char* game_path, const char* fpga_path);

void CmdProcessor_start(int argc, char *argv[], void* io) {
    const char* usr_rom = NULL;
    const char* usr_fpga = NULL;
    edio = io;
    usb = Usbio_new(edio);
    arst_off = 0;
    for (int i = 0; i < argc; i++) {
        char cmd[128];
        strncpy(cmd, argv[i], sizeof(cmd)-1);
        cmd[sizeof(cmd)-1] = '\0';
        for (char* p = cmd; *p; ++p) *p = tolower(*p);

        if (strcmp(cmd, "-netgate") == 0) {
            // NetGate_start(edio);
            continue;
        }
        if (strcmp(cmd, "-rstoff") == 0) {
            arst_off = 1;
            continue;
        }
        if (strcmp(cmd, "-reset") == 0) {
            Edio_hostReset(edio, EDIO_HOST_RST_OFF);
            continue;
        }
        if (strcmp(cmd, "-rtype") == 0 && i+1 < argc) {
            // cmd_forceRstType(argv[i+1]);
            i++;
            continue;
        }
        if (strcmp(cmd, "-recovery") == 0) {
            // cmd_recovery();
            continue;
        }
        if (strcmp(cmd, "-appmode") == 0) {
            // cmd_exitServiceMode();
            continue;
        }
        if (strcmp(cmd, "-sermode") == 0) {
            // cmd_enterServiceMode();
            continue;
        }
        if (strcmp(cmd, "-flawr") == 0 && i+2 < argc) {
            // cmd_flashWrite(argv[i+1], argv[i+2]);
            i += 2;
            continue;
        }
        if (strcmp(cmd, "-rtcset") == 0) {
            // cmd_setTime();
            continue;
        }
        if (strcmp(cmd, "-rtccal") == 0 && i+1 < argc) {
            // cmd_rtcCal(argv[i+1]);
            i++;
            continue;
        }
        if (strstr(cmd, "-fpga") && i+1 < argc) {
            // cmd_loadFpga(argv[i+1]);
            i++;
            continue;
        }
        if (strncmp(cmd, "-memprint", 9) == 0 && i+2 < argc) {
            // cmd_memPrint(argv[i+1], argv[i+2]);
            i += 2;
            continue;
        }
        if (strncmp(cmd, "-memwr", 6) == 0 && i+2 < argc) {
            // cmd_memWrite(argv[i+1], argv[i+2]);
            i += 2;
            continue;
        }
        if (strncmp(cmd, "-memrd", 6) == 0 && i+3 < argc) {
            // cmd_memRead(argv[i+1], argv[i+2], argv[i+3]);
            i += 3;
            continue;
        }
        if (strcmp(cmd, "-verify") == 0 && i+3 < argc) {
            // cmd_verify(argv[i+1], argv[i+2], argv[i+3]);
            i += 3;
            continue;
        }
        if (strcmp(cmd, "-cp") == 0 && i+2 < argc) {
            // usb_copyFile(argv[i+1], argv[i+2]);
            i += 2;
            continue;
        }
        if (strcmp(cmd, "-mkdir") == 0 && i+1 < argc) {
            // usb_makeDir(argv[i+1]);
            i++;
            continue;
        }
        if (strstr(cmd, "-install") && i+1 < argc) {
            // cmd_loadInstall(argv[i+1]);
            i++;
            continue;
        }
        if (strstr(cmd, "-exec")) {
            // cmd_exec();
            continue;
        }
        if (strstr(cmd, ".bin") || strstr(cmd, ".gen") || strstr(cmd, ".md") || strstr(cmd, ".smd") || strstr(cmd, ".32x") || strstr(cmd, ".sms") || strstr(cmd, ".nes")) {
            usr_rom = argv[i];
            continue;
        }
        if (isMapperFile(cmd)) {
            usr_fpga = argv[i];
            continue;
        }
        if (strcmp(cmd, "-screen") == 0) {
            // cmd_screenshot();
            continue;
        }
        if (strcmp(cmd, "-stest") == 0) {
            // cmd_stest();
            continue;
        }
        if (strcmp(cmd, "-update") == 0) {
            // cmd_update();
            return;
        }
    }
    if (usr_rom) {
        cmd_loadGame(usr_rom, usr_fpga);
    }
    Edio_hostReset(edio, EDIO_HOST_RST_OFF);
    printf("\n");
}

static int getNum(const char* num) {
    if (strstr(num, "0x") || strstr(num, "0X")) {
        return (int)strtol(num, NULL, 16);
    } else {
        return atoi(num);
    }
}

static int isMapperFile(const char* path) {
    const char* ext = strrchr(path, '.');
    if (!ext || strlen(ext) != 4) return 0;
    if (strcmp(ext, ".rbf") == 0) return 1;
    if (ext[1] != 'x') return 0;
    int id = (int)strtol(ext+2, NULL, 16);
    return id >= 0;
}

void cmd_loadGame(const char* game_path, const char* fpga_path) {
    printf("Load game...\n");
    char usb_home[256] = "sd:usb-games";
    unsigned char dev_id = EDIO_DEVID_MEGAPRO; // TODO: get from edio if available
    Usbio_reset(usb);
    Usbio_makeDir(usb, usb_home);

    char usb_home_fpga[256];
    if (fpga_path && strlen(fpga_path) > 0) {
        snprintf(usb_home_fpga, sizeof(usb_home_fpga), "%s/%s.fpgrom", usb_home, strrchr(game_path, '/') ? strrchr(game_path, '/') + 1 : game_path);
        Usbio_makeDir(usb, usb_home_fpga);
    }

    char game_dst[256];
    snprintf(game_dst, sizeof(game_dst), "%s/%s", fpga_path && strlen(fpga_path) > 0 ? usb_home_fpga : usb_home, strrchr(game_path, '/') ? strrchr(game_path, '/') + 1 : game_path);

    long start_time = time(NULL);
    Usbio_copyFile(usb, game_path, game_dst);
    long copy_time = time(NULL) - start_time;
    printf("copy time: %ld ms\n", copy_time * 1000);

    if (fpga_path && strlen(fpga_path) > 0) {
        char fpga_dst[256];
        snprintf(fpga_dst, sizeof(fpga_dst), "%s/%s", usb_home_fpga, strrchr(fpga_path, '/') ? strrchr(fpga_path, '/') + 1 : fpga_path);
        Usbio_copyFile(usb, fpga_path, fpga_dst);
    }

    // Remove "sd:" prefix for appInstall
    const char* app_path = game_dst;
    if (strncmp(app_path, "sd:", 3) == 0) app_path += 3;
    Usbio_appInstall(usb, app_path);
    Usbio_appStart(usb);

    Edio_hostReset(edio, EDIO_HOST_RST_OFF); // status check
    printf("ok\n");
}
