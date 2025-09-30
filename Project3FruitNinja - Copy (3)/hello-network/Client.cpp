//
// Client.cpp
//

// System includes.
#include <string.h>

// Engine includes.
#include "EventNetwork.h"
#include "GameManager.h"
#include "LogManager.h"
#include "NetworkManager.h"
#include "WorldManager.h"



// Game includes.
#include "game.h"
#include "Client.h"
#include "Sword.h"
#include "Timer.h"
#include "Fruit.h"

// Constructor, connecting to server.
Client::Client(std::string server_name) {

  // Set as network client.
  setType("Client");
  NM.setServer(false);

  // Register for network events.
  registerInterest(df::NETWORK_EVENT);
  registerInterest(df::MSE_EVENT);
  registerInterest(df::STEP_EVENT);
  registerInterest(df::KEYBOARD_EVENT); // Register for keyboard events.

  // Connect.
  std::string server_port = df::DRAGONFLY_PORT;
  LM.writeLog("Client::Client(): Connecting to %s at port %s.",
	      server_name.c_str(), server_port.c_str());
  if (NM.connect(server_name, server_port) < 0) {
    LM.writeLog("Client::Client(): Error!  Unable to connect.");
    exit(-1);
  }


  /*p_sword = new Sword();
  if (p_sword == NULL) {
      LM.writeLog("Client::Client(): Error! Cannot allocate sword.");
      exit(-1);
  }*/

  // Create buttons.
  /*p_click = new Click();
  if (p_click == NULL) {
    LM.writeLog("Client::Client(): Error! Cannot allocate Click.");
    exit(-1);
  }*/

  //new Timer();

  LM.writeLog("Client::Client(): Client started.");
}

// Handle event.
// Return 0 if ignored, else 1.
int Client::eventHandler(const df::Event* p_e) {

    LM.writeLog("Client::eventHandler(): Event type '%s'", p_e->getType().c_str());

    // Get custom network event message.
    if (p_e->getType() == df::NETWORK_EVENT) {

        const df::EventNetwork* p_ne = (const df::EventNetwork*)p_e;

        if (p_ne->getLabel() == df::NetworkEventLabel::CONNECT) {
            LM.writeLog("Client::eventHandler(): connected");
            return 1;
        }

        if (p_ne->getLabel() == df::NetworkEventLabel::CLOSE) {
            LM.writeLog("Client::eventHandler(): closed connection");
            GM.setGameOver();
            return 1;
        }

        if (p_ne->getLabel() == df::NetworkEventLabel::DATA)
            return handleData(p_ne);
    }

    if (p_e->getType() == df::MSE_EVENT){
            return mouse((df::EventMouse *) p_e);

    }
    if (p_e->getType() == df::KEYBOARD_EVENT) {
        const df::EventKeyboard* p_ke = (const df::EventKeyboard*)p_e;

        // Check if the key pressed is 'Q' and it's a key-down event.
        if (p_ke->getKey() == df::Keyboard::Q && p_ke->getKeyboardAction() == df::KEY_PRESSED) {
            LM.writeLog("Client::eventHandler(): 'Q' key pressed, ending game.");
            GM.setGameOver();  // End the game.
            return 1;
        }
    }

    if (p_e->getType() == df::STEP_EVENT) {
        LM.writeLog("Step:::::");
        sendPing();
    }

  // Call parent event handler.
  return Object::eventHandler(p_e);

} // End of eventHandler().

