# Compilatore C++
CXX = g++

# Flag di compilazione:
# -Wall -Wextra = Abilita tutti i warning principali
# -std=c++11   = Usa lo standard C++11
# -g            = Includi informazioni di debug
CXXFLAGS = -Wall -Wextra -std=c++11 -g

# Flag del linker:
# -lm = Linka la libreria matematica (per cmath)
LDFLAGS = -lm

# Nome dell'eseguibile finale
TARGET = main

# File sorgente .cpp da compilare
# Dobbiamo includere time.cpp perché main.cpp usa la classe Timer
SRCS = main.cpp time.cpp

# Genera automaticamente i nomi dei file oggetto (.o)
OBJS = $(SRCS:.cpp=.o)

# Target di default: compila l'eseguibile
all: $(TARGET)

# Regola per linkare l'eseguibile finale
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Regola generica per compilare i file .o dai .cpp
# $< è il nome del sorgente (es. main.cpp)
# $@ è il nome del target (es. main.o)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Target "clean" per rimuovere i file generati
clean:
	rm -f $(TARGET) $(OBJS)