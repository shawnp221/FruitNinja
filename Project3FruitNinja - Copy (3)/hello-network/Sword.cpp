//
// Sword.cpp
//

// Engine includes.
#include "DisplayManager.h"
#include "EventCollision.h"
#include "EventKeyboard.h"
#include "EventMouse.h"
#include "EventView.h"
#include "Fader.h"
#include "GameManager.h"
#include "LogManager.h"
#include "ResourceManager.h"
#include "WorldManager.h"
#include "game.h"
#include "NetworkManager.h"

// Game includes.
#include "Fruit.h"
//#include "Grocer.h"
//#include "Kudos.h"
#include "Sword.h"
//#include "Timer.h"
//#include "util.h"
#include "Server.h"
#include "Points.h"

// Constructor.
Sword::Sword() {

    setType(SWORD_STRING);
    setSolidness(df::SPECTRAL);
    setAltitude(df::MAX_ALTITUDE); // Make Sword in foreground.

    registerInterest(df::MSE_EVENT);
    registerInterest(df::KEYBOARD_EVENT);
    registerInterest(df::STEP_EVENT);

    // Start sword in center of world.
    df::Vector p(WM.getBoundary().getHorizontal() / 2,
        WM.getBoundary().getVertical() / 2);
    setPosition(p);

    m_old_position = getPosition();
    m_color = df::CYAN;
    m_sliced = 0;
    m_old_sliced = 0;
}

Sword::Sword(int socket_Index) {

  setType(SWORD_STRING);
  setSolidness(df::SPECTRAL);
  setAltitude(df::MAX_ALTITUDE); // Make Sword in foreground.

  registerInterest(df::MSE_EVENT);
  registerInterest(df::KEYBOARD_EVENT);
  registerInterest(df::STEP_EVENT);
  
  // Start sword in center of world.
  df::Vector p(WM.getBoundary().getHorizontal()/2,
               WM.getBoundary().getVertical()/2);
  setPosition(p);

  m_old_position = getPosition();
  m_color = df::CYAN;
  m_sliced = 0;
  m_old_sliced = 0;
  socketIndex = socket_Index;
}

// Handle event.
// Return 0 if ignored, else 1.
int Sword::eventHandler(const df::Event *p_e) {

  // Mouse event.
  /*if (p_e->getType() == df::MSE_EVENT)
    return mouse((df::EventMouse *) p_e);*/

  // Step event.
  if (p_e->getType() == df::STEP_EVENT)
    return step((df::EventStep *) p_e);

  // Keyboard event.
  /*if (p_e->getType() == df::KEYBOARD_EVENT)
    return keyboard((df::EventKeyboard *) p_e);*/

  // If get here, have ignored this event.
  return 0;
}

