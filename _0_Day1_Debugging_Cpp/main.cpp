#include <iostream>
#include <vector>
#include <memory>
#include <string>

// 1. Interface (Lớp trừu tượng cơ sở)
class ISensor {
public:
    // QUAN TRỌNG: Luôn phải có virtual destructor ở Base class
    // Nếu không có, khi unique_ptr bị hủy, nó sẽ không gọi destructor của lớp con (gây rò rỉ bộ nhớ)
    virtual ~ISensor() {
        std::cout << "[ISensor] Hủy Interface cảm biến.\n";
    }

    // Các phương thức thuần ảo (Pure virtual functions)
    virtual void Initialize() = 0;
    virtual void ReadData() = 0;
};

// 2. Các lớp con (Derived classes) implement Interface
class RadarSensor : public ISensor {
public:
    RadarSensor() { std::cout << "[Radar] Khởi tạo object RadarSensor.\n"; }
    ~RadarSensor() override { std::cout << "[Radar] Hủy object RadarSensor.\n"; }

    void Initialize() override {
        std::cout << " -> Đang cấu hình Radar tần số 77GHz...\n";
    }

    void ReadData() override {
        std::cout << " -> Dữ liệu Radar: [Point Cloud, Object ID: 12, Distance: 50m]\n";
    }
};

class CameraSensor : public ISensor {
public:
    CameraSensor() { std::cout << "[Camera] Khởi tạo object CameraSensor.\n"; }
    ~CameraSensor() override { std::cout << "[Camera] Hủy object CameraSensor.\n"; }

    void Initialize() override {
        std::cout << " -> Đang cấu hình Camera độ phân giải 4K, 60fps...\n";
    }

    void ReadData() override {
        std::cout << " -> Dữ liệu Camera: [Image Frame, Bounding Box: Pedestrian]\n";
    }
};

// 3. Hệ thống quản lý trung tâm (Sử dụng tính đa hình)
class SensorFusionECU {
private:
    // Mảng chứa các con trỏ interface. 
    // unique_ptr đảm bảo ECU sở hữu độc quyền các cảm biến này.
    std::vector<std::unique_ptr<ISensor>> sensors;

public:
    // Hàm thêm cảm biến vào hệ thống
    // Chú ý: Phải nhận bằng giá trị (pass-by-value) và dùng std::move 
    // vì unique_ptr không cho phép copy.
    void RegisterSensor(std::unique_ptr<ISensor> sensor) {
        sensors.push_back(std::move(sensor));
    }

    // Hàm gọi tất cả các cảm biến
    void StartSystem() {
        std::cout << "\n=== BẮT ĐẦU KHỞI CHẠY HỆ THỐNG ===\n";
        for (const auto& sensor : sensors) {
            // TÍNH ĐA HÌNH: Trình biên dịch tự động biết sensor đang trỏ tới 
            // Radar hay Camera để gọi đúng hàm Initialize() tương ứng.
            sensor->Initialize();
        }
    }

    void ProcessPerception() {
        std::cout << "\n=== THU THẬP DỮ LIỆU ===\n";
        for (const auto& sensor : sensors) {
            sensor->ReadData();
        }
        std::cout << "==========================\n\n";
    }
};

int main() {
    std::cout << "--- BẬT NGUỒN ECU ---\n";
    {
        SensorFusionECU adas_ecu;

        // Dùng std::make_unique để tạo object và gán vào unique_ptr
        // Ép kiểu ngầm định (upcasting) từ unique_ptr<RadarSensor> sang unique_ptr<ISensor>
        adas_ecu.RegisterSensor(std::make_unique<RadarSensor>());
        adas_ecu.RegisterSensor(std::make_unique<CameraSensor>());

        adas_ecu.StartSystem();
        adas_ecu.ProcessPerception();

    } // Khi ra khỏi scope này, adas_ecu bị hủy.
      // -> vector 'sensors' bị hủy.
      // -> các unique_ptr bên trong tự động gọi lệnh delete.
      // -> Virtual destructor hoạt động, gọi chính xác destructor của Radar và Camera!

    std::cout << "--- TẮT NGUỒN ECU ---\n";
    return 0;
}