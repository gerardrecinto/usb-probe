#include <algorithm>
#include <cstdio>
#include <sstream>

#include "usbprobe/usbprobe.hpp"

namespace usbprobe {

const char* class_name(uint8_t c) {
    switch (c) {
        case 0x00: return "per-interface";
        case 0x01: return "audio";
        case 0x02: return "communications";
        case 0x03: return "hid";
        case 0x05: return "physical";
        case 0x06: return "image";
        case 0x07: return "printer";
        case 0x08: return "mass-storage";
        case 0x09: return "hub";
        case 0x0a: return "cdc-data";
        case 0x0b: return "smart-card";
        case 0x0e: return "video";
        case 0x0f: return "personal-healthcare";
        case 0xe0: return "wireless";
        case 0xef: return "miscellaneous";
        case 0xfe: return "application-specific";
        case 0xff: return "vendor-specific";
        default: return "unknown";
    }
}

static std::string hex4(uint16_t v) {
    char b[8];
    std::snprintf(b, sizeof b, "%04x", v);
    return b;
}

static std::string json_escape(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += static_cast<char>(c); }
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += static_cast<char>(c);
    }
    return o;
}

std::string format_table(const std::vector<Device>& devices) {
    std::ostringstream o;
    o << "BUS ADDR VID:PID    CLASS          PRODUCT\n";
    for (const auto& d : devices) {
        char line[160];
        std::snprintf(line, sizeof line, "%03u %03u  %s:%s  %-14s %s\n", d.bus, d.address, hex4(d.vendor_id).c_str(),
                      hex4(d.product_id).c_str(), class_name(d.device_class), d.product.c_str());
        o << line;
    }
    return o.str();
}

std::string format_json(const std::vector<Device>& devices) {
    std::ostringstream o;
    o << "[";
    for (size_t i = 0; i < devices.size(); ++i) {
        const auto& d = devices[i];
        if (i) o << ",";
        o << "{\"bus\":" << unsigned(d.bus) << ",\"address\":" << unsigned(d.address) << ",\"vid\":\"" << hex4(d.vendor_id)
          << "\",\"pid\":\"" << hex4(d.product_id) << "\",\"class\":\"" << class_name(d.device_class) << "\",\"product\":\""
          << json_escape(d.product) << "\"}";
    }
    o << "]";
    return o.str();
}

Diff diff(const std::vector<Device>& before, const std::vector<Device>& after) {
    Diff d;
    for (const auto& a : after)
        if (std::find(before.begin(), before.end(), a) == before.end()) d.added.push_back(a);
    for (const auto& b : before)
        if (std::find(after.begin(), after.end(), b) == after.end()) d.removed.push_back(b);
    return d;
}

}  // namespace usbprobe
