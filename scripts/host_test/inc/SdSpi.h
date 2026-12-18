#pragma once
// Host stand-in for CHSd's sd:: (main.cpp): a card that is in or out.
#include <stdint.h>
namespace sd {
    extern bool present;
    bool init();
}
