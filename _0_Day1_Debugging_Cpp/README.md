Dưới đây là **workflow debug GDB chuẩn** cho C++ kèm ví dụ áp dụng trực tiếp với code `SensorFusionECU`, `RadarSensor`, `CameraSensor`.

***

# 1. Build đúng cho debug

* Luôn compile với `-g` để có debug symbol.
* Nên thêm `-O0` để tránh biến bị optimized out.
* Nên bật warning để phát hiện lỗi sớm.

```bash
g++ -g -O0 -Wall -Wextra -Wpedantic -std=c++17 main.cpp -o main
```

***

# 2. Start GDB

```bash
gdb ./main
```

***

# 3. Setup môi trường GDB ban đầu

Trong GDB:

```gdb
set print pretty on
set print object on
set pagination off
```

Ý nghĩa:

* `set print pretty on`: in object dễ đọc hơn.
* `set print object on`: in đúng runtime type khi dùng polymorphism.
* `set pagination off`: không bị dừng bởi dòng `--Type <RET> for more--`.

***

# 4. Đặt breakpoint chính

Với code của bạn, nên đặt breakpoint tại các điểm sau:

```gdb
b main
b SensorFusionECU::RegisterSensor
b SensorFusionECU::StartSystem
b SensorFusionECU::ProcessPerception
b RadarSensor::Initialize
b CameraSensor::Initialize
b RadarSensor::ReadData
b CameraSensor::ReadData
b RadarSensor::~RadarSensor
b CameraSensor::~CameraSensor
b ISensor::~ISensor
```

***

# 5. Chạy chương trình

```gdb
run
```

hoặc:

```gdb
r
```

***

# 6. Workflow debug chuẩn

## Bước 1: Dừng tại `main`

```gdb
b main
r
```

Khi dừng ở `main`, xem code hiện tại:

```gdb
list
```

***

## Bước 2: Step từng dòng ở `main`

```gdb
n
```

Dùng `n` để đi qua từng dòng.

Không nên dùng `s` quá sớm vì dễ bị đi vào STL như:

* `std::vector`
* `std::unique_ptr`
* iterator
* allocator

***

## Bước 3: Theo dõi tạo object

Khi tới dòng:

```cpp
adas_ecu.RegisterSensor(std::make_unique<RadarSensor>());
```

Dùng:

```gdb
s
```

để đi vào constructor hoặc function nếu cần.

Hoặc dùng:

```gdb
c
```

để chạy tới breakpoint constructor:

```gdb
b RadarSensor::RadarSensor
```

***

# 7. Debug vector chứa sensor

Khi đã register xong 2 sensor, dùng:

```gdb
p adas_ecu.sensors
```

Kết quả dạng:

```text
std::vector of length 2, capacity 2 = {
  std::unique_ptr<ISensor> = {get() = 0x55555556e430},
  std::unique_ptr<ISensor> = {get() = 0x55555556e470}
}
```

Ý nghĩa:

* `length 2`: vector đang có 2 phần tử.
* `capacity 2`: vector có vùng nhớ đủ chứa 2 phần tử.
* `0x55555556e430`: địa chỉ object sensor đầu tiên.
* `0x55555556e470`: địa chỉ object sensor thứ hai.

***

# 8. Xem object runtime thật sự

## Sensor đầu tiên

```gdb
p *adas_ecu.sensors[0]
```

Nếu là `RadarSensor`, bạn sẽ thấy:

```text
_vptr.ISensor = ... <vtable for RadarSensor+16>
```

***

## Sensor thứ hai

```gdb
p *adas_ecu.sensors[1]
```

Nếu là `CameraSensor`, bạn sẽ thấy:

```text
_vptr.ISensor = ... <vtable for CameraSensor+16>
```

***

# 9. Xem vtable

## RadarSensor

```gdb
info vtbl *adas_ecu.sensors[0]
```

Ví dụ:

```text
vtable for 'ISensor' @ 0x55555555acd8:
RadarSensor::~RadarSensor()
RadarSensor::~RadarSensor()
RadarSensor::Initialize()
RadarSensor::ReadData()
```

***

## CameraSensor

```gdb
info vtbl *adas_ecu.sensors[1]
```

Ví dụ:

```text
vtable for 'ISensor' @ 0x55555555aca8:
CameraSensor::~CameraSensor()
CameraSensor::~CameraSensor()
CameraSensor::Initialize()
CameraSensor::ReadData()
```

***

# 10. Debug polymorphism trong `StartSystem`

Đặt breakpoint:

```gdb
b SensorFusionECU::StartSystem
```

Chạy:

```gdb
c
```

Khi vào function:

```cpp
void StartSystem() {
    std::cout << "\n=== BẮT ĐẦU KHỞI CHẠY HỆ THỐNG ===\n";
    for (const auto& sensor : sensors) {
        sensor->Initialize();
    }
}
```

Dùng:

```gdb
n
```

đến dòng:

```cpp
sensor->Initialize();
```

Lúc này mới dùng:

```gdb
p *sensor
```

Sau đó dùng:

```gdb
s
```

để step vào virtual function thật sự.

Nếu sensor hiện tại là Radar:

```text
RadarSensor::Initialize()
```

Nếu sensor hiện tại là Camera:

