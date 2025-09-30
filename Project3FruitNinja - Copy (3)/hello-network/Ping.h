//
// Ping.h
// 
#ifndef PING_H
#define PING_H

// Engine includes.
#include "Event.h"
#include "ViewObject.h"

const std::string PING_STRING = "Ping";

class Ping : public df::ViewObject {

public:

	// Constructor.
	Ping();

	// Set value.
	void setValue(int value) override;
};

#endif  // PING_H