int Client::mouse(const df::EventMouse* p_e) {

    // If "move", send mouse position to the server.
    if (p_e->getMouseAction() == df::MOVED) {
        float mouse_x = p_e->getMousePosition().getX();
        float mouse_y = p_e->getMousePosition().getY();
        df::Vector newPosition(mouse_x, mouse_y);
        Sword* p_sword = dynamic_cast<Sword*>(WM.objectWithId(777777)); // Find existing sword by ID.
        if (p_sword == NULL) {
            // If no sword exists, create a new one.
            p_sword = new Sword();
            p_sword->setId(777777);
            p_sword->m_color = df::CYAN;
        }
        p_sword->m_old_position = p_sword->getPosition();
        p_sword->setPosition(newPosition);
        p_sword->create_trail(p_sword->getPosition(), p_sword->m_old_position, p_sword->m_color);
        LM.writeLog("Client::handleData(): Synchronized and drew Sword with ID %d", 777777);


        // Get the current mouse position.
        /*float mouse_x = p_e->getMousePosition().getX();
        float mouse_y = p_e->getMousePosition().getY();*/

        // Add bytes for header.
        int msg_size = 0;
        msg_size += sizeof(int);         // bytes in message
        msg_size += sizeof(MessageType); // type of message
        msg_size += sizeof(float) * 2;   // two floats for x and y positions

        // Allocate buffer.
        char* buff = (char*)malloc(msg_size);
        if (buff == NULL) {
            LM.writeLog("sendMessage(): Error!  Cannot allocate buff (%d).", msg_size);
            exit(-1);
        }

        // Clear message buffer.
        memset(buff, 0, msg_size);

        // Copy in message size.
        memcpy(buff, &msg_size, sizeof(int));

        // Copy in message type.
        MessageType type = MessageType::MOUSE_MOVEMENT;
        memcpy(buff + sizeof(int), &type, sizeof(MessageType));

        // Copy in the mouse positions (x and y).
        memcpy(buff + sizeof(int) + sizeof(MessageType), &mouse_x, sizeof(float));
        memcpy(buff + sizeof(int) + sizeof(MessageType) + sizeof(float), &mouse_y, sizeof(float));

        // Send message to the server.
        int ret = NM.send(buff, msg_size);
        if (ret == -1) {
            LM.writeLog("Client::mouse(): Error! NM.send() returned %d", ret);
            exit(-1);
        }

        LM.writeLog("Client::mouse(): sent mouse position x: %.2f, y: %.2f", mouse_x, mouse_y);

        // Deallocate buffer.
        free(buff);
        return 1;
    }

    // If not handled, return 0.
    return 0;
}