```text
CameraSensor::Initialize()
```

***

# 11. Quy tắc dùng `n` và `s`

## Dùng `n` khi muốn đi qua

```gdb
n
```

Dùng cho:

* `std::vector`
* `std::unique_ptr`
* `std::make_unique`
* range-based for loop
* iterator
* code thư viện chuẩn

***

## Dùng `s` khi muốn đi vào

```gdb
s
```

Dùng cho:

* function do bạn viết
* constructor do bạn viết
* destructor do bạn viết
* virtual function
* business logic cần kiểm tra

***

# 12. Debug destructor và object lifetime

Đặt breakpoint:

```gdb
b RadarSensor::~RadarSensor
b CameraSensor::~CameraSensor
b ISensor::~ISensor
```

Sau đó chạy:

```gdb
c
```

Khi ra khỏi scope:

```cpp
{
    SensorFusionECU adas_ecu;
}
```

GDB sẽ dừng tại destructor.

Thứ tự mong đợi:

```text
CameraSensor::~CameraSensor()
ISensor::~ISensor()

RadarSensor::~RadarSensor()
ISensor::~ISensor()
```

Lý do:

* `vector` hủy các phần tử.
* `unique_ptr` gọi `delete`.
* `virtual destructor` đảm bảo gọi đúng destructor của derived class.

***

# 13. Dump memory object

Giả sử GDB cho:

```gdb
p adas_ecu.sensors[0]
```

Kết quả:

```text
get() = 0x55555556e430
```

Dump object tại địa chỉ đó:

```gdb
x/4gx 0x55555556e430
```

Bạn sẽ thấy field đầu tiên là `vptr`.

Ví dụ:

```text
0x55555556e430: 0x55555555acd8  0x0000000000000000
```

Trong đó:

```text
0x55555555acd8
```

là địa chỉ vtable.

***

# 14. Dump raw vector storage

Lấy start pointer của vector:

```gdb
p adas_ecu.sensors._M_impl._M_start
```

Sau đó dump memory:

```gdb
x/4gx adas_ecu.sensors._M_impl._M_start
```

Bạn có thể thấy:

```text
0x55555556e3a0: 0x55555556e430  0x55555556e470
```

Ý nghĩa:

* vector storage chứa 2 `unique_ptr`.
* mỗi `unique_ptr` chứa 1 raw pointer.
* raw pointer trỏ tới object thật trong heap.

***

# 15. Xem stack khi breakpoint hit

Khi dừng tại breakpoint:

```gdb
bt
```

Ví dụ khi dừng ở `RadarSensor::Initialize`:

```text
#0 RadarSensor::Initialize()
#1 SensorFusionECU::StartSystem()
#2 main()
```

Ý nghĩa:

* `main()` gọi `StartSystem()`.
* `StartSystem()` gọi virtual function.
* runtime dispatch gọi `RadarSensor::Initialize()`.

***

# 16. Xem biến local và argument

## Local variables

```gdb
info locals
```

***

## Function arguments

```gdb
info args
```

Ví dụ trong member function thường thấy:

```text
this = 0x55555556e430
```

`this` chính là địa chỉ object hiện tại.

***

# 17. Workflow thực tế nên dùng

```gdb
set print pretty on
set print object on
set pagination off

b main
b SensorFusionECU::RegisterSensor
b SensorFusionECU::StartSystem
b SensorFusionECU::ProcessPerception
b RadarSensor::Initialize
b CameraSensor::Initialize
b RadarSensor::ReadData
b CameraSensor::ReadData
b RadarSensor::~RadarSensor
b CameraSensor::~CameraSensor
b ISensor::~ISensor

r
```

Sau đó:

```gdb
n
p adas_ecu.sensors
p *adas_ecu.sensors[0]
info vtbl *adas_ecu.sensors[0]
c
bt
```

***

# 18. Có thể lưu workflow vào file

Tạo file:

```bash
debug_sensor.gdb
```

Nội dung:

```gdb
set print pretty on
set print object on
set pagination off

break main
break SensorFusionECU::RegisterSensor
break SensorFusionECU::StartSystem
break SensorFusionECU::ProcessPerception
break RadarSensor::Initialize
break CameraSensor::Initialize
break RadarSensor::ReadData
break CameraSensor::ReadData
break RadarSensor::~RadarSensor
break CameraSensor::~CameraSensor
break ISensor::~ISensor

run
```

Chạy:

```bash
gdb -x debug_sensor.gdb ./main
```

***

# 19. Tóm tắt workflow chuẩn

```text
1. Build với -g -O0.
2. Start GDB với binary.
3. Set print pretty/object.
4. Break tại main và các function quan trọng.
5. Dùng next để đi qua STL.
6. Dùng step để đi vào code tự viết.
7. Print object, vector, pointer, vtable.
8. Dùng backtrace để hiểu call flow.
9. Debug constructor/destructor để hiểu lifetime.
10. Lưu breakpoint vào file .gdb để tái sử dụng.
```

***

# 20. Bộ lệnh GDB nên nhớ

```gdb
b main
r
n
s
c
p variable
p *pointer
info locals
info args
bt
info breakpoints
delete
disable
enable
info vtbl *object
x/4gx address
set print object on
set print pretty on
```