// Handle step event.
int Sword::step(const df::EventStep *p_e) {
    if (this->getId() == 777777 || this->getId() == 212121) {
        // Check if the sword moved since the last step.
        if (m_old_position == getPosition()) {
            m_sliced = 0;
            return 1;
        }

        // Get all solid objects from the world (including fruits).
        df::ObjectList ol = WM.solidObjects();

        // Iterate through all objects and find Fruit objects.
        for (int i = 0; i < ol.getCount(); i++) {
            df::Object* p_o = ol[i];  // Get the current object in the list.

            // Only consider Fruit objects.
            Fruit* p_fruit = dynamic_cast<Fruit*>(p_o);
            if (p_fruit == NULL)
                continue;

            // Predict the new position of the fruit based on its velocity and latency.
            df::Vector pos = p_fruit->getPosition();
            df::Vector vel = p_fruit->getVelocity();

            // Adjust the position based on the velocity and latency ticks.
            float adjustedx = 0;
            float adjustedy = 0;
            if (this->getId() == 777777) {
                float adjustedx = vel.getX() * 10;
                float adjustedy = vel.getY() * 10;
            }
            else {
                float adjustedx = vel.getX() * 2;
                float adjustedy = vel.getY() * 2;
            }

            // Calculate the predicted position for the fruit.
            float px = pos.getX() + adjustedx;
            float py = pos.getY() + adjustedy;

            df::Vector predict(px, py);

            // Set the fruit's position to the predicted position.
            //p_fruit->setPosition(predict);
            WM.moveObject(p_fruit, predict);
            // Make a trail from the last position to the current one (optional).
            // p_fruit->create_trail(p_fruit->getPosition(), p_fruit->m_old_position);

            // Check if the line from the sword's previous position to the current intersects the fruit's bounding box.
            df::Line line(getPosition(), m_old_position);
            df::Box box = getWorldBox(p_fruit);  // Get the fruit's bounding box.

            if (lineIntersectsBox(line, box)) {
                // Trigger collision event and mark the fruit as sliced.
                df::EventCollision c(this, p_fruit, p_fruit->getPosition());
                p_fruit->eventHandler(&c);
                m_sliced += 1;
                LM.writeLog("Fruit cut");

                // Handle points based on the socket index.
                if (socketIndex + 1 == 1) {
                    Points* points = dynamic_cast<Points*>(WM.objectWithId(123456));
                    sendPoints(points);
                }
                else if (socketIndex + 1 == 2) {
                    Points* points = dynamic_cast<Points*>(WM.objectWithId(223456));
                    sendPoints(points);
                }

                // Optionally, spawn kudos for combo slicing.
                // if (m_sliced > 2 && m_sliced > m_old_sliced)
                //    new Kudos();

                m_old_sliced = m_sliced;  // Update sliced count for kudos.
            } // End of box-line check.
        } // End of loop through all objects.

        // If travel far enough, play "swipe" sound.
        float dist = df::distance(getPosition(), m_old_position);
        /*if (dist > 15) {
          std::string sound = "swipe-" + std::to_string(rand()%7 + 1);
          play_sound(sound);
        }*/

        // Lose points for distance traveled.
        int penalty = -1 * (int)(dist / 10.0f);
        df::EventView ev("Points", penalty, true);
        WM.onEvent(&ev);

        m_old_position = getPosition();

        // Handled.
        return 1;
    }
  // Check if moved since last step.
  if (m_old_position == getPosition()) {
    m_sliced = 0;
    return 1;
  }

  // Make a trail from last position to current.
  //create_trail(getPosition(), m_old_position);
  
  // Check if line intersects any Fruit objects.
  df::Line line(getPosition(), m_old_position);
  df::ObjectList ol = WM.solidObjects();
  
  for (int i=0; i<ol.getCount(); i++) {
    
    // Only slice Fruit.
    if (!(dynamic_cast <Fruit *> (ol[i])))
      continue;
    
    // If line from previous position intersects --> slice!
    df::Object *p_o = ol[i];
    df::Box box = getWorldBox(p_o);
    if (lineIntersectsBox(line, box)) {
      df::EventCollision c(this, p_o, p_o->getPosition());
      p_o -> eventHandler(&c);
      m_sliced += 1;
      LM.writeLog("Fruit cut");
      //Points* points = new Points();
      if (socketIndex + 1 == 1) {
          Points* points = dynamic_cast<Points*>(WM.objectWithId(123456));
          sendPoints(points);
      }
      else if (socketIndex + 1 == 2) {
          Points* points = dynamic_cast<Points*>(WM.objectWithId(223456));
          sendPoints(points);
      }
      //sendPoints(points);
     /* int sock = (this->socketIndex) + 1;
      Points* p_score = new Points();
      p_score->setLocation(df::BOTTOM_LEFT);
      p_score->setColor(df::CYAN);*/
      /*char view_string[50];
      snprintf(view_string, sizeof(view_string), "Player %d:", sock);*/
      //p_score->setViewString("Player 1:");
      //p_score->setViewString(view_string);
      //Server::getInstance()->sendPointsInitialization(p_score);
     /* Server *s = new Server();
      s->sendPointsInitialization(p_score);*/
      
      // Spawn kudos for combo.
      /*if (m_sliced > 2 && m_sliced > m_old_sliced)
        new Kudos();*/
      
      m_old_sliced = m_sliced;
      
    } // End of box-line check.
    
  } // End of loop through all objects.
  
  // If travel far enough, play "swipe" sound.
  float dist = df::distance(getPosition(), m_old_position);
  /*if (dist > 15) {
    std::string sound = "swipe-" + std::to_string(rand()%7 + 1);
    play_sound(sound);
  }*/
  
  // Lose points for distance traveled.
  int penalty = -1 * (int)(dist/10.0f);
  df::EventView ev("Points", penalty, true);
  WM.onEvent(&ev);
  
  m_old_position = getPosition();

  // Handled.
  return 1;
}

