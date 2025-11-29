// Usbio.h
#ifndef USBIO_H
#define USBIO_H

// Usbio struct and function prototypes
struct Usbio;
struct Usbio* Usbio_new(void* edio);
void Usbio_copyFile(struct Usbio* usb, const char* src, const char* dst);
void Usbio_makeDir(struct Usbio* usb, const char* path);
void Usbio_copyFolder(struct Usbio* usb, const char* src, const char* dst);
void Usbio_loadGame(struct Usbio* usb, const char* path, int usr_fpga);
void Usbio_appInstall(struct Usbio* usb, const char* path);
void Usbio_appStart(struct Usbio* usb);
void Usbio_reset(struct Usbio* usb);
void Usbio_vramDump(struct Usbio* usb, unsigned char* vram, unsigned char* palette);

#endif // USBIO_H
