#include <linux/slab.h>
#include "../include/usb_driver.h"

/* Hàm dọn dẹp khi thiết bị không còn được sử dụng */
void my_usb_device_delete(struct kref *kref) {
    struct my_usb_device *dev = container_of(kref, struct my_usb_device, kref);
    
    kfree(dev->bulk_in_buffer);
    kfree(dev->bulk_out_buffer);
    if (dev->udev)
        usb_put_dev(dev->udev);
    kfree(dev);
}

/* Hàm phân tích các Endpoints */
int my_usb_probe_endpoints(struct usb_interface *interface, struct my_usb_device *dev) {
    struct usb_host_interface *iface_desc;
    struct usb_endpoint_descriptor *endpoint;
    int i;

    iface_desc = interface->cur_altsetting;

    /* Duyệt qua tất cả endpoints của interface hiện tại */
    for (i = 0; i < iface_desc->desc.bNumEndpoints; ++i) {
        endpoint = &iface_desc->endpoint[i].desc;

        /* Tìm Endpoint kiểu BULK (Phổ biến trên USB Flash Drive) */
        if (usb_endpoint_is_bulk_in(endpoint)) {
            dev->bulk_in_size = le16_to_cpu(endpoint->wMaxPacketSize);
            dev->bulk_in_endpointAddr = endpoint->bEndpointAddress;
            dev->bulk_in_buffer = kmalloc(dev->bulk_in_size, GFP_KERNEL);
            if (!dev->bulk_in_buffer) return -ENOMEM;
            
            printk(KERN_INFO "USB Driver: Tìm thấy Bulk IN tại 0x%x, size %zu\n", 
                   dev->bulk_in_endpointAddr, dev->bulk_in_size);
        }

        if (usb_endpoint_is_bulk_out(endpoint)) {
            dev->bulk_out_size = le16_to_cpu(endpoint->wMaxPacketSize);
            dev->bulk_out_endpointAddr = endpoint->bEndpointAddress;
            dev->bulk_out_buffer = kmalloc(dev->bulk_out_size, GFP_KERNEL);
            if (!dev->bulk_out_buffer) return -ENOMEM;

            printk(KERN_INFO "USB Driver: Tìm thấy Bulk OUT tại 0x%x, size %zu\n", 
                   dev->bulk_out_endpointAddr, dev->bulk_out_size);
        }
    }

    if (!(dev->bulk_in_endpointAddr && dev->bulk_out_endpointAddr)) {
        printk(KERN_ERR "USB Driver: Không tìm thấy Bulk Endpoints nào!\n");
        //return -ENODEV;
    }

    return 0;
}
