# Compilatore e flag
CXX = g++
CXXFLAGS = -std=c++17 -Wall -I.

# Sorgenti necessari (anche se math.cpp non è più usato, lo lasciamo per semplicità)
SRCS = main.cpp math.cpp
# Oggetti da compilare
OBJS = $(SRCS:.cpp=.o)
# Nome dell'eseguibile
TARGET = main

# Regola principale: crea l'eseguibile
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

# Regola per compilare i file .cpp in file .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Regola per pulire i file generati
clean:
	rm -f $(TARGET) $(OBJS)