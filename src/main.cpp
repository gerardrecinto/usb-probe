#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <mutex>
#include <thread>

#include "usbprobe/usbprobe.hpp"

static int usage() {
    std::fprintf(stderr, "usage: usbprobe list [--json]\n       usbprobe watch [--seconds N] [--interval-ms N]\n");
    return 2;
}

int main(int argc, char** argv) {
    if (argc < 2) return usage();
    std::string cmd = argv[1];
    if (cmd == "list") {
        bool json = argc > 2 && std::strcmp(argv[2], "--json") == 0;
        auto devices = usbprobe::enumerate();
        std::cout << (json ? usbprobe::format_json(devices) : usbprobe::format_table(devices));
        if (json) std::cout << "\n";
        if (!usbprobe::has_libusb()) std::fprintf(stderr, "built without libusb: no devices are read\n");
        return 0;
    }
    if (cmd == "watch") {
        int seconds = 10, interval = 500;
        for (int i = 2; i + 1 < argc; i += 2) {
            if (!std::strcmp(argv[i], "--seconds")) seconds = std::atoi(argv[i + 1]);
            else if (!std::strcmp(argv[i], "--interval-ms")) interval = std::atoi(argv[i + 1]);
            else return usage();
        }
        std::mutex out;
        usbprobe::Monitor m(usbprobe::enumerate, [&](const usbprobe::Diff& d) {
            std::lock_guard<std::mutex> l(out);
            if (!d.added.empty()) std::cout << "attached\n" << usbprobe::format_table(d.added);
            if (!d.removed.empty()) std::cout << "detached\n" << usbprobe::format_table(d.removed);
            std::cout.flush();
        }, std::chrono::milliseconds(interval));
        m.start();
        std::this_thread::sleep_for(std::chrono::seconds(seconds));
        m.stop();
        return 0;
    }
    return usage();
}
