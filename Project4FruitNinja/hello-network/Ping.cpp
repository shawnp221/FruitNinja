//
// Ping.cpp
//

// Engine includes
#include "Event.h"
#include "EventStep.h"
#include "LogManager.h"

// Game includes.
#include "Ping.h"

Ping::Ping() {
    setType(PING_STRING);
    setLocation(df::TOP_RIGHT);
    setViewString(PING_STRING);
    setColor(df::WHITE);
    setValue(0);
}

void Ping::setValue(int value) {

    // Call parent.
    ViewObject::setValue(value);

    // If less than 0, set to 0.
    if (getValue() < 0)
        ViewObject::setValue(0);
}
