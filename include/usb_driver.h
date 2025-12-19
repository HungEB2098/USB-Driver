#ifndef USB_DRIVER_H
#define USB_DRIVER_H

#include <linux/usb.h>

/* Cấu trúc quản lý riêng cho mỗi thiết bị USB */
struct my_usb_device {
    struct usb_device *udev;          /* Con trỏ đến thiết bị USB của kernel */
    struct usb_interface *interface;   /* Con trỏ đến interface */
    
    unsigned char *bulk_in_buffer;    /* Bộ đệm nhận dữ liệu */
    size_t bulk_in_size;              /* Kích thước bộ đệm nhận */
    __u8 bulk_in_endpointAddr;        /* Địa chỉ endpoint IN */
    
    unsigned char *bulk_out_buffer;   /* Bộ đệm gửi dữ liệu */
    size_t bulk_out_size;             /* Kích thước bộ đệm gửi */
    __u8 bulk_out_endpointAddr;       /* Địa chỉ endpoint OUT */
    
    struct kref kref;                 /* Quản lý số lượng tham chiếu (Reference counting) */
};

/* Khai báo các hàm sẽ định nghĩa trong usb_device.c */
int my_usb_probe_endpoints(struct usb_interface *interface, struct my_usb_device *dev);
void my_usb_device_delete(struct kref *kref);

/* Các hàm xử lý file operations */
static int my_usb_open(struct inode *inode, struct file *file);
static int my_usb_release(struct inode *inode, struct file *file);
static ssize_t my_usb_write(struct file *file, const char __user *user_buffer, size_t count, loff_t *ppos);

#endif
