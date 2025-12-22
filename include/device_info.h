#ifndef DEVICE_INFO_H
#define DEVICE_INFO_H

#include <linux/usb.h>
#include <linux/module.h>
/*
 * Thay đổi VID và PID này để phù hợp với thiết bị USB của bạn.
 * Bạn có thể dùng lệnh 'lsusb' trên máy Ubuntu để tìm VID:PID.
 */
#define MY_USB_VENDOR_ID    0x1a86  /* Ví dụ: Silicon Motion, Inc. - SM3255AA/AB */
#define MY_USB_PRODUCT_ID   0x7523  /* Ví dụ: Flash Drive */
// --> Cáp ESP8266 

#define MY_USB_VENDOR_ID_STM    0x0483  /* Ví dụ: Silicon Motion, Inc. - SM3255AA/AB */
#define MY_USB_PRODUCT_ID_STM   0x374b  /* Ví dụ: Flash Drive */
// --> Cáp STLink STM32F429 Disc

#define MY_USB_VENDOR_ID_SANDISK    0x0781  /* Ví dụ: Silicon Motion, Inc. - SM3255AA/AB */
#define MY_USB_PRODUCT_ID_SANDISK   0x5567  /* Ví dụ: Flash Drive */
// --> Cáp STLink STM32F429 Disc

/* Bảng ID các thiết bị mà driver này hỗ trợ */
static const struct usb_device_id my_usb_id_table[] = {
    { USB_DEVICE(MY_USB_VENDOR_ID_SANDISK, MY_USB_PRODUCT_ID_SANDISK) },
    { } /* Kết thúc bảng ID */
};

/* Cần thêm macro này để module biết về bảng ID */
MODULE_DEVICE_TABLE(usb, my_usb_id_table);

#endif /* DEVICE_INFO_H */
