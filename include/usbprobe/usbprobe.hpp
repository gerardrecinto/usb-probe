#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace usbprobe {

struct Device {
    uint8_t bus = 0;
    uint8_t address = 0;
    uint16_t vendor_id = 0;
    uint16_t product_id = 0;
    uint8_t device_class = 0;
    std::string product;  // empty when the device cannot be opened
    bool operator==(const Device& o) const {
        return bus == o.bus && address == o.address && vendor_id == o.vendor_id && product_id == o.product_id;
    }
};

struct Diff {
    std::vector<Device> added;
    std::vector<Device> removed;
};

// Returns the devices currently attached. Implemented with libusb, or empty when built without it.
std::vector<Device> enumerate();
bool has_libusb();

const char* class_name(uint8_t device_class);
std::string format_table(const std::vector<Device>& devices);
std::string format_json(const std::vector<Device>& devices);
Diff diff(const std::vector<Device>& before, const std::vector<Device>& after);

// Polls an enumerator on its own thread and reports attach and detach events.
// The callback runs on the monitor thread. stop() is safe to call from any thread and from the callback's owner.
class Monitor {
public:
    using Enumerator = std::function<std::vector<Device>()>;
    using Callback = std::function<void(const Diff&)>;
    Monitor(Enumerator enumerator, Callback callback, std::chrono::milliseconds interval);
    ~Monitor();
    Monitor(const Monitor&) = delete;
    Monitor& operator=(const Monitor&) = delete;
    void start();
    void stop();

private:
    void run();
    Enumerator enumerator_;
    Callback callback_;
    std::chrono::milliseconds interval_;
    std::mutex mu_;
    std::condition_variable cv_;
    bool stopping_ = false;
    std::vector<Device> known_;
    std::thread thread_;
};

}  // namespace usbprobe