// Handle incoming connect message.
int Client::handleData(const df::EventNetwork *p_en) {

  LM.writeLog("Client::handleData(): starting...");

  // Allocate buffer.
  char *buff;
  int msg_size = p_en->getBytes();
  buff = (char *) malloc(msg_size);
  if (!buff) {
    LM.writeLog("Client::handleData(): Error!  Unable to allocate %d bytes.",
		msg_size);
    exit(-1);
  }
  
  // Get data.
  bool leave_in = false;
  int bytes = NM.receive(buff, msg_size, leave_in);
  if (bytes != msg_size) {
    LM.writeLog("Client::handleData(): Error!  NM.receive() returned %d, expected %d",
		bytes, msg_size);
    exit(-1);
  }
  LM.writeLog("Client::handleData(): Received %d bytes of %d", bytes, msg_size);

  // Message type.
  MessageType type;
  memcpy(&type, buff + sizeof(int), sizeof(MessageType));

  int offset = sizeof(int) + sizeof(MessageType);
  int object_id = -1; // Initialize to an invalid ID.
  char* object_type = nullptr; // Initialize to nullptr.

  std::stringstream ss;
  int latency_milliseconds;

  switch (type) {

  case MessageType::EXIT:
      LM.writeLog("Client::handleData(): Type is EXIT");
      GM.setGameOver();
      break;

  case MessageType::COLOR:
      LM.writeLog("Client::handleData(): Type is COLOR");

      // Get color.
      df::Color color;
      memcpy(&color, buff + sizeof(int) + sizeof(MessageType), sizeof(color));

      // Set color.
      p_click->setDefaultColor(color);
      p_click->setViewString(df::toString(color));


      LM.writeLog("Clent::handleData(): set color %s", df::toString(color).c_str());

      break;

  case MessageType::SYNC:
      LM.writeLog("Client::handleData(): Type is SYNC");

      // Extract Object ID.
      offset = sizeof(int) + sizeof(MessageType);
      object_id;
      memcpy(&object_id, buff + offset, sizeof(int));
      offset += sizeof(int);
      LM.writeLog("Object ID: %d", object_id);

      // Extract Object type length.
      int object_type_len;
      memcpy(&object_type_len, buff + offset, sizeof(int));
      offset += sizeof(int);
      LM.writeLog("Object Type Len: %d", object_type_len);

      // Extract Object type (C-string).
      object_type = (char*)malloc(object_type_len + 1); // +1 for null terminator
      if (!object_type) {
          LM.writeLog("Client::handleData(): Error! Cannot allocate memory for object_type.");
          exit(-1);
      }
      memcpy(object_type, buff + offset, object_type_len);
      object_type[object_type_len] = '\0';  // Ensure null termination
      offset += object_type_len;

      LM.writeLog("Object Type: %s", object_type);



      // Deserialize attributes for Sword.
      if (strcmp(object_type, "Sword") == 0) {
          LM.writeLog("Im a Sword");
          // Create or update sword object.
          std::stringstream ss;
          ss.write(buff + offset, msg_size - offset - sizeof(int));  // Write the remaining buffer to stringstream.
          int socket_index;
          memcpy(&socket_index, buff + msg_size - sizeof(int), sizeof(int));

          if (socket_index != 0) {
              Sword* p_sword = dynamic_cast<Sword*>(WM.objectWithId(object_id)); // Find existing sword by ID.
              if (p_sword == NULL) {
                  // If no sword exists, create a new one.
                  p_sword = new Sword();
                  p_sword->setId(object_id);
              }
              // Deserialize the sword object from the stream.
              if (p_sword->deserialize(&ss, nullptr) != 0) {
                  LM.writeLog("Client::handleData(): Error deserializing Sword object.");
              }
              else {
                  LM.writeLog("Client::handleData(): Sword deserialized successfully.");
              }


              // Draw sword.
              //p_sword->draw();
              LM.writeLog("Object id: %d", object_id);

              //int socket_index;
              //memcpy(&socket_index, buff + msg_size - sizeof(int), sizeof(int));  // Extract socket_index from the end of the message.
              LM.writeLog("Client::handleData(): Extracted socket index %d", socket_index);

              p_sword->create_trail(p_sword->getPosition(), p_sword->m_old_position, p_sword->m_color);

              // p_sword->create_trail(p_sword->getPosition(), p_sword->m_old_position,p_sword->m_color);
              LM.writeLog("Client::handleData(): Synchronized and drew Sword with ID %d", object_id);
          }
          
      }
      else if (strcmp(object_type, "Timer") == 0) {
          LM.writeLog("Im a timer");
          Timer* timer = dynamic_cast<Timer*>(WM.objectWithId(object_id)); // Find existing sword by ID.
          if (timer == NULL) {
              // If no timer exists, create a new one.
              timer = new Timer();
              timer->setId(object_id);
          }

      }
      else if (strcmp(object_type, "Fruit") == 0) {
          LM.writeLog("Im a fruit");

          Fruit* p_fruit = dynamic_cast<Fruit*>(WM.objectWithId(object_id)); // Find existing sword by ID.
          if (p_fruit == NULL) {
              // If no sword exists, create a new one.
              std::string fruit_name = "apple"; // Example name, or deserialize from the stream
              p_fruit = new Fruit(fruit_name);
              p_fruit->setId(object_id);
          }

          // Use stringstream for deserialization.
          std::stringstream ss;
          ss.write(buff + offset, msg_size - offset);  // Write the remaining buffer to stringstream.

          // Deserialize the sword object from the stream.
          if (p_fruit->deserialize(&ss, nullptr) != 0) {
              LM.writeLog("Client::handleData(): Error deserializing Fruit object.");
          }
          else {
              LM.writeLog("Client::handleData(): Fruit deserialized successfully.");
          }
          //df::Vector pos = p_fruit->getPosition();
          //df::Vector vel = p_fruit->getVelocity();
          //LM.writeLog("Client::handleData(): Deserialized Fruit object position - X: %.2f, Y: %.2f", pos.getX(), pos.getY());
          //LM.writeLog("Client::handleData(): Deserialized Fruit object velocity - X: %.2f, Y: %.2f", vel.getX(), vel.getY());

          //float adjustedx = vel.getX() * latency_ticks;
          //float adjustedy = vel.getY() * latency_ticks;
          //LM.writeLog("Client::handleData(): Adjusting position based on latency - Adjusted X: %.2f, Adjusted Y: %.2f", adjustedx, adjustedy);

          //float px = pos.getX() + adjustedx;
          //float py = pos.getY() + adjustedy;

          //df::Vector predict(px / 2.0f, py / 2.0f);
          //LM.writeLog("Client::handleData(): Predicted position for Fruit object - X: %.2f, Y: %.2f", predict.getX(), predict.getY());


          ////p_fruit->setPosition(predict);
          //if (WM.moveObject(p_fruit, predict) != -1) {
          //    LM.writeLog("Client::handleData(): Successfully moved Fruit object with ID %d to predicted position.", object_id);
          //}
          //else {
          //    LM.writeLog("Client::handleData(): Error moving Fruit object with ID %d to predicted position.", object_id);
          //}
         
          LM.writeLog("Client::handleData(): Synchronized and spawned Fruit with ID %d", object_id);
      }
      else if (strcmp(object_type, "DestroyFruit") == 0) {
          LM.writeLog("Im going to destroy fruit");

          Fruit* p_fruit = dynamic_cast<Fruit*>(WM.objectWithId(object_id)); // Find existing sword by ID.
          if (p_fruit == NULL) {
              // If no sword exists, create a new one.
              std::string fruit_name = "apple"; // Example name, or deserialize from the stream
              p_fruit = new Fruit(fruit_name);
              p_fruit->setId(object_id);
          }

          // Use stringstream for deserialization.
          std::stringstream ss;
          ss.write(buff + offset, msg_size - offset);  // Write the remaining buffer to stringstream.

          // Deserialize the sword object from the stream.
          if (p_fruit->deserialize(&ss, nullptr) != 0) {
              LM.writeLog("Client::handleData(): Error deserializing Fruit object.");
          }
          else {
              WM.markForDelete(p_fruit);
              LM.writeLog("Client::handleData(): Fruit deserialized successfully.");
          }


          LM.writeLog("Client::handleData(): Synchronized and spawned Fruit with ID %d", object_id);
      }
      else if (strcmp(object_type, "Points") == 0) {
          LM.writeLog("Im a point");
          Points* points = dynamic_cast<Points*>(WM.objectWithId(object_id)); // Find existing sword by ID.
          if (points == NULL) {
              // If no timer exists, create a new one.
              points = new Points();
              points->setId(object_id);
          }
          // Deserialize the message to get the location and color
          std::stringstream ss;
          ss.write(buff + offset, msg_size - offset); // Start reading at the appropriate offset




          int pname_len;
          ss.read(reinterpret_cast<char*>(&pname_len), sizeof(int));

          // Use a vector to dynamically allocate space for pname_buff
          std::vector<char> pname_buff(pname_len + 1);  // +1 for null terminator
          ss.read(pname_buff.data(), pname_len);        // Read the pname into the buffer
          pname_buff[pname_len] = '\0';                 // Null-terminate the string

          // Convert to std::string
          std::string pname(pname_buff.data());
          LM.writeLog("Player name: %s", pname);

          int val;
          ss.read(reinterpret_cast<char*>(&val), sizeof(int));

          //int pastVal = points->getValue();
          // Read location enum
          int loc_value;
          ss.read(reinterpret_cast<char*>(&loc_value), sizeof(int)); // Read as int and cast to enum
          df::ViewObjectLocation loc = static_cast<df::ViewObjectLocation>(loc_value);

          // Read color
          int color_value;
          ss.read(reinterpret_cast<char*>(&color_value), sizeof(int));
          df::Color col = static_cast<df::Color>(color_value);
          //if (points->getId() == 123456 && val != 0/* == "Player 1:" && val != 0*/) {
          //    points->setValue(val + pastVal);
          //    //points->setViewString(pname);
          //    //points->setLocation(loc); // Set location using enum value
          //    //points->setColor(col);    // Set color
          //}
          //else if (points->getId() == 223456 && val != 0/* == "Player 2:"*/) {
          //    points->setValue(val + pastVal);
          //    //points->setViewString(pname);
          //    //points->setLocation(loc); // Set location using enum value
          //    //points->setColor(col);    // Set color
          //}
          //else {
          //    points->setViewString(pname);
          //    points->setLocation(loc); // Set location using enum value
          //    points->setColor(col);    // Set color
          //}

          

          //// Update the Points object with the new location and color
          points->setViewString(pname);
          points->setLocation(loc); // Set location using enum value
          points->setColor(col);    // Set color

          LM.writeLog("Server::handleMessage(): Updated Points object with ID %d, location %d and color %d",
              object_id, loc_value, color_value);
      }
      else if (strcmp(object_type, "SendPoints") == 0) {
          LM.writeLog("Im a send point");
          Points* points = dynamic_cast<Points*>(WM.objectWithId(object_id)); // Find existing sword by ID.
          //if (points == NULL) {
          //    // If no timer exists, create a new one.
          //    points = new Points();
          //    points->setId(object_id);
          //}
          // Deserialize the message to get the location and color
          std::stringstream ss;
          ss.write(buff + offset, msg_size - offset); // Start reading at the appropriate offset




          int pname_len;
          ss.read(reinterpret_cast<char*>(&pname_len), sizeof(int));

          // Use a vector to dynamically allocate space for pname_buff
          std::vector<char> pname_buff(pname_len + 1);  // +1 for null terminator
          ss.read(pname_buff.data(), pname_len);        // Read the pname into the buffer
          pname_buff[pname_len] = '\0';                 // Null-terminate the string

          // Convert to std::string
          std::string pname(pname_buff.data());
          LM.writeLog("Player name: %s", pname);

          int val;
          ss.read(reinterpret_cast<char*>(&val), sizeof(int));

          int pastVal = points->getValue();
          // Read location enum
          int loc_value;
          ss.read(reinterpret_cast<char*>(&loc_value), sizeof(int)); // Read as int and cast to enum
          df::ViewObjectLocation loc = static_cast<df::ViewObjectLocation>(loc_value);

          // Read color
          int color_value;
          ss.read(reinterpret_cast<char*>(&color_value), sizeof(int));
          df::Color col = static_cast<df::Color>(color_value);
          if (points->getId() == 123456 && val != 0/* == "Player 1:" && val != 0*/) {
              points->setValue(val + pastVal);
              //points->setViewString(pname);
              //points->setLocation(loc); // Set location using enum value
              //points->setColor(col);    // Set color
          }
          else if (points->getId() == 223456 && val != 0/* == "Player 2:"*/) {
              points->setValue(val + pastVal);
              //points->setViewString(pname);
              //points->setLocation(loc); // Set location using enum value
              //points->setColor(col);    // Set color
          }
          //else {
          //    points->setViewString(pname);
          //    points->setLocation(loc); // Set location using enum value
          //    points->setColor(col);    // Set color
          //}



          //// Update the Points object with the new location and color
          //points->setViewString(pname);
          //points->setLocation(loc); // Set location using enum value
          //points->setColor(col);    // Set color

          LM.writeLog("Server::handleMessage(): Updated Points object with ID %d, location %d and color %d",
              object_id, loc_value, color_value);
      }
      // Free memory for object type string.
      free(object_type);
      break;

  case MessageType::PING: {
      LM.writeLog("Client::handleData(): Type is PING");
      int client_time;
      memcpy(&client_time, buff + sizeof(int) + sizeof(MessageType), sizeof(int));
      // Deserialize the message content.
      //std::stringstream ss;
      // Extract the client time from the message.

      LM.writeLog("Client::handleData(): Received PING with client time %d from socket", client_time);
      LM.writeLog("Client::handleData(): Received PING with current step time %d from socket", GM.getStepCount());
      latency_ticks = GM.getStepCount() - client_time;
      latency_milliseconds = latency_ticks * GM.getFrameTime();
      LM.writeLog("Client::handleData(): Received PING with latency time %d from socket", latency_milliseconds);
      //ping->setValue(latency_milliseconds);
      Ping* ping = dynamic_cast<Ping*>(WM.objectWithId(999999)); // Find existing sword by ID.
      if (ping == NULL) {
          // If no sword exists, create a new one.
          ping = new Ping();
          ping->setId(999999);
      }
      else {
          ping->setValue(latency_milliseconds);
          if (latency_milliseconds < 100) {
              ping->setColor(df::GREEN);
          }
          else if (100 <= latency_milliseconds && latency_milliseconds <= 300) {
              ping->setColor(df::YELLOW);
          }
          else if (latency_milliseconds > 300) {
              ping->setColor(df::RED);
          }
      }
      break;

  }


  default:
    LM.writeLog("Client::handleData(): Error! Unexpected type %d", type);
    exit(-1);
    break;
  }

  return 1;
}

