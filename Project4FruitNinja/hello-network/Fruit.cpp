//
// Fruit.cpp
//

// Engine includes.
#include "EventCollision.h"
#include "EventOut.h"
#include "EventView.h"
#include "GameManager.h"
#include "LogManager.h"
#include "WorldManager.h"

// Game includes.
#include "game.h"
#include "Fruit.h"
//#include "Points.h"
#include "Sword.h"
//#include "util.h"
#include "Client.h"

// Constructor - supply name of Fruit (matches Sprite).
Fruit::Fruit(std::string name) {

  setType(name);
  if (setSprite(name) != 0)
    LM.writeLog("Fruit::Fruit(): Error! Unable to find sprite: %s",
                name.c_str());
  m_first_out = true; // To ignore first out of bounds (when spawning).
  setSolidness(df::SOFT);
}

// Handle event.
int Fruit::eventHandler(const df::Event *p_e) {

  // Out of bounds event.
  if (p_e -> getType() == df::OUT_EVENT)
    return out((df::EventOut *) p_e);

  // Collision event.
  if (p_e -> getType() == df::COLLISION_EVENT)
    return collide((df::EventCollision *) p_e);

  // Not handled.
  return 0;
}

// Handle out events.
int Fruit::out(const df::EventOut *p_e) {

  if (m_first_out) { // Ignore first out (when spawning).
    m_first_out = false;
    return 1;
  }

  // Each out is a "miss", so lose points.
  /*df::EventView ev(POINTS_STRING, -25, true);
  WM.onEvent(&ev);*/

  // Destroy this Fruit.
  WM.markForDelete(this);

  // Handled.
  return 1;
}

// Handle collision events.
int Fruit::collide(const df::EventCollision *p_e) {

  // Sword collision means ninja sliced this Fruit.
  if (p_e -> getObject1() -> getType() == SWORD_STRING) {

    // Add points.
    /*df::EventView ev(POINTS_STRING, +10, true);
    WM.onEvent(&ev);*/

    // Destroy this Fruit.
    WM.markForDelete(this);
  }

  // Handled.
  return 1;
}

// Destructor.
Fruit::~Fruit() {

  // If inside the game world and engine not shutting down,
  // create explosion and play sound.
    if (df::boxContainsPosition(WM.getBoundary(), getPosition()) &&
        GM.getGameOver() == false) {
        df::explode(getAnimation().getSprite(), getAnimation().getIndex(), getPosition(),
            EXPLOSION_AGE, EXPLOSION_SPEED, EXPLOSION_ROTATE);
    }

  //  // Play "splat" sound.
  //  std::string sound = "splat-" + std::to_string(rand()%6 + 1);
  //  play_sound(sound);
  //}
}

// Setup starting conditions.
void Fruit::start(float speed) {

  df::Vector begin, end;

  // Get world boundaries.
  int world_x = (int) WM.getBoundary().getHorizontal();
  int world_y = (int) WM.getBoundary().getVertical();
  df::Vector world_center(world_x/2.0f, world_y/2.0f);

  // Pick random side (Top, Right, Bottom, Left) to spawn.
  switch (rand() % 4) {

  case 0: // Top.
    begin.setX((float) (rand()%world_x));
    begin.setY(0 - 3.0f);
    end.setX((float) (rand()%world_x));
    end.setY(world_y + 3.0f);
    break;

  case 1: // Right.
    begin.setX(world_x + 3.0f);
    begin.setY((float) (rand()%world_y));
    end.setX(0 - 3.0f);
    end.setY((float) (rand()%world_y));
    break;

  case 2: // Bottom.
    begin.setX((float) (rand()%world_x));
    begin.setY(world_y + 3.0f);
    end.setX((float) (rand()%world_x));
    end.setY(0 - 3.0f);
    break;
    
  case 3: // Left.
    begin.setX(0 - 3.0f);
    begin.setY((float) (rand()%world_y));
    end.setX(world_x + 3.0f);
    end.setY((float) (rand()%world_y));
    break;

  default:
    break;
  }

  // Move Object into position.
  WM.moveObject(this, begin);

  // Set velocity towards opposite side.
  df::Vector velocity = end - begin;
  velocity.normalize();
  setDirection(velocity);
  setSpeed(speed);

  // Predict the next position based on velocity, moving the object forward by 2 ticks.
  //df::Vector predicted_pos = getPosition();

  //// Move the object by multiplying the velocity by 2 (simulating 2 ticks of latency).
  //int adjusted_velocity_x = velocity.getX() * 10;
  //int adjusted_velocity_y = velocity.getY() * 10;
  //
  //int px = predicted_pos.getX() + adjusted_velocity_x;
  //int py = predicted_pos.getY() + adjusted_velocity_y;

  //df::Vector predict(px / 2.0f, py / 2.0f);


  //// Move the object to the predicted position.
  //WM.moveObject(this, predict);
}

// Serialize modified attributes to stream.
int Fruit::serialize(std::stringstream* p_ss, unsigned int attr) {

    LM.writeLog(20, "Fruit::serialize(): attr is %s",
        df::maskToString(attr).c_str());

    // Serialize parent first. 
    if (Object::serialize(p_ss, attr))
        LM.writeLog(20, "Fruit::serialize(): error calling Object serialize");

    // Serialize remaining attributes.
    p_ss->write(reinterpret_cast<char*>(&m_first_out), sizeof(m_first_out));

    if (p_ss->good())
        return 0;  // All is well.
    else
        return -1; // Error.
}

// Deserialize stream to attributes and apply.
int Fruit::deserialize(std::stringstream* p_ss, unsigned int* p_a) {

    LM.writeLog(20, "Fruit::deserialize():");

    // Deserialize parent, first.
    int ret = Object::deserialize(p_ss, p_a);
    if (ret != 0) {
        LM.writeLog("Fruit::deserialize(): Error calling Object::deserialize().");
        return ret;
    }

    // Deserialize local attributes.
    bool first_out;
    p_ss->read(reinterpret_cast<char*>(&first_out), sizeof(first_out));
    m_first_out = first_out;
    LM.writeLog(20, "Fruit::deserialize(): m_first_out is %s",
        m_first_out ? "true" : "false");

    if (p_ss->good())
        return 0;  // All is well.
    else
        return -1; // Error.
}

