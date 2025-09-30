//
// game.cpp - Hello, Network!
// 

// System includes.
#include <stdlib.h>		// for setenv()
#include <string>
#if defined(_WIN32) || defined(_WIN64)
#include <process.h>
#else
#include <sys/types.h>		// for getpid()
#include <unistd.h>		// for getpid()
#endif

// Engine includes.
#include "GameManager.h"
#include "LogManager.h"

// Game includes.
#include "game.h"
#include "Client.h"
#include "Server.h"

// Function prototypes.
void usage(void);
 
int main(int argc, char *argv[]) {
  bool is_server;

  // Must specify 0 args if server, 1 arg if client.
  if (argc != 1 && argc != 2)
    usage();

  // Setup logfile: server or client.
  if (argc == 1) {
    is_server = true;
#if defined(_WIN32) || defined(_WIN64)
    _putenv_s("DRAGONFLY_LOG", "server.log");
    _putenv_s("DRAGONFLY_CONFIG", "df-config-server.txt");
#else
    setenv("DRAGONFLY_LOG", "server.log", 1);
    setenv("DRAGONFLY_CONFIG", "df-config-server.txt", 1);
#endif
  } else {
    is_server = false;
#if defined(_WIN32) || defined(_WIN64)
    int pid = _getpid();
#else
    int pid = getpid();
#endif    
    std::string logfile = "client";
    logfile += std::to_string(pid);
    logfile += ".log";
#if defined(_WIN32) || defined(_WIN64)
    _putenv_s("DRAGONFLY_LOG", logfile.c_str());
#else
    setenv("DRAGONFLY_LOG", logfile.c_str(), 1);
#endif
  }

  // Start up game manager.
  if (GM.startUp())  {
    LM.writeLog("Error starting game manager!");
    GM.shutDown();
    return 0;
  }

  // Setup logging.
  LM.setFlush(true);
  LM.setLogLevel(1);
  LM.writeLog("Hello, Network! (v%.1f)", VERSION);


  for (int i = 0; i < NUM_FRUITS; i++) {
      std::string name = "sprites/" + FRUIT[i] + ".txt";
      RM.loadSprite(name, FRUIT[i]);
  }
  // Startup Server/Client.
  if (is_server)
    new Server;
  else
    new Client(argv[1]);

  // Run game (this blocks until game loop is over).
  GM.run();

  // Shut everything down.
  GM.shutDown();
}

///////////////////////////////////////////////
// Print usage message and exit.
void usage(void) {
  fprintf(stderr, "Hello, Network! (v%.1f)\n", VERSION);
  fprintf(stderr, "Usage: game [server name]:\n");
  fprintf(stderr, "\t[server name]  run as a client, connect to server\n");
  fprintf(stderr, "\t(no arg)       otherwise, run as a sever\n");
  exit(1);
}