void Client::sendPing() {
    // Every 15 steps, send a PING message.
    LM.writeLog("sendPing(): Step counter: %d", step_counter);

    if (step_counter++ >= 15) {
        step_counter = 0;

        // Get current time in game ticks (steps).
        int current_time = GM.getStepCount();
        LM.writeLog("sendPing(): Current time: %d", current_time);

        // Calculate message size.
        int msg_size = sizeof(int) + sizeof(df::MessageType) + sizeof(int);
        LM.writeLog("sendPing(): Message size: %d", msg_size);

        // Allocate buffer.
        char* buff = (char*)malloc(msg_size);
        if (buff == NULL) {
            LM.writeLog("sendPing(): Error! Cannot allocate buff (%d).", msg_size);
            exit(-1);
        }

        // Clear message buffer.
        memset(buff, 0, msg_size);

        // Copy in message size.
        memcpy(buff, &msg_size, sizeof(int));

        // Copy in message type.
        MessageType type = MessageType::PING;
        memcpy(buff + sizeof(int), &type, sizeof(df::MessageType));

        // Copy in the current time.
        memcpy(buff + sizeof(int) + sizeof(df::MessageType), &current_time, sizeof(int));
        LM.writeLog("sendPing(): PING message prepared with time %d", current_time);


        //// Send the event to the network manager.
        //NM.onEvent(&ping_event);
        NM.send(buff, msg_size);
        LM.writeLog("sendPing(): Event sent to network manager");

        // Clean up the buffer.
        free(buff);
        LM.writeLog("sendPing(): Buffer freed");
    }
}

