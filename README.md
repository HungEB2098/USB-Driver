# 🔌 Linux USB Driver - Generic Bulk Transfer

Dự án driver USB kernel hoàn chỉnh cho Linux, hỗ trợ **Bulk Transfer** với Generic USB Devices. Driver tạo character device `/dev/my_usbX` để userspace có thể đọc/ghi dữ liệu qua USB thông qua các hàm `read()`/`write()` chuẩn.

---

## 📋 Tổng quan

Driver này triển khai đầy đủ:
- ✅ **Phát hiện và khởi tạo USB device** (probe/disconnect)
- ✅ **Phân tích Bulk Endpoints** (IN/OUT)
- ✅ **Character device interface** (`/dev/my_usb0`)
- ✅ **File operations** (open, release, read, write)
- ✅ **Reference counting** (kref) để quản lý lifecycle device
- ✅ **Userspace test program** để kiểm tra I/O

**Phù hợp cho:**
- USB Flash Drives (generic bulk mode)
- Custom USB firmware (MCU/FPGA với bulk endpoints)
- Capture cards, printers, scanners có bulk transfer

**Không hỗ trợ:**
- USB-to-Serial converters (CH340, FT232, PL2303) - cần control transfers để init UART

---

## 🗂️ Cấu trúc dự án

```
USB_DRIVER/
├── Makefile                  # Build system (driver + test program)
├── README.md                 # Tài liệu này
├── test_usb.c                # Userspace test application
├── include/
│   ├── device_info.h         # VID/PID và ID table
│   └── usb_driver.h          # Struct và function declarations
└── src/
    ├── usb_driver.c          # Core driver logic
    └── usb_device.c          # Endpoint parsing & device delete
```

---

## ⚙️ Yêu cầu hệ thống

- **OS:** Ubuntu 20.04+ hoặc bất kỳ distro Linux nào
- **Kernel:** >= 4.x (test trên 6.8.x)
- **Compiler:** GCC, Make
- **Packages:**
  ```bash
  sudo apt update
  sudo apt install build-essential linux-headers-$(uname -r)
  ```

---

## 🚀 Hướng dẫn sử dụng

### 1️⃣ **Cấu hình VID/PID**

Chỉnh sửa `include/device_info.h` để khớp với thiết bị USB của bạn:

```c
#define MY_USB_VENDOR_ID    0x1234  // Thay bằng VID của bạn
#define MY_USB_PRODUCT_ID   0x5678  // Thay bằng PID của bạn
```

**Tìm VID/PID của thiết bị:**
```bash
lsusb
# Output: Bus 001 Device 005: ID 1234:5678 Your Device Name
#                                  ^^^^ ^^^^
#                                  VID  PID
```

### 2️⃣ **Build dự án**

```bash
cd ~/USB_DRIVER

# Build cả driver kernel và test program
make build-all
```

**Kết quả:**
- `my_usb_driver.ko` - Kernel module
- `test_usb` - Userspace test binary

### 3️⃣ **Nạp driver**

**Lần đầu:**
```bash
make load
```

**Sau khi sửa code (tự động gỡ + build + load lại):**
```bash
make reload
```

**Kiểm tra driver đã nạp:**
```bash
lsmod | grep my_usb_driver
```

### 4️⃣ **Cắm thiết bị USB**

Sau khi cắm thiết bị có VID/PID khớp, kiểm tra log:

```bash
dmesg | grep "USB Driver:" | tail -10
```

**Expected output:**
```
[xxx] USB Driver: Tìm thấy Bulk IN tại 0x81, size 512
[xxx] USB Driver: Tìm thấy Bulk OUT tại 0x01, size 512
[xxx] USB Driver: Probe hoàn tất, thiết bị đã sẵn sàng.
```

**Kiểm tra character device:**
```bash
ls -l /dev/my_usb*
# crw-rw-rw- 1 root root 180, 0 Thg 12 19 15:30 /dev/my_usb0
```

### 5️⃣ **Cấp quyền truy cập**

```bash
sudo chmod 666 /dev/my_usb0
```

### 6️⃣ **Test đọc/ghi dữ liệu**

**Sử dụng test program:**
```bash
# Gửi "AT\r\n" mặc định
sudo ./test_usb

# Gửi custom data
sudo ./test_usb "Hello USB Device"
```

**Hoặc dùng lệnh shell:**
```bash
# Ghi dữ liệu
echo "TEST DATA" | sudo tee /dev/my_usb0

# Đọc dữ liệu (timeout 10s)
sudo cat /dev/my_usb0
```

### 7️⃣ **Gỡ driver**

```bash
make unload
# hoặc
sudo rmmod my_usb_driver
```

---

## 🛠️ Makefile targets

| Command | Mô tả |
|---------|-------|
| `make all` | Build kernel module |
| `make test_usb` | Build userspace test program |
| `make build-all` | Build cả driver và test program |
| `make load` | Nạp driver vào kernel |
| `make unload` | Gỡ driver khỏi kernel |
| `make reload` | **Gỡ + Build + Load lại** (khuyến nghị khi dev) |
| `make clean` | Xóa các file build |
| `make install` | Copy module vào `/lib/modules/` |

---

## �� Giải thích các thành phần

