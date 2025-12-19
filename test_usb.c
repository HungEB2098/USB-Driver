#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#define DEVICE_PATH "/dev/my_usb0"

int main(int argc, char *argv[]) {
    int fd;
    char write_buf[64];
    char read_buf[64];
    ssize_t bytes;

    printf("========================================\n");
    printf("  USB Driver Test Program\n");
    printf("========================================\n\n");

    /* 1. Mở thiết bị */
    printf("[1] Đang mở thiết bị %s...\n", DEVICE_PATH);
    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("Lỗi mở device");
        printf("    → Kiểm tra: sudo chmod 666 %s\n", DEVICE_PATH);
        return 1;
    }
    printf("    ✓ Mở thành công! (fd=%d)\n\n", fd);

    /* 2. Test Write */
    if (argc > 1) {
        snprintf(write_buf, sizeof(write_buf), "%s\n", argv[1]);
    } else {
        snprintf(write_buf, sizeof(write_buf), "AT\r\n");  // AT command cho serial device
    }
    
    printf("[2] Đang ghi dữ liệu: \"%s\"\n", write_buf);
    bytes = write(fd, write_buf, strlen(write_buf));
    if (bytes < 0) {
        perror("Lỗi ghi dữ liệu");
        close(fd);
        return 1;
    }
    printf("    ✓ Đã ghi %ld bytes\n\n", bytes);

    /* 3. Đợi response */
    printf("[3] Đang chờ response...\n");
    usleep(100000);  // Đợi 100ms

    /* 4. Test Read */
    memset(read_buf, 0, sizeof(read_buf));
    bytes = read(fd, read_buf, sizeof(read_buf) - 1);
    if (bytes < 0) {
        perror("Lỗi đọc dữ liệu");
        close(fd);
        return 1;
    }
    printf("    ✓ Đã đọc %ld bytes: ", bytes);
    
    if (bytes > 0) {
        printf("\n");
        printf("    ┌─────────────────────────────────┐\n");
        printf("    │ Data: %-23s │\n", read_buf);
        printf("    └─────────────────────────────────┘\n");
    } else {
        printf("(không có dữ liệu)\n");
    }

    /* 5. Đóng thiết bị */
    printf("\n[4] Đang đóng thiết bị...\n");
    close(fd);
    printf("    ✓ Đóng thành công!\n\n");

    printf("========================================\n");
    printf("  Test hoàn tất!\n");
    printf("========================================\n");

    return 0;
}
