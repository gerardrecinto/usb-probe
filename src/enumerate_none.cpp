#include "usbprobe/usbprobe.hpp"

namespace usbprobe {
std::vector<Device> enumerate() { return {}; }
bool has_libusb() { return false; }
}  // namespace usbprobe
