//
// Server.cpp
//

// System includes.
#include <string.h>

// Engine includes.
#include "LogManager.h"
#include "GameManager.h"
#include "NetworkManager.h"
#include "WorldManager.h"

// Game includes.
#include "game.h"
#include "Server.h"
#include "Grocer.h"

Server::Server() {
    // Set as network server.
    setType("Server");
    NM.setServer(true);
    NM.setMaxConnections(3);

    // Register for network events.
    registerInterest(df::NETWORK_EVENT);
    registerInterest(df::MSE_EVENT);
    //registerInterest(df::STEP_EVENT);

    LM.writeLog("Server::Server(): Server started.");
}


Server* Server::getInstance() {
    static Server instance;
    return &instance;
}

// Handle event.
// Return 0 if ignored, else 1.
int Server::eventHandler(const df::Event* p_e) {
    LM.writeLog("Server::eventHandler(): Event type '%s'", p_e->getType().c_str());

    if (p_e->getType() == df::NETWORK_EVENT) {
        const df::EventNetwork* p_ne = (const df::EventNetwork*)p_e;

        if (p_ne->getLabel() == df::NetworkEventLabel::ACCEPT) {
            LM.writeLog("Server::eventHandler(): accepted connection");
            int socketIndex = p_ne->getSocketIndex();
            LM.writeLog("Socket Index: %d", socketIndex);
            Sword* newSword = new Sword(socketIndex);
            swords[socketIndex] = newSword;
            Points *p_score = new Points();
            Ping* ping = new Ping();
            if (socketIndex == 0) {
                swords[socketIndex]->m_color = df::CYAN;
                p_score->setLocation(df::BOTTOM_LEFT);
                p_score->setColor(df::CYAN);
                p_score->setViewString("Player 1:");
                p_score->setId(123456);
                sendPointsInitialization(p_score);
                ping->setLocation(df::TOP_RIGHT);
            }
            else if (socketIndex == 1) {
                swords[socketIndex]->m_color = df::RED;
                p_score->setLocation(df::BOTTOM_LEFT);
                p_score->setColor(df::CYAN);
                p_score->setViewString("Player 1:");
                p_score->setId(123456);
                sendPointsInitialization(p_score);
                Points* p_score2 = new Points();
                p_score2->setLocation(df::BOTTOM_RIGHT);
                p_score2->setColor(df::RED);
                p_score2->setViewString("Player 2:");
                p_score2->setId(223456);
                sendPointsInitialization(p_score2);
            }

            Grocer* p_grocer = new Grocer();  // Assuming a default constructor.
            LM.writeLog("Server::eventHandler(): Created Grocer for socket %d", socketIndex);

            Timer *timer = new Timer();
            sendTimerInitialization(timer);

            //Fruit* p_f = new Fruit("apple");
            //p_f->start(.25);
            LM.writeLog("Sword Attributes:");
            LM.writeLog("  Socket Index: %d", newSword->socketIndex);
            LM.writeLog("  Position: (%f, %f)", newSword->getPosition().getX(), newSword->getPosition().getY());
            return 1;
        }

        if (p_ne->getLabel() == df::NetworkEventLabel::CLOSE) {
            LM.writeLog("Server::eventHandler(): closed connection");
            GM.setGameOver();
            return 1;
        }

        if (p_ne->getLabel() == df::NetworkEventLabel::DATA) {
            return handleData(p_ne);
        }
    }

    if (p_e->getType() == df::STEP_EVENT) {
        //if (p_grocer) {
        //    p_grocer->eventHandler(p_e);  // Pass the step event to the Grocer.
        //}
    }

    // Call parent event handler.
    return Object::eventHandler(p_e);
}

