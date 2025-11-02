#include <iostream>
#include <random>
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

using namespace std;

// Dichiarazione della costante PI (necessaria per la distribuzione angolare)
const double PI = 3.14159265358979323846;

// =================================================================
// 🚀 Classe Veicolo
// =================================================================
class Vehicle {
public:
    Vehicle(default_random_engine& engine, uniform_real_distribution<double>& init_pos_dist, 
            uniform_real_distribution<double>& angle_dist, double V, double T)
        : V_(V), T_(T), RandomEngine_(engine), AngleDist_(angle_dist) {
        
        // Inizializzazione della posizione casuale [-10, 10] [cite: 68, 69]
        x_ = init_pos_dist(RandomEngine_);
        y_ = init_pos_dist(RandomEngine_);
        
        // Sceglie la direzione iniziale casuale [0, 2pi] [cite: 60]
        theta_ = AngleDist_(RandomEngine_);
    }

    void move() {
        // La nuova direzione theta viene scelta a random ogni T secondi [cite: 62]
        theta_ = AngleDist_(RandomEngine_);

        // Applica le formule di movimento (Eq. 2, 3) [cite: 64]
        x_ = x_ + T_ * V_ * sin(theta_);
        y_ = y_ + T_ * V_ * cos(theta_);
    }

    double get_x() const { return x_; }
    double get_y() const { return y_; }

private:
    double x_;
    double y_;
    double V_;
    double T_;
    double theta_;
    default_random_engine& RandomEngine_;
    uniform_real_distribution<double>& AngleDist_;
};


// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
void read_parameters(double& H, int& N, double& V, double& T) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[10];

    // Lettura H (orizzonte) [cite: 74, 75]
    fscanf(fptr, "%s %lf", label, &H);
    
    // Lettura N (numero veicoli) [cite: 78, 79]
    fscanf(fptr, "%s %d", label, &N);
    
    // Lettura V (velocita') [cite: 81, 82]
    fscanf(fptr, "%s %lf", label, &V);
    
    // Lettura T (time step) [cite: 84, 85]
    fscanf(fptr, "%s %lf", label, &T);
    
    fclose(fptr);
}

int main() {
    // Inizializzazione del motore casuale
    random_device myRandomDevice;
    unsigned int myseed = myRandomDevice();
    default_random_engine myRandomEngine(myseed);

    // Variabili per i parametri
    double H, V, T;
    int N;

    read_parameters(H, N, V, T);

    // Distribuzioni casuali
    uniform_real_distribution<double> init_pos_dist(-10.0, 10.0); // Posizione iniziale [cite: 68]
    uniform_real_distribution<double> angle_dist(0.0, 2.0 * PI); // Angolo [0, 2pi] [cite: 60, 62]

    // Creazione dei veicoli
    vector<Vehicle*> vehicles;
    for (int i = 0; i < N; ++i) {
        vehicles.push_back(new Vehicle(myRandomEngine, init_pos_dist, angle_dist, V, T));
    }

    // Apertura del file di output [cite: 96]
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        for (auto v : vehicles) delete v;
        return 1;
    }

    // Stampa dell'intestazione [cite: 96]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 

    double current_time = 0.0;
    
    // Stampa delle posizioni iniziali (t=0) [cite: 100]
    for (int i = 0; i < N; ++i) {
        fprintf(fp_results, "%.1lf %d %.2lf %.2lf\n", 
                0.0, i + 1, vehicles[i]->get_x(), vehicles[i]->get_y());
    }

    // Ciclo di simulazione
    while (current_time < H) { // H è l'orizzonte di simulazione [cite: 74, 75]
        current_time += T; // Il tempo avanza del time step T [cite: 84]

        if (current_time > H) break; 
        
        for (auto v : vehicles) {
            v->move(); // Aggiorna posizione e sceglie nuova direzione [cite: 62]
        }

        // Stampa delle posizioni al tempo 'current_time' [cite: 99]
        for (int i = 0; i < N; ++i) {
            // Formato: t i x y [cite: 99]
            fprintf(fp_results, "%.1lf %d %.2lf %.2lf\n", 
                    current_time, i + 1, vehicles[i]->get_x(), vehicles[i]->get_y());
        }
    }

    // Pulizia
    fclose(fp_results);
    for (auto v : vehicles) delete v;

    return 0;
}