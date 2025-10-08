// For strsignal
#include <stdint.h>
#define _GNU_SOURCE
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>
#undef _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <limits.h>
#include <sys/time.h>

#include "util.h"
#include "regs.h"
#include "maps.h"

void fprint_hex_plain(FILE* file, uint8_t* ptr, int n) {
    for (int j=0; j<n; j++) {
        fprintf(file, "%02x", ptr[j]);
    }
}

void fprint_hex(FILE* file, uint8_t* ptr, int n) {
    fprintf(file, "0x");
    fprint_hex_plain(file, ptr, n);
}

void print_hex(uint8_t* ptr, int n) {
    fprint_hex(stdout, ptr, n);
}

void fprint_vec(FILE* file, uint8_t* ptr, int n) {
    fprintf(file, "0x");
    for (int j=n-1; j>=0; j--) {
        fprintf(file, "%02x", ptr[j]);
    }
}

void print_vec(uint8_t* ptr, int n) {
    fprint_vec(stdout, ptr, n);
}

void print_hexbuf(uint32_t* ptr, int n) {
    for (int i=0; i<n; i++) {
        printf("%08x ", ptr[i]);
    }
    printf("\n");
}

void print_hexbuf_group(uint8_t* ptr, int n, int size) {
    for (int i=0; i<n; i++) {
        print_hex(&ptr[i*size], size);
        if (i % 3 == 2) {
            printf("\n");
        } else {
            printf(" ");
        }
    }
    printf("\n");
}

char* my_strsignal(int sig) {
    if (sig == 0) {
        return "OK";
    } else {
        return strsignal(sig);
    }
}

void get_current_stack_pointer() {
    uint64_t current_sp;
    #if defined(__riscv)
    asm volatile("mv %0, sp" : "=r"(current_sp));
    #elif defined(__aarch64__)
    asm volatile("mov %0, sp" : "=r"(current_sp));
    #endif
}

void copy_file(char* src_path, char* dst_path) {
    FILE *src = fopen(src_path, "r");
    if (!src) {
        perror("fopen src_path");
        exit(EXIT_FAILURE);
    }

    FILE *dst = fopen(dst_path, "w");
    if (!dst) {
        perror("fopen dst_path");
        fclose(src);
        exit(EXIT_FAILURE);
    }

    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes, dst);
    }

    fclose(src);
    fclose(dst);
}

char* read_file(char* path) {
    FILE *fp;
    char* buffer = malloc(4096);
    size_t bytes_read;
    char *result = NULL;
    size_t total_length = 0;
    fp = fopen(path, "r");
    if (fp == NULL) {
        perror("popen failed");
        exit(1);
    }
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        result = realloc(result, total_length + bytes_read + 1);
        if (result == NULL) {
            perror("realloc failed");
            exit(1);
        }
        memcpy(result + total_length, buffer, bytes_read);
        total_length += bytes_read;
    }
    if (result == NULL) {
        perror("Reading file failed");
        exit(1);
    }
    result[total_length] = '\0';
    fclose(fp);
    // Make sure that no difference comes from that buffer
    memset(buffer, 0, 4096);
    free(buffer);
    return result;
}

void prepare_result_dir(const char *dirname) {
    DIR *dir = opendir(dirname);
    if (dir) {
        /* Directory exists. */
        closedir(dir);

        // Build the old directory name (dirname-old)
        char oldDir[256];
        snprintf(oldDir, sizeof(oldDir), "%s-old", dirname);

        // Check if the old directory already exists
        DIR *oldDirPtr = opendir(oldDir);
        if (oldDirPtr) {
            closedir(oldDirPtr);
            // Delete the old directory recursively
            char rmCmd[256+20];
            snprintf(rmCmd, sizeof(rmCmd), "rm -rf %s", oldDir);
            if(system(rmCmd) == -1) {
                perror("system");
                exit(EXIT_FAILURE);
            }
        }

        // Rename the existing directory to oldDir
        if (rename(dirname, oldDir) != 0) {
            perror("rename");
            exit(EXIT_FAILURE);
        }
        printf("\nWarning: reusing existing directory. Moved '%s' to '%s'.\n\n", dirname, oldDir);
    }

    // Create the new directory
    if (mkdir(dirname, 0770) != 0) {
        perror("mkdir");
        exit(EXIT_FAILURE);
    }
}

long long timestamp_us() {
    struct timespec ts;

#if defined(__aarch64__)
    // Direct syscall to bypass VDSO on aarch64
    syscall(SYS_clock_gettime, CLOCK_MONOTONIC_RAW, &ts);
#else
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
#endif

    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}
