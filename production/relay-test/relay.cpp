#include "relay.h"

struct RelayInfoStruct RelayInfo[] = {
#define D(A, B, C, D) {B, C, D}
    RELAY_LIST
#undef D
    {nullptr, '\0', nullptr}
};

#ifndef RELAY_ACME
Saint Saint1(1);	// First saint relay
Saint Saint2(0);	// Second saint relay
#endif // RELAY_ACME


