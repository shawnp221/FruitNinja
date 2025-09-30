//
// Click.cpp
//

// System includes.
#include <string.h>

// Engine includes.
#include "LogManager.h"
#include "NetworkManager.h"

// Game includes.
#include "game.h"
#include "Click.h"

Click::Click() {
  setBorder(true);
  setLocation(df::CENTER_CENTER);
  setColor(getDefaultColor());
  setViewString(df::toString(getDefaultColor()));
}

// On callback, send click.
void Click::callback() {

  LM.writeLog("Click::callback(): starting...");

  // Add bytes for header.
  int msg_size = 0;
  msg_size += sizeof(int);         // bytes in message
  msg_size += sizeof(MessageType); // type of message
  msg_size += sizeof(df::Color);   // color

  // Allocate buffer.
  char *buff = (char *) malloc(msg_size);
  if (buff == NULL) {
    LM.writeLog("sendMessage(): Error!  Cannot allocate buff (%d).", msg_size);
    exit(-1);
  }

  // Clear message buffer.
  memset(buff, 0, msg_size);

  // Copy in message size.
  memcpy(buff, &msg_size, sizeof(int));

  // Copy in message type.
  MessageType type = MessageType::COLOR;
  memcpy(buff+sizeof(int), &type, sizeof(MessageType));

  // Copy in color.
  df::Color color = getDefaultColor();
  memcpy(buff+sizeof(int)+sizeof(MessageType), &color, sizeof(color));

  // Send.
  int ret = NM.send(buff, msg_size);
  if (ret == -1) {
    LM.writeLog("Click::callback(): Error! NM.send() returned %d", ret);
    exit(-1);
  }

  LM.writeLog("Click::callback(): sent color %s", df::toString(color).c_str());

  // Deallocate buffer.
  free(buff);

  // Handled.
  return;
}
