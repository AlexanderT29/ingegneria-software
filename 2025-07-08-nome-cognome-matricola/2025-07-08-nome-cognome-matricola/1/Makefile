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

# Target di default: compila tutto
all: $(TARGET)

# Regola per creare l'eseguibile
$(TARGET): main.o
	$(CXX) $(CXXFLAGS) main.o -o $(TARGET) $(LDFLAGS)

# Regola per compilare il file oggetto
main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

# Target "clean" per rimuovere i file generati
clean:
	rm -f $(TARGET) *.o