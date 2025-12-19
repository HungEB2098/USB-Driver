#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/usb.h>
#include <linux/slab.h>
#include "../include/device_info.h"
#include "../include/usb_driver.h"
#include <linux/uaccess.h> // Cho copy_from_user
//#include "../include/usb_driver.h"
#define DRIVER_NAME         "my_usb_driver" //add

/* Forward declarations - Khai báo trước các hàm */
static int my_usb_probe(struct usb_interface *interface, const struct usb_device_id *id);
static void my_usb_disconnect(struct usb_interface *interface);
static int my_usb_open(struct inode *inode, struct file *file);
static int my_usb_release(struct inode *inode, struct file *file);
static ssize_t my_usb_read(struct file *file, char __user *user_buffer, size_t count, loff_t *ppos);
static ssize_t my_usb_write(struct file *file, const char __user *user_buffer, size_t count, loff_t *ppos);

/* 2. Cấu trúc liên kết các hàm trên với hệ thống file của Linux */
static struct file_operations my_fops = {
    .owner =   THIS_MODULE,
    .open =    my_usb_open,
    .release = my_usb_release,
    .write =   my_usb_write,   /* THÊM */
    .read =    my_usb_read,    /* THÊM */
    
    /* Tạm thời chưa thêm .read và .write để tránh rối */
};

/* 3. Cấu trúc định nghĩa class thiết bị USB */
static struct usb_class_driver my_usb_class = {
    .name = "my_usb%d",   /* Tên sẽ là /dev/my_usb0, /dev/my_usb1... */
    .fops = &my_fops,
    .minor_base = 192,    /* Số minor bắt đầu */
};

static int my_usb_probe(struct usb_interface *interface, const struct usb_device_id *id)
{
    struct my_usb_device *dev;
    int retval = -ENOMEM;

    /* 1. Cấp phát bộ nhớ cho cấu trúc quản lý thiết bị của chúng ta */
    dev = kzalloc(sizeof(*dev), GFP_KERNEL);
    if (!dev) return retval;

    kref_init(&dev->kref);
    dev->udev = usb_get_dev(interface_to_usbdev(interface));
    dev->interface = interface;

    /* 2. Phân tích Endpoints */
    retval = my_usb_probe_endpoints(interface, dev);
    if (retval) {
        kref_put(&dev->kref, my_usb_device_delete);
        return retval;
    }

    /* 3. Lưu con trỏ dữ liệu của chúng ta vào interface để dùng lại ở hàm disconnect */
    usb_set_intfdata(interface, dev);

    /* ===== THIẾU ĐOẠN NÀY ===== */
    retval = usb_register_dev(interface, &my_usb_class);
    if (retval) {
        printk(KERN_ERR "USB Driver: Không thể đăng ký character device\n");
        usb_set_intfdata(interface, NULL);
        kref_put(&dev->kref, my_usb_device_delete);
        return retval;
    }
    /* ========================== */

    printk(KERN_INFO "USB Driver: Probe hoàn tất, thiết bị đã sẵn sàng.\n");
    return 0;
}

static void my_usb_disconnect(struct usb_interface *interface)
{
    struct my_usb_device *dev;

    dev = usb_get_intfdata(interface);

    /* ===== THIẾU ĐOẠN NÀY ===== */
    usb_deregister_dev(interface, &my_usb_class);
    /* ========================== */

    usb_set_intfdata(interface, NULL);

    /* Giảm số tham chiếu, nếu bằng 0 hàm my_usb_device_delete sẽ được gọi */
    kref_put(&dev->kref, my_usb_device_delete);

    printk(KERN_INFO "USB Driver: Thiết bị đã được giải phóng tài nguyên.\n");
}


/*
 * Cấu trúc usb_driver: Định nghĩa driver của chúng ta cho USB Subsystem.
 */
static struct usb_driver my_usb_driver = {
    .name       = DRIVER_NAME,
    .id_table   = my_usb_id_table, /* Bảng ID để so khớp thiết bị */
    .probe      = my_usb_probe,    /* Hàm được gọi khi thiết bị được cắm vào */
    .disconnect = my_usb_disconnect, /* Hàm được gọi khi thiết bị bị rút ra */
    // .suspend  = my_usb_suspend, /* Hàm xử lý chế độ ngủ (tùy chọn) */
    // .resume   = my_usb_resume, /* Hàm xử lý khi tỉnh dậy (tùy chọn) */
};

/* 1. Định nghĩa các hàm thao tác file cơ bản */

