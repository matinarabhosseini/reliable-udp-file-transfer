CXX = g++
CXXFLAGS = -std=c++11 -Wall -O2

all: sender receiver

sender: sender.cpp packet.hpp timer.hpp logger.hpp
	$(CXX) $(CXXFLAGS) sender.cpp -o sender

receiver: receiver.cpp packet.hpp timer.hpp logger.hpp
	$(CXX) $(CXXFLAGS) receiver.cpp -o receiver

clean:
	rm -f sender receiver output.txt