// Handle mouse event.
int Sword::mouse(const df::EventMouse *p_e) {

  // If "move", change position to mouse position.
  if (p_e -> getMouseAction() == df::MOVED) {
    setPosition(p_e -> getMousePosition());
    return 1;
  }
  
  // If get here, not handled.
  return 0;
}



// Handle keyboard event.
//int Sword::keyboard(const df::EventKeyboard *p_e) {
//
//  if (p_e->getKey() == df::Keyboard::Q &&
//     p_e->getKeyboardAction() == df::KEY_PRESSED) {
//
//    // Tell Grocer game over.
//    df::ObjectList ol = WM.objectsOfType(GROCER_STRING);
//    if (ol.getCount() > 0 && (dynamic_cast <Grocer *> (ol[0]))) {
//      Grocer *p_g = dynamic_cast <Grocer *> (ol[0]);
//      p_g->gameOver();
//    }
//    
//    // Set Timer to 0.
//    ol = WM.objectsOfType(TIMER_STRING);
//    if (ol.getCount() > 0 && (dynamic_cast <Timer *> (ol[0]))) {
//      Timer *p_t = dynamic_cast <Timer *> (ol[0]);
//      p_t->setValue(0);
//    }
//
//    return 1;
//  }
//
//  // If get here, not handled.
//  return 0;
//}


// Draw sword on window.
int Sword::draw() {
  return DM.drawCh(getPosition(), SWORD_CHAR, m_color);
}

// Serialize modified attributes to stream.
int Sword::serialize(std::stringstream* p_ss, unsigned int attr) {

    LM.writeLog(20, "Sword::serialize(): attr is %s",
        df::maskToString(attr).c_str());

    // Serialize parent first. 
    if (Object::serialize(p_ss, attr))
        LM.writeLog(20, "Sword::serialize(): error calling Object serialize");

    // Serialize remaining attributes.
    p_ss->write(reinterpret_cast<char*>(&m_color), sizeof(m_color));
    LM.writeLog("\tCOLOR: %s", df::toString(m_color).c_str());

    m_old_position.serialize(p_ss);
    LM.writeLog("\tPOSITION: %s", m_old_position.toString().c_str());

    /*p_ss->write(reinterpret_cast<char*>(&m_sliced), sizeof(m_sliced));
    LM.writeLog(25, "\tSLICED: %s", df::toString(m_sliced).c_str());

    p_ss->write(reinterpret_cast<char*>(&m_old_sliced), sizeof(m_old_sliced));
    LM.writeLog(25, "\tOLD_SLICED: %s", df::toString(m_old_sliced).c_str());*/

    if (p_ss->good())
        return 0;  // All is well.
    else
        return -1; // Error.
}