### **1. device_info.h**
- Định nghĩa `VID/PID` của thiết bị USB
- Bảng ID (`usb_device_id`) để kernel match device

### **2. usb_driver.h**
- Struct `my_usb_device`: Quản lý state của USB device
- Chứa buffer, endpoint addresses, kref counter

### **3. usb_driver.c** (Core)
- **`my_usb_probe()`**: Gọi khi device cắm vào
  - Phân tích endpoints (gọi `my_usb_probe_endpoints()`)
  - Đăng ký character device (`usb_register_dev()`)
  - Tạo `/dev/my_usbX`
- **`my_usb_disconnect()`**: Gọi khi device rút ra
  - Hủy đăng ký device (`usb_deregister_dev()`)
  - Giải phóng resources
- **`my_usb_open()`**: Mở `/dev/my_usbX`
  - Tăng reference count (kref)
- **`my_usb_release()`**: Đóng file
  - Giảm reference count
- **`my_usb_read()`**: Đọc dữ liệu qua Bulk IN
  - Dùng `usb_bulk_msg()` (synchronous)
- **`my_usb_write()`**: Ghi dữ liệu qua Bulk OUT
  - Dùng `usb_bulk_msg()` (synchronous)

### **4. usb_device.c**
- **`my_usb_probe_endpoints()`**: Duyệt qua các endpoints của interface
  - Tìm Bulk IN/OUT
  - Cấp phát buffer cho I/O
- **`my_usb_device_delete()`**: Hàm cleanup khi kref = 0
  - Giải phóng buffers và device struct

### **5. test_usb.c**
- Userspace application để test driver
- Open → Write → Wait → Read → Close
- In ra kết quả đọc được từ device

---

## 🐛 Troubleshooting

### ❌ **Lỗi: `File exists` khi `make load`**
**Nguyên nhân:** Module đã được nạp sẵn.  
**Giải pháp:**
```bash
make reload  # Tự động gỡ + load lại
```

### ❌ **Không có `/dev/my_usb0` sau khi cắm USB**
**Kiểm tra:**
1. VID/PID có khớp không?
   ```bash
   lsusb -v -d VID:PID
   ```
2. Driver có bị bind vào device không?
   ```bash
   dmesg | grep "USB Driver:"
   ```
3. Kiểm tra driver khác đã claim device chưa:
   ```bash
   lsusb -t  # Xem driver nào đang dùng
   ```

### ❌ **`cat /dev/my_usb0` trả về "Connection timed out" hoặc "Invalid argument"**
**Nguyên nhân:**
- Device là USB-to-Serial (CH340/FT232) → cần init qua control transfers
- Device không phải bulk transfer (có thể là interrupt/isochronous)

**Giải pháp:**
- Đổi sang device khác (generic bulk)
- Hoặc dùng driver `ch341`/`ftdi_sio` của kernel

### ❌ **Lỗi "Không tìm thấy Bulk Endpoints"**
**Nguyên nhân:** Device không có Bulk IN/OUT (có thể là Interrupt hoặc Isochronous).  
**Kiểm tra:**
```bash
lsusb -v -d VID:PID | grep -A5 "Endpoint Descriptor"
```

---

## 🎯 Roadmap phát triển

### ✅ Đã hoàn thành
- [x] Phát hiện và đăng ký USB device
- [x] Bulk Transfer (read/write)
- [x] Character device interface
- [x] Reference counting (kref)
- [x] Userspace test program

### 🚧 Các tính năng tiếp theo

| Tính năng | Mô tả | Độ khó |
|-----------|-------|--------|
| **Async I/O (URBs)** | Thay `usb_bulk_msg()` bằng URBs để không block | ⭐⭐⭐ |
| **ioctl Control** | Cấu hình timeout, buffer size từ userspace | ⭐⭐ |
| **Interrupt Endpoints** | Hỗ trợ thiết bị dùng interrupt transfer | ⭐⭐ |
| **CH340/FT232 Init** | Control transfers để init USB-Serial | ⭐⭐⭐⭐ |
| **Ring Buffer** | Cải thiện buffer management (hiện tại cố định) | ⭐⭐⭐ |
| **Sysfs Attributes** | Export thông tin device qua `/sys/` | ⭐⭐ |

---

## 📚 Tài liệu tham khảo

- [Linux USB Driver API](https://www.kernel.org/doc/html/latest/driver-api/usb/index.html)
- [Linux Device Drivers (LDD3)](https://lwn.net/Kernel/LDD3/)
- [USB in a NutShell](https://www.beyondlogic.org/usbnutshell/usb1.shtml)

---

## 📝 License & Author

- **License:** GPL v2
- **Author:** hung2098
- **Purpose:** Educational - Linux Kernel Driver Development

---

## 🔧 Debug Commands

```bash
# Xem log driver real-time
sudo dmesg -w | grep "USB Driver:"

# Kiểm tra thông tin USB device chi tiết
lsusb -v -d VID:PID

# Xem endpoint descriptors
lsusb -v -d VID:PID | grep -E "Endpoint|bEndpointAddress|bmAttributes"

# Trace system calls của test program
sudo strace -e open,read,write,close ./test_usb

# Kiểm tra kernel module info
modinfo my_usb_driver.ko

# List USB devices theo tree
lsusb -t
```

---

**Happy Coding! 🚀**
