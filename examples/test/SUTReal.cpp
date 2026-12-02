// Compiles the unmodified SUT.cpp with the same "virtual" injection as the stub header,
// so internal calls dispatch through the vtable.
#define Calc virtual Calc
#define Process virtual Process
#define Name virtual Name
#define Reset virtual Reset
#define Double virtual Double
#define Increment virtual Increment
#define protected public
#define private public
#include "SUT.h"
#undef Calc
#undef Process
#undef Name
#undef Reset
#undef Double
#undef Increment
#undef private
#undef protected
#include "../src/SUT.cpp"
