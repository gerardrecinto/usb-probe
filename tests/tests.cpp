#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>

#include "usbprobe/usbprobe.hpp"

using namespace usbprobe;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static Device dev(uint8_t addr, uint16_t vid, uint16_t pid, uint8_t cls, const char* name = "") {
    Device d; d.bus = 1; d.address = addr; d.vendor_id = vid; d.product_id = pid; d.device_class = cls; d.product = name;
    return d;
}

static void test_class_names() {
    CHECK(std::string(class_name(0x09)) == "hub");
    CHECK(std::string(class_name(0x08)) == "mass-storage");
    CHECK(std::string(class_name(0x42)) == "unknown");
}

static void test_formats() {
    std::vector<Device> v{dev(2, 0x05ac, 0x8600, 0x00, "Say \"hi\"")};
    std::string j = format_json(v);
    CHECK(j == "[{\"bus\":1,\"address\":2,\"vid\":\"05ac\",\"pid\":\"8600\",\"class\":\"per-interface\",\"product\":\"Say \\\"hi\\\"\"}]");
    CHECK(format_json({}) == "[]");
    CHECK(format_table(v).find("05ac:8600") != std::string::npos);
}

static void test_diff() {
    std::vector<Device> a{dev(1, 1, 1, 9), dev(2, 2, 2, 8)};
    std::vector<Device> b{dev(2, 2, 2, 8), dev(3, 3, 3, 3)};
    Diff d = diff(a, b);
    CHECK(d.added.size() == 1 && d.added[0].address == 3);
    CHECK(d.removed.size() == 1 && d.removed[0].address == 1);
    Diff none = diff(a, a);
    CHECK(none.added.empty() && none.removed.empty());
}

static void test_monitor_sees_attach_and_detach() {
    std::mutex mu;
    std::vector<Device> current{dev(1, 1, 1, 9)};
    std::atomic<int> added{0}, removed{0};
    Monitor m([&] { std::lock_guard<std::mutex> l(mu); return current; },
              [&](const Diff& d) { added += int(d.added.size()); removed += int(d.removed.size()); },
              std::chrono::milliseconds(10));
    m.start();
    { std::lock_guard<std::mutex> l(mu); current.push_back(dev(2, 2, 2, 8)); }
    for (int i = 0; i < 200 && added.load() < 1; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    { std::lock_guard<std::mutex> l(mu); current.erase(current.begin()); }
    for (int i = 0; i < 200 && removed.load() < 1; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    m.stop();
    CHECK(added.load() == 1);
    CHECK(removed.load() == 1);
}

static void test_stop_is_prompt_and_repeatable() {
    Monitor m([] { return std::vector<Device>{}; }, [](const Diff&) {}, std::chrono::milliseconds(60000));
    m.start();
    auto t0 = std::chrono::steady_clock::now();
    m.stop();
    m.stop();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    CHECK(ms < 1000);
}

static void test_concurrent_stop() {
    for (int round = 0; round < 50; ++round) {
        Monitor m([] { return std::vector<Device>{}; }, [](const Diff&) {}, std::chrono::milliseconds(1));
        m.start();
        std::thread a([&] { m.stop(); });
        std::thread b([&] { m.stop(); });
        a.join();
        b.join();
    }
}

int main() {
    test_class_names();
    test_formats();
    test_diff();
    test_monitor_sees_attach_and_detach();
    test_stop_is_prompt_and_repeatable();
    test_concurrent_stop();
    if (failures) { std::printf("%d failed\n", failures); return 1; }
    std::printf("all tests passed\n");
    return 0;
}
