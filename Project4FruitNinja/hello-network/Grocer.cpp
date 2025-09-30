//
// Grocer.cpp
//

// System includes.
#include <stdlib.h>    // for rand()

// Engine includes.
#include "EventStep.h"
#include "GameManager.h"
#include "LogManager.h"
#include "WorldManager.h"
#include "NetworkManager.h"

// Game includes.
#include "Fruit.h"
#include "GameOver.h"
#include "Grocer.h"

Grocer::Grocer(){
  setType(GROCER_STRING);
  setSolidness(df::SPECTRAL);
  setVisible(false);
  registerInterest(df::STEP_EVENT);
  m_wave = 1;
  m_wave_end = WAVE_LEN;
  m_wave_speed = WAVE_SPEED; // Starting speed (spaces/tick).
  m_wave_spawn = WAVE_SPAWN; // Starting spawn rate (ticks).
  m_spawn = m_wave_spawn;
}

// Handle event.
// Return 0 if ignored, else 1.
int Grocer::eventHandler(const df::Event *p_e) {

  // Step event.
  if (p_e->getType() == df::STEP_EVENT)
    return step((df::EventStep *) p_e);

  // If get here, have ignored this event.
  return 0;
}

// Handle step event.
int Grocer::step(const df::EventStep *p_e) {

  // Fruit grocer.
  m_spawn -= 1;
  if (m_spawn < 0) {

    int mod = m_wave+1 > NUM_FRUITS ? NUM_FRUITS : m_wave + 1;
    Fruit *p_f = new Fruit(FRUIT[rand() % mod]);
      //Fruit* p_f = new Fruit("apple");
    if (!p_f) {
      LM.writeLog("Grocer::step(): Error! Unable to allocate Fruit.");
      return 0;
    }

    p_f -> start(m_wave_speed);

    serializeFruit(p_f);

    m_spawn = m_wave_spawn;
  }

  // Advance wave.
  m_wave_end -= 1;
  if (m_wave_end < 0) {

    m_wave_end = WAVE_LEN;
    m_wave_spawn += SPAWN_INC; // Increase spawn rate.
    m_wave_speed += SPEED_INC; // Increase Fruit speed.
    m_wave += 1;
   /* if (m_wave == NUM_WAVES+1)
      this->gameOver();*/
  }
    
  return 1;
}

//// Do game over actions.
//void Grocer::gameOver() {
//  // Create G-A-M-E O-V-E-R object.
//  new GameOver();
//  
//  // Destroy all remaining Fruit (no points).
//  df::ObjectList ol = WM.solidObjects();
//  for (int i=0; i<ol.getCount(); i++)
//    if (dynamic_cast <Fruit *> (ol[i]))
//      WM.markForDelete(ol[i]);
//  
//  WM.markForDelete(this);
//}


// Serialization function for fruit.
void Grocer::serializeFruit(Fruit* p_f) {

    std::stringstream p_ss;
    unsigned int attr = ~0;  // Assuming some attributes mask.
    p_f->serialize(&p_ss, attr);
    std::string serialized_data = p_ss.str();
    LM.writeLog("Serialized Fruit Data: %s", serialized_data.c_str());


    // Get the object's ID and type.
    int object_id = p_f->getId();
    std::string object_type = "Fruit";  // Object type for Fruit
    int object_type_len = sizeof(object_type);

    // Calculate message size
    int msg_size = sizeof(int)                // message size
        + sizeof(MessageType)      // message type
        + sizeof(int)              // object id
        + sizeof(int)              // object type length
        + object_type_len          // object type string length
        +(int)serialized_data.size();  // serialized data

    // Allocate buffer for message
    char* msg_buff = (char*)malloc(msg_size);
    if (!msg_buff) {
        LM.writeLog("Grocer::serializeFruit(): Error! Cannot allocate msg_buff (%d)", msg_size);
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
        if (i == 0) {
            NM.setDelay(10, i);
        }
        else {
            NM.setDelay(2, i);
        }
        if (NM.send(msg_buff, msg_size, i) == -1) {
            LM.writeLog("Grocer::serializeFruit(): Error! NM.send() returned -1 for Fruit SYNC");
            free(msg_buff);
            return;  // Handle error.
        }
        LM.writeLog("Grocer::serializeFruit(): Sent Fruit SYNC message to client %d.", i);
    }

    // Free allocated memory.
    free(msg_buff);
}