static int my_usb_open(struct inode *inode, struct file *file)
{
    struct usb_interface *interface;
    struct my_usb_device *dev; //THêm
    int subminor;

    /* Tìm interface dựa trên số minor của file trong /dev */
    subminor = iminor(inode);
    interface = usb_find_interface(&my_usb_driver, subminor);
    if (!interface) {
        printk(KERN_ERR "USB Driver: Không tìm thấy interface cho minor %d\n", subminor);
        return -ENODEV;
    }

    /* Lưu dữ liệu thiết bị vào private_data để các hàm sau (read/write) sử dụng */
    //Thêm
    dev = usb_get_intfdata(interface);
    if (!dev) {
        printk(KERN_ERR "USB Driver: Không lấy được dữ liệu thiết bị từ interface\n");
        return -ENODEV;
    }

    /* Tăng tham chiếu khi file được mở để tránh giải phóng sớm */
    kref_get(&dev->kref);
    file->private_data = dev;
    //Thêm
    printk(KERN_INFO "USB Driver: File thiết bị đã được MỞ.\n");
    return 0;
}

static int my_usb_release(struct inode *inode, struct file *file)
{
    struct my_usb_device *dev = file->private_data;
    if (dev) {
        kref_put(&dev->kref, my_usb_device_delete);
    }
    printk(KERN_INFO "USB Driver: File thiết bị đã được ĐÓNG.\n");
    return 0;
}


static ssize_t my_usb_read(struct file *file, char __user *user_buffer, 
                           size_t count, loff_t *ppos)
{
    struct my_usb_device *dev = file->private_data;
    int retval;
    int bytes_read;

    if (!dev->bulk_in_endpointAddr) return -EINVAL;

    retval = usb_bulk_msg(dev->udev,
                          usb_rcvbulkpipe(dev->udev, dev->bulk_in_endpointAddr),
                          dev->bulk_in_buffer,
                          min(dev->bulk_in_size, count),
                          &bytes_read,
                          HZ*10);

    if (retval) {
        printk(KERN_ERR "USB Driver: Lỗi đọc dữ liệu %d\n", retval);
        return retval;
    }

    if (copy_to_user(user_buffer, dev->bulk_in_buffer, bytes_read))
        return -EFAULT;

    return bytes_read;
}

static ssize_t my_usb_write(struct file *file, const char __user *user_buffer,
                            size_t count, loff_t *ppos)
{
    struct my_usb_device *dev = file->private_data;
    int retval;
    int bytes_written;

    if (!dev->bulk_out_endpointAddr) return -EINVAL;

    count = min(dev->bulk_out_size, count);
    
    if (copy_from_user(dev->bulk_out_buffer, user_buffer, count))
        return -EFAULT;

    retval = usb_bulk_msg(dev->udev,
                          usb_sndbulkpipe(dev->udev, dev->bulk_out_endpointAddr),
                          dev->bulk_out_buffer,
                          count,
                          &bytes_written,
                          HZ*10);

    if (retval) {
        printk(KERN_ERR "USB Driver: Lỗi ghi dữ liệu %d\n", retval);
        return retval;
    }

    return bytes_written;
}


// ======================================================

// /* Cấu trúc định nghĩa tên thiết bị trong /dev */
// static struct usb_class_driver my_usb_class = {
//     .name = "my_usb%d",
//     .fops = &my_fops,
//     .minor_base = 192, // Số định danh minor
// };



/*
 * Hàm khởi tạo module (module_init): Được gọi khi module được nạp.
 */
static int __init my_usb_init(void)
{
    int result;
    
    // Đăng ký driver với USB Subsystem
    result = usb_register(&my_usb_driver);
    if (result) {
        printk(KERN_ERR DRIVER_NAME ": Lỗi đăng ký driver USB. Mã lỗi: %d\n", result);
        return result;
    }
    printk(KERN_INFO DRIVER_NAME ": Driver cơ bản đã được nạp thành công.\n");
    return 0;
}

/*
 * Hàm dọn dẹp module (module_exit): Được gọi khi module được gỡ bỏ.
 */
static void __exit my_usb_exit(void)
{
    // Hủy đăng ký driver
    usb_deregister(&my_usb_driver);
    printk(KERN_INFO DRIVER_NAME ": Driver cơ bản đã được gỡ bỏ.\n");
}

module_init(my_usb_init);
module_exit(my_usb_exit);

/* Thông tin giấy phép và tác giả của module */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A minimal USB driver for learning purposes.");
