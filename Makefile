# Tên module kernel
MODULE_NAME := my_usb_driver

# Đối tượng của module kernel
obj-m += $(MODULE_NAME).o

# Các file nguồn C
$(MODULE_NAME)-objs := src/usb_driver.o src/usb_device.o
# Đường dẫn đến thư mục chứa mã nguồn kernel hiện tại
# Biến KERNEL_DIR thường trỏ đến nơi chứa mã nguồn/headers của kernel hiện tại
KERNEL_DIR := /lib/modules/$(shell uname -r)/build

# Mặc định, make sẽ chạy lệnh 'all'
all:
	make -C $(KERNEL_DIR) M=$(PWD) modules

# Lệnh dọn dẹp (clean)
clean:
	make -C $(KERNEL_DIR) M=$(PWD) clean
	rm -f *.ko *.o *.mod.c .*.cmd Module.symvers modules.order

# Lệnh cài đặt (sudo make install)
install: all
	sudo cp $(MODULE_NAME).ko /lib/modules/$(shell uname -r)/kernel/drivers/usb/misc/
	sudo depmod -a

# Build userspace test program
test_usb: test_usb.c
	gcc -o test_usb test_usb.c -Wall -Wextra

# Lệnh nạp driver (sudo insmod my_usb_driver.ko)
load: all
	sudo insmod $(MODULE_NAME).ko

# Lệnh gỡ driver (sudo rmmod my_usb_driver)
unload:
	sudo rmmod $(MODULE_NAME) 2>/dev/null || true

# Reload driver (unload + load lại)
reload: all
	@echo "==> Gỡ module cũ..."
	@sudo rmmod $(MODULE_NAME) 2>/dev/null || true
	@echo "==> Nạp module mới..."
	@sudo insmod $(MODULE_NAME).ko
	@echo "==> Kiểm tra /dev/my_usb*"
	@ls -l /dev/my_usb* 2>/dev/null || echo "Chưa có thiết bị USB nào được cắm vào"
	@echo "==> Xem log driver:"
	@dmesg | grep "USB Driver:" | tail -5

# Build everything (kernel module + userspace test)
build-all: all test_usb

.PHONY: all clean install load unload reload test_usb build-all
