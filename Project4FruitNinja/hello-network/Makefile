#
# Makefile for "Hello, Network!" using Dragonfly
#
# Copyright Mark Claypool and WPI, 2018, 2024
#
# 'make depend' to generate new dependency list
# 'make clean' to remove all constructed files
# 'make' to build executable
#
# Variables of interest:
#   GAMESRC is the source code files for the game
#   GAME is the game main() source
#

CC= g++ 

HOME= /home/claypool
DF= $(HOME)/proj/dragonfly/dragonfly-src

### Uncomment only 1 of the below! ###

# 1) Uncomment below for Linux (64-bit)
DFLIB= -ldragonfly
SFMLLIB= -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio 
LINKLIB= $(DFLIB) $(SFMLLIB) 
LINKDIR= -L$(DF) -L$(HOME)/src/SFML/lib   
INCDIR= -I$(DF) -I$(HOME)/src/SFML/include 

# 2) Uncomment below for Mac (64-bit)
#LINKLIB= -ldragonfly-mac64 -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio 
#LINKDIR= -L/usr/local/Cellar/sfml/2.4.0/lib/ -L../dragonfly/lib/ 
#INCDIR= -I/usr/local/Cellar/sfml/2.4.0/include/ -I../dragonfly/include/

CFLAGS= -std=c++17

######

GAMESRC= \
	Click.cpp \
	Client.cpp \
	Server.cpp \

GAME= game.cpp
EXECUTABLE= game
OBJECTS= $(GAMESRC:.cpp=.o)

all: $(EXECUTABLE) Makefile 

$(EXECUTABLE): $(ENGINE) $(OBJECTS) $(GAME) $(GAMESRC) Makefile
	$(CC) $(GAME) $(OBJECTS) $(CFLAGS) -o $@ $(INCDIR) $(LINKDIR) $(LINKLIB) 

.cpp.o: 
	$(CC) -c $(INCDIR) $(CFLAGS) $< -o $@

clean:
	rm -f $(OBJECTS) $(EXECUTABLE) core *.log Makefile.bak *~

depend: 
	makedepend *.cpp 2> /dev/null

# DO NOT DELETE
