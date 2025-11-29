// Program.c
// Ported from Program.cs

#include "Program.h"
#include "Edio.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "CmdProcessor.h"

// Forward declarations for functions and types
void megalink(int argc, char *argv[]);

int main(int argc, char *argv[]) {
#ifdef MEGALINK_VERSION
    printf("megalink v%s\n", MEGALINK_VERSION);
#else
    printf("megalink v(unknown)\n");
#endif
    int result = 0;
    megalink(argc, argv);
    return result;
}

void megalink(int argc, char *argv[]) {
    // Example port name, update as needed
    const char* port_name = "/dev/cu.usbmodem00000000001A1";
    struct Edio* edio = Edio_new(port_name);
    if (!edio) {
        fprintf(stderr, "Failed to initialize Edio on %s\n", port_name);
        exit(1);
    }

    // Print device info using Edio API
    printf("EverDrive found at %s\n", port_name);
    // Simulate status bytes from Edio
    int status = edio_getStatus(edio);
    printf("Status: %s\n", status == 0 ? "OK" : "Error");
    printf("\n");

    int force_app_mode = 1;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-appmode") == 0) force_app_mode = 0;
        if (strcmp(argv[i], "-sermode") == 0) force_app_mode = 0;
    }
    if (force_app_mode) {
        // Edio_exitServiceMode(edio);
    }
    CmdProcessor_start(argc, argv, edio);
    // Edio_getConfig(edio);
    Edio_delete(edio);
}
