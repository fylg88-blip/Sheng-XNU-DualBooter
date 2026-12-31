// SPDX-License-Identifier: BSD-2-Clause-Patent
// Minimal static ARM64 helper: remove a device-mapper device by name.
// Build: aarch64-linux-gnu-gcc -static -O2 -Wall -Wextra -Werror dm-remove.c -o dm-remove
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define DM_NAME_LEN 128
#define DM_UUID_LEN 129
#define DM_IOCTL 0xfd
#define DM_DEV_REMOVE_CMD 4

struct dm_ioctl_local {
    uint32_t version[3];
    uint32_t data_size;
    uint32_t data_start;
    uint32_t target_count;
    int32_t open_count;
    uint32_t flags;
    uint32_t event_nr;
    uint32_t padding;
    uint64_t dev;
    char name[DM_NAME_LEN];
    char uuid[DM_UUID_LEN];
    char data[7];
};

#define DM_DEV_REMOVE _IOWR(DM_IOCTL, DM_DEV_REMOVE_CMD, struct dm_ioctl_local)

int main(int argc, char **argv) {
    if (argc != 2 || !argv[1][0] || strlen(argv[1]) >= DM_NAME_LEN) {
        fprintf(stderr, "usage: %s <dm-name>\n", argv[0]);
        return 2;
    }
    int fd = open("/dev/device-mapper", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        fprintf(stderr, "open /dev/device-mapper: %s\n", strerror(errno));
        return 1;
    }
    struct dm_ioctl_local io;
    memset(&io, 0, sizeof(io));
    io.version[0] = 4;
    io.version[1] = 0;
    io.version[2] = 0;
    io.data_size = sizeof(io);
    io.data_start = sizeof(io);
    strncpy(io.name, argv[1], DM_NAME_LEN - 1);
    int rc = ioctl(fd, DM_DEV_REMOVE, &io);
    int err = errno;
    close(fd);
    if (rc < 0) {
        fprintf(stderr, "DM_DEV_REMOVE %s: %s (errno=%d, open_count=%d)\n",
                argv[1], strerror(err), err, io.open_count);
        return 1;
    }
    printf("DM_DEV_REMOVE %s: OK\n", argv[1]);
    return 0;
}
