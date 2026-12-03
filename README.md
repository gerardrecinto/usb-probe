# usb-probe

**Live site:** https://gerardrecinto.github.io/usb-probe/

List USB devices and watch them attach and detach. C++17, CMake, libusb-1.0, one background thread. Builds on Linux, macOS and Windows.

```
BUS ADDR VID:PID    CLASS          PRODUCT
001 003  0bda:1100  per-interface  HID Device
001 002  0bda:0409  hub            USB3.2 Hub
001 001  0bda:5409  hub            USB2.1 Hub
000 005  343c:5361  unknown        USB Type-C Digital AV Adapter
000 004  05e3:0764  per-interface  USB Storage
```

## Build and run

Needs CMake 3.16+ and a C++17 compiler. libusb is optional: with it, `list` reads real devices.

```bash
# macOS: brew install libusb   Debian/Ubuntu: sudo apt install libusb-1.0-0-dev
git clone https://github.com/gerardrecinto/usb-probe.git && cd usb-probe
cmake -S . -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/usbprobe list
./build/usbprobe list --json
./build/usbprobe watch --seconds 30      # plug and unplug something
```

Without libusb (`-DUSBPROBE_WITH_LIBUSB=OFF`, or libusb not installed) the tool still builds and the tests still run. `list` then prints an empty table and says so on stderr.

## How it works

| Piece | What it does |
|---|---|
| `enumerate()` | Opens a libusb context, reads each device descriptor, tries to read the product string, frees everything before returning. Devices that cannot be opened keep an empty product name. |
| `diff()` | Pure function: two snapshots in, added and removed devices out. Devices are matched on bus, address, VID and PID. |
| `Monitor` | Takes a baseline snapshot in `start()`, then polls on its own thread and calls back with the diff. `stop()` wakes the thread through a condition variable, so it returns at once even with a 60 second interval, and is safe to call twice or from two threads. |

## Choices

- **Polling, not libusb hotplug callbacks.** Hotplug callbacks are not supported on every platform libusb runs on, Windows included. Polling works everywhere and costs one enumeration per interval. Switch to callbacks if you need sub-second latency on Linux or macOS only.
- **One context per enumeration.** Simple and leak-free. It costs a few hundred microseconds per call, which does not matter at a 500 ms interval.
- **Baseline taken in `start()`.** A first version took it on the monitor thread, and a unit test caught a device attached right after `start()` being folded into the baseline and never reported.

## Tests

`ctest` runs 6 checks with no framework: class names, table and JSON output including quote escaping, the diff, attach and detach seen by a monitor on a fake device list, prompt and repeated `stop()`, and 50 rounds of two threads calling `stop()` at once.