// Handle data from client
int Server::handleData(const df::EventNetwork* p_en) {
    LM.writeLog("Server::handleData(): starting ...");

    int msg_size = p_en->getBytes();
    int socket_index = p_en->getSocketIndex();
    char* buff = (char*)malloc(msg_size);
    if (!buff) {
        LM.writeLog("Server::handleData(): Error! Cannot allocate %d bytes", msg_size);
        return -1; // Avoid exit; handle errors gracefully
    }

    // Get data.
    bool leave_in = false;
    int bytes = NM.receive(buff, msg_size, leave_in, socket_index);
    if (bytes == -1) {
        LM.writeLog("Server::handleData(): Error! NM.receive() returned -1");
        free(buff);
        return -1; // Avoid exit; handle errors gracefully
    }

    LM.writeLog("Server::handleData(): Received %d bytes", bytes);

    MessageType type;
    memcpy(&type, buff + sizeof(int), sizeof(MessageType));

    switch (type) {
    case MessageType::COLOR: {
        LM.writeLog("Server::handleData(): Type is COLOR");

        // Get color.
        df::Color color;
        memcpy(&color, buff + sizeof(int) + sizeof(MessageType), sizeof(color));
        LM.writeLog("Server::handleData(): got color %s", df::toString(color).c_str());

        // Switch to next color.
        switch (color) {
        case df::WHITE: color = df::RED; break;
        case df::RED: color = df::GREEN; break;
        case df::GREEN: color = df::YELLOW; break;
        case df::YELLOW: color = df::BLUE; break;
        case df::BLUE: color = df::MAGENTA; break;
        case df::MAGENTA: color = df::CYAN; break;
        case df::CYAN:
            // Exit.
            type = MessageType::EXIT;
            memcpy(buff + sizeof(int), &type, sizeof(type));
            msg_size -= sizeof(color);
            if (NM.send(buff, msg_size, socket_index) == -1) {
                LM.writeLog("Server::handleData(): Error! NM.send() returned -1");
                free(buff);
                return -1; // Handle errors gracefully
            }
            LM.writeLog("Server::handleData(): sent EXIT. Shutting down...");
            GM.setGameOver();
            free(buff);
            return 1;
        default:
            LM.writeLog("Server::handleData(): Error! Unexpected color %d", color);
            free(buff);
            return -1; // Handle errors gracefully
        }
        break;
    }

    case MessageType::MOUSE_MOVEMENT: {
        LM.writeLog("Server::handleData(): Type is MOUSE_MOVEMENT");

        // Retrieve mouse coordinates from the message.
        float mouse_x, mouse_y;
        memcpy(&mouse_x, buff + sizeof(int) + sizeof(MessageType), sizeof(float));
        memcpy(&mouse_y, buff + sizeof(int) + sizeof(MessageType) + sizeof(float), sizeof(float));

        // Log the received mouse coordinates.
        LM.writeLog("Server::handleData(): Received mouse position x: %.2f, y: %.2f from socket %d", mouse_x, mouse_y, socket_index);

        // Update the position of the sword corresponding to this socket_index.
        if (swords.find(socket_index) != swords.end()) {
            df::Vector newPosition(mouse_x, mouse_y);
            Sword* sword = swords[socket_index];
            sword->m_old_position = sword->getPosition();
            sword->setPosition(newPosition);
            LM.writeLog("Server::handleData(): Updated sword position to x: %.2f, y: %.2f", mouse_x, mouse_y);


        }
        else {
            LM.writeLog("Server::handleData(): No sword found for socket index %d", socket_index);
            free(buff);
            return 1; // Handle gracefully, no exit needed
        }

        // Serialize the updated sword object.
        std::stringstream p_ss;
        unsigned int attr = ~0;  // Assuming some attributes mask.
        swords[socket_index]->serialize(&p_ss, attr);
        std::string serialized_data = p_ss.str();
        LM.writeLog("Serialized Sword Data: %s", serialized_data.c_str());

        // Prepare the sync message with header and body
        int object_id = swords[socket_index]->getId();  // Assuming you have an `id` for the sword.
        std::string object_type = "Sword";  // The object type (could be dynamic).
        int object_type_len = sizeof(object_type);

        // Calculate the total message size.
        int sync_msg_size = sizeof(int)  // message size
            + sizeof(MessageType)  // message type
            + sizeof(int)  // object id
            + sizeof(int)  // object type length
            + object_type_len  // object type string length
            + (int)serialized_data.size()  // serialized data
            + sizeof(int);

        char* sync_buff = (char*)malloc(sync_msg_size);
        if (sync_buff == NULL) {
            LM.writeLog("Server::handleData(): Error! Cannot allocate sync_buff (%d).", sync_msg_size);
            free(buff);
            return -1; // Handle errors gracefully
        }

        // Clear sync message buffer
        memset(sync_buff, 0, sync_msg_size);

        // Copy in message size
        memcpy(sync_buff, &sync_msg_size, sizeof(int));

        // Set message type to SYNC
        MessageType sync_type = MessageType::SYNC;
        memcpy(sync_buff + sizeof(int), &sync_type, sizeof(MessageType));

        // Copy in the object id
        memcpy(sync_buff + sizeof(int) + sizeof(MessageType), &object_id, sizeof(int));

        // Copy in the object type length
        memcpy(sync_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), &object_type_len, sizeof(int));

        // Copy in the object type C-string
        memcpy(sync_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int), object_type.c_str(), object_type_len);

        // Copy in the serialized data
        memcpy(sync_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len, serialized_data.c_str(), (int)serialized_data.size());

        memcpy(sync_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int) + object_type_len + (int)serialized_data.size(), &socket_index, sizeof(int));

        // Send SYNC message to the client
        //if (NM.send(sync_buff, sync_msg_size, socket_index) == -1) {
        //    LM.writeLog("Server::handleData(): Error! NM.send() returned -1 for SYNC");
        //    free(sync_buff);
        //    free(buff);
        //    return -1; // Handle errors gracefully
        //}

        for (int i = 0; i < NM.getNumConnections(); i++) {
            if (i == 0) {
                NM.setDelay(10, i);
            }
            else {
                NM.setDelay(2, i);
            }
            if (NM.send(sync_buff, sync_msg_size, i) == -1) {
                LM.writeLog("Server::handleData(): Error! NM.send() returned -1 for SYNC");
                free(sync_buff);
                free(buff);  
                return -1; // Handle errors gracefully
            }
            //if (i != socket_index) {
            //    if (NM.send(sync_buff, sync_msg_size, i) == -1) {
            //        LM.writeLog("Server::handleData(): Error! NM.send() returned -1 for SYNC");
            //        free(sync_buff);
            //        free(buff);
            //        return -1; // Handle errors gracefully
            //    }
            //}
        }

        LM.writeLog("Server::handleData(): Sent SYNC message to socket %d with serialized data", socket_index);
        free(sync_buff);
        break;
    }
    case MessageType::PING: {
        LM.writeLog("Server::handleData(): Type is PING");

        // The message size and type have already been extracted, no need to extract them again.
        // Simply retrieve the client time from the buffer.
        int client_time;
        memcpy(&client_time, buff + sizeof(int) + sizeof(MessageType), sizeof(int));
        LM.writeLog("Server::handleData(): Received PING with client time %d from socket %d", client_time, socket_index);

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
        memcpy(buff + sizeof(int) + sizeof(df::MessageType), &client_time, sizeof(int));
        LM.writeLog("sendPing(): PING message prepared with time %d", client_time);
        if (socket_index == 0) {
            NM.setDelay(10, socket_index);
        }
        else {
            NM.setDelay(2, socket_index);
        }
        //NM.setDelay(2, socket_index);
        NM.send(buff, msg_size, socket_index);

        // Clean up the response buffer.
        //free(ping_response);
        break;
    }




    default:
        LM.writeLog("Server::handleData(): Error! Unexpected type %d", type);
        free(buff);
        return -1; // Handle errors gracefully
    }

    free(buff);
    return 1; // Successful processing
}


