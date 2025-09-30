//
// Sword.h
//

#ifndef SWORD_H
#define SWORD_H

// Engine includes.
#include "Color.h"
#include "EventKeyboard.h"
#include "EventMouse.h"
#include "EventStep.h"
#include "Object.h"
#include "Fruit.h"
#include "Points.h"

const char SWORD_CHAR = '+';
const std::string SWORD_STRING = "Sword";

class Sword : public df::Object {

 private:
  int m_sliced;              // fruits sliced this move
  int m_old_sliced;          // previous sliced
 

  // Handle mouse event.
  int mouse(const df::EventMouse *p_e);

  // Handle keyboard event.
  //int keyboard(const df::EventKeyboard *p_e);


public:

  // Constructor.
	Sword();
  Sword(int socketIndex);

  int socketIndex;
  // Handle events.
  int eventHandler(const df::Event *p_e) override;
  // Handle step event.
  int step(const df::EventStep *p_e);
  // Draw.
  int draw(void) override;
  void create_trail(df::Vector p1, df::Vector p2, df::Color colorInput);
  df::Color m_color;         // trail color
  df::Vector m_old_position; // previous position
  void serializeDestroyFruit(Fruit* p_f);
  void sendPoints(Points* point);
  int serialize(std::stringstream* p_ss, unsigned int attr) override;

  int deserialize(std::stringstream* p_ss, unsigned int* p_a) override;
};

#endif // SWORD_H
