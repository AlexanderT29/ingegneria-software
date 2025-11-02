# Compilatore e flag
CXX = g++
CXXFLAGS = -std=c++17 -Wall -I.

# Sorgenti necessari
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

# Regola per pulire i file generati (eseguibile e file oggetto)
clean:
	rm -f $(TARGET) $(OBJS)