// Function to send timer initialization
void Server::sendTimerInitialization(Timer *timer) {
    int object_id = timer->getId();
    // Prepare the message to send to all clients
    std::string object_type = "Timer";  // The object type for Timer
    int object_type_len = sizeof(object_type); // Get the actual length of the object type string
    LM.writeLog("Server::sendTimerInitialization(): object_type = %s", object_type.c_str());
    LM.writeLog("Server::sendTimerInitialization(): object_type_len = %d", object_type_len);



    // Calculate the size of the message
    int msg_size = sizeof(int)    // message size
        + sizeof(MessageType) // message type
        + sizeof(int) // object id 
        + sizeof(int)    // object type length
        + object_type_len; // object type string length
    LM.writeLog("Server::sendTimerInitialization(): msg_size = %d", msg_size);

    char* msg_buff = (char*)malloc(msg_size);
    if (!msg_buff) {
        LM.writeLog("Server::sendTimerInitialization(): Error! Cannot allocate msg_buff (%d)", msg_size);
        return; // Handle errors gracefully
    }
    LM.writeLog("Server::sendTimerInitialization(): msg_buff allocated successfully.");


    memset(msg_buff, 0, msg_size);

    // Set message size
    memcpy(msg_buff, &msg_size, sizeof(int));
    LM.writeLog("Server::sendTimerInitialization(): Set message size in msg_buff.");

    // Set message type to TIMER_SYNC (or whatever you want to use)
    MessageType msg_type = MessageType::SYNC; // Change to appropriate MessageType if necessary
    memcpy(msg_buff + sizeof(int), &msg_type, sizeof(MessageType));
    LM.writeLog("Server::sendTimerInitialization(): msg_type = %d", static_cast<int>(msg_type));
    
    // Copy in the object id
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType), &object_id, sizeof(int));


    // Copy in the object type length
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), &object_type_len, sizeof(int));
    memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + 2 * sizeof(int), object_type.c_str(), object_type_len);
    LM.writeLog("Server::sendTimerInitialization(): object_type_len copied to msg_buff.");

    // Copy in the object type C-string
    /*memcpy(msg_buff + sizeof(int) + sizeof(MessageType) + sizeof(int), object_type.c_str(), object_type_len);
    LM.writeLog("Server::sendTimerInitialization(): object_type copied to msg_buff.");*/

    // Send to all clients
    for (int i = 0; i < NM.getNumConnections(); i++) {
        if (NM.send(msg_buff, msg_size, i) == -1) {
            LM.writeLog("Server::sendTimerInitialization(): Error! NM.send() returned -1 for TIMER_SYNC");
            free(msg_buff);
            return; // Handle errors gracefully
        }
        LM.writeLog("Server::sendTimerInitialization(): Sent TIMER_SYNC message to client %d.", i);
    }

    LM.writeLog("Server::sendTimerInitialization(): Sent TIMER_SYNC message to all clients.");
    free(msg_buff);
}


// Function to send points initialization
void Server::sendPointsInitialization(Points *points) {
    int object_id = points->getId();
    df::ViewObjectLocation loc= points->getLocation();
    df::Color col = points->getColor();
    std::string pname = points->getViewString();
    int pname_len = sizeof(pname);
    int val = points->getValue();
    // Prepare the message to send to all clients
    std::string object_type = "Points";  // The object type for Points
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