// Deserialize stream to attributes and apply.
int Sword::deserialize(std::stringstream* p_ss, unsigned int* p_a) {

    LM.writeLog(20, "Sword::deserialize():");

    // Deserialize parent, first.
    int ret = Object::deserialize(p_ss, p_a);
    if (ret != 0) {
        LM.writeLog("Sword::deserialize(): Error!  Calling Object::deserialize().");
        return ret;
    }

    // Deserialize local attributes.
    df::Color color;
    p_ss->read(reinterpret_cast<char*>(&color), sizeof(color));
    m_color = color;
    LM.writeLog("\tCOLOR: %s", df::toString(m_color).c_str());

    df::Vector pos;
    pos.deserialize(p_ss);
    m_old_position = pos;
    LM.writeLog("\tPOSITION: %s", m_old_position.toString().c_str());

   /* int sliced;
    p_ss->read(reinterpret_cast<char*>(&sliced), sizeof(sliced));
    m_sliced = sliced;
    LM.writeLog(25, "\tSLICED: %s", df::toString(m_old_sliced).c_str());

    int old_sliced;
    p_ss->read(reinterpret_cast<char*>(&old_sliced), sizeof(old_sliced));
    m_old_sliced = sliced;
    LM.writeLog(25, "\tOLD_SLICED: %s", df::toString(m_old_sliced).c_str());*/

    if (p_ss->good())
        return 0;  // All is well.
    else
        return -1; // Error.
}


void Sword::create_trail(df::Vector p1, df::Vector p2, df::Color colorInput) {

    const float size = 2;
    const int age = 20;
    const int opacity = 255;
    const df::Color color = colorInput;
    unsigned char r, g, b;
    df::colorToRGB(color, r, g, b);

    // Calculate step size for interpolation.
    float dist = df::distance(p1, p2) * 10;
    float dX = (p1.getX() - p2.getX()) / (dist + 1.0f);
    float dY = (p1.getY() - p2.getY()) / (dist + 1.0f);

    // Create Fader particles on line from p1 to p2.
    for (int i = 0; i < dist; i++) {
        float x = p2.getX() + dX * i;
        float y = p2.getY() + dY * i;
        df::Fader* p_f = new df::Fader(size, age, opacity, r, g, b);
        p_f->setPosition(df::Vector(x, y));
    }
}

void Sword::serializeDestroyFruit(Fruit* p_f) {

    //int swordID = this->socketIndex;
    std::stringstream p_ss;
    unsigned int attr = ~0;  // Assuming some attributes mask.
    p_f->serialize(&p_ss, attr);
    std::string serialized_data = p_ss.str();
    LM.writeLog("Serialized Fruit Data: %s", serialized_data.c_str());


    // Get the object's ID and type.
    int object_id = p_f->getId();
    std::string object_type = "DestroyFruit";  // Object type for Fruit
    int object_type_len = sizeof(object_type);

    // Calculate message size
    int msg_size = sizeof(int)                // message size
        + sizeof(MessageType)      // message type
        + sizeof(int)              // object id
        + sizeof(int)              // object type length
        + object_type_len          // object type string length
        + (int)serialized_data.size();  // serialized data

    // Allocate buffer for message
    char* msg_buff = (char*)malloc(msg_size);
    if (!msg_buff) {
        LM.writeLog("Sword::serializeDestroyFruit(): Error! Cannot allocate msg_buff (%d)", msg_size);
        return;  // Handle error.
    }

    // Clear the buffer.
    memset(msg_buff, 0, msg_size);

    // Set message size.
    memcpy(msg_buff, &msg_size, sizeof(int));

    // Set message type (choose appropriate message type).
    MessageType msg_type = MessageType::SYNC;
    memcpy(msg_buff + sizeof(int), &msg_type, sizeof(MessageType));

    // Copy the object ID.
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType), &object_id, sizeof(int));

    // Copy the object type length.
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), &object_type_len, sizeof(int));

    // Copy the object type string.
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int), object_type.c_str(), object_type_len);

    // Copy in the serialized data
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len, serialized_data.c_str(), (int)serialized_data.size());


    // Send to all clients.
    for (int i = 0; i < NM.getNumConnections(); i++) {
        if (NM.send(msg_buff, msg_size, i) == -1) {
            LM.writeLog("Sword::serializeDestroyFruit(): Error! NM.send() returned -1 for Destroy Fruit SYNC");
            free(msg_buff);
            return;  // Handle error.
        }
        LM.writeLog("Sword::serializeDestroyFruit() Sent Destory Fruit SYNC message to client %d.", i);
    }

    // Free allocated memory.
    free(msg_buff);

}

