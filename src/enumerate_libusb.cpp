#include <libusb.h>

#include "usbprobe/usbprobe.hpp"

namespace usbprobe {

bool has_libusb() { return true; }

std::vector<Device> enumerate() {
    std::vector<Device> out;
    libusb_context* ctx = nullptr;
    if (libusb_init(&ctx) != 0) return out;
    libusb_device** list = nullptr;
    ssize_t n = libusb_get_device_list(ctx, &list);
    for (ssize_t i = 0; i < n; ++i) {
        libusb_device_descriptor desc;
        if (libusb_get_device_descriptor(list[i], &desc) != 0) continue;
        Device d;
        d.bus = libusb_get_bus_number(list[i]);
        d.address = libusb_get_device_address(list[i]);
        d.vendor_id = desc.idVendor;
        d.product_id = desc.idProduct;
        d.device_class = desc.bDeviceClass;
        libusb_device_handle* h = nullptr;
        if (desc.iProduct != 0 && libusb_open(list[i], &h) == 0) {
            unsigned char buf[128] = {0};
            int len = libusb_get_string_descriptor_ascii(h, desc.iProduct, buf, sizeof buf - 1);
            if (len > 0) d.product.assign(reinterpret_cast<char*>(buf), static_cast<size_t>(len));
            libusb_close(h);
        }
        out.push_back(std::move(d));
    }
    if (list) libusb_free_device_list(list, 1);
    libusb_exit(ctx);
    return out;
}

}  // namespace usbprobe
