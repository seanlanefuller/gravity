gravity: gravity.cpp
	g++ -std=c++17 -O2 -Wall -Wextra \
gravity.cpp MidiFile.cpp MidiEvent.cpp MidiEventList.cpp MidiMessage.cpp Binasc.cpp Options.cpp \
-o gravity

clean:
	rm gravity
	rm gravity.mid
	rm gravity.abc