void Sword::sendPoints(Points* points) {
    //int sock = (this->socketIndex) + 1;
    int object_id = points->getId();
    df::ViewObjectLocation loc = points->getLocation();
    df::Color col = points->getColor();
   /* std::string pname;
    if (sock == 1) {
        points->setViewString("Player 1:");
        std::string pname = points->getViewString();
    }
    else if (sock == 2) {
        points->setViewString("Player 2:");
        std::string pname = points->getViewString();
    }*/
    std::string pname = points->getViewString();
    int pname_len = sizeof(pname);
    int val = (points->getValue()) + 25;
    // Prepare the message to send to all clients
    std::string object_type = "SendPoints";  // The object type for Points
    int object_type_len = sizeof(object_type); // Get the actual length of the object type string
    LM.writeLog("Server::sendTimerInitialization(): object_type = %s", object_type.c_str());
    LM.writeLog("Server::sendTimerInitialization(): object_type_len = %d", object_type_len);



    // Calculate the size of the message
    int msg_size = sizeof(int)    // message size
        + sizeof(MessageType) // message type
        + sizeof(int) // object id 
        + sizeof(int)    // object type length
        + object_type_len  // object type string length
        + sizeof(pname_len)     // pname string length
        + sizeof(pname)      // pname string data
        + sizeof(int)     // val
        + sizeof(loc)     // object location
        + sizeof(col);    // object color

    LM.writeLog("Server::sendPointsInitialization(): msg_size = %d", msg_size);

    char* msg_buff = (char*)malloc(msg_size);
    if (!msg_buff) {
        LM.writeLog("Server::sendPointsInitialization(): Error! Cannot allocate msg_buff (%d)", msg_size);
        return; // Handle errors gracefully
    }
    LM.writeLog("Server::sendPointsInitialization(): msg_buff allocated successfully.");


    memset(msg_buff, 0, msg_size); // Initialize the buffer with zeros

    memset(msg_buff, 0, msg_size);

    // Set message size
    memcpy(msg_buff, &msg_size, sizeof(int));

    // Set message type
    MessageType msg_type = MessageType::SYNC; // Use appropriate MessageType
    memcpy(msg_buff + sizeof(int), &msg_type, sizeof(MessageType));

    // Copy in the object id
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType), &object_id, sizeof(int));

    // Copy in the object type length
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), &object_type_len, sizeof(int));
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int), object_type.c_str(), object_type_len);

    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len, &pname_len, sizeof(int));
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len + sizeof(int), pname.c_str(), pname_len);

    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len + sizeof(int) + pname_len, &val, sizeof(int));


    // Copy in location and color
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len + sizeof(int) + pname_len + sizeof(int), &loc, sizeof(loc));
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len + sizeof(int) + pname_len + sizeof(int) + sizeof(loc), &col, sizeof(col));


    // Copy in the object type C-string
    /*memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), object_type.c_str(), object_type_len);
    LM.writeLog("Server::sendTimerInitialization(): object_type copied to msg_buff.");*/


    // Send to all clients
    for (int i = 0; i < NM.getNumConnections(); i++) {
        if (NM.send(msg_buff, msg_size, i) == -1) {
            LM.writeLog("Server::sendPointsInitialization(): Error! NM.send() returned -1 for POINTS_SYNC");
            free(msg_buff);
            return; // Handle errors gracefully
        }
        LM.writeLog("Server::sendPointsInitialization(): Sent POINTS_SYNC message to client %d.", i);
    }

    LM.writeLog("Server::sendPointsInitialization(): Sent POINTS_SYNC message to all clients.");
    free(msg_buff);
}