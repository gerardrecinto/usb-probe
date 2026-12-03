#include "usbprobe/usbprobe.hpp"

namespace usbprobe {

Monitor::Monitor(Enumerator e, Callback c, std::chrono::milliseconds interval)
    : enumerator_(std::move(e)), callback_(std::move(c)), interval_(interval) {}

Monitor::~Monitor() { stop(); }

void Monitor::start() {
    std::lock_guard<std::mutex> lock(mu_);
    if (thread_.joinable()) return;
    stopping_ = false;
    // Baseline is taken here, so a device attached after start() returns is always reported.
    known_ = enumerator_();
    thread_ = std::thread([this] { run(); });
}

void Monitor::stop() {
    std::thread t;
    {
        std::lock_guard<std::mutex> lock(mu_);
        stopping_ = true;
        t = std::move(thread_);
    }
    cv_.notify_all();
    if (t.joinable()) t.join();
}

void Monitor::run() {
    std::unique_lock<std::mutex> lock(mu_);
    while (!stopping_) {
        if (cv_.wait_for(lock, interval_, [this] { return stopping_; })) break;
        lock.unlock();
        std::vector<Device> now = enumerator_();
        Diff d = diff(known_, now);
        if (!d.added.empty() || !d.removed.empty()) callback_(d);
        known_ = std::move(now);
        lock.lock();
    }
}

}  // namespace usbprobe
