#include "clothes_capture_selection.h"
#include <cstdlib>

int main() {
    uint32_t id = 0;
    std::string name = "jacket@8a96d500";
    if (!ParseCaptureKit(name, id) || name != "jacket" || id != 0x8a96d500u) return 1;
    name = "shirt@ABCDEF01";
    if (!ParseCaptureKit(name, id) || id != 0xabcdef01u) return 2;
    for (const char* invalid : {"shirt#3", "shirt@123", "shirt@1234567z", "shirt@123456789"}) {
        name = invalid;
        if (ParseCaptureKit(name, id) || name != invalid) return 3;
    }
    return 0;
}
