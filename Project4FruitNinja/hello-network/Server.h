//
// Server.h
//

// Engine includes.
#include "Event.h"
#include "EventNetwork.h"
#include "Object.h"
#include <map> // for storing swords by socket index
#include "Sword.h"
#include "Fruit.h"
#include "Timer.h"
#include "Points.h"
#include "ResourceManager.h"
#include "Ping.h"

class Server : public df::Object {

 private:
  // Handle data.
  int handleData(const df::EventNetwork *p_e);
  std::map<int, Sword*> swords;

public:
  Server();

  // Handle event.
  // Return 0 if ignored, else 1.
  int eventHandler(const df::Event *p_e) override;
  void sendTimerInitialization(Timer *timer);
  void sendPointsInitialization(Points *points);
  static Server* getInstance();
  std::stringstream p_ss;
  unsigned int attr = ~0;  // Assuming some attributes mask
  unsigned int p_a = ~0;
};


