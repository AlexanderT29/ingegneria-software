#include <iostream>
#include <random>
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <limits>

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
        
        // Inizializzazione della posizione casuale [-10, 10]
        x_ = init_pos_dist(RandomEngine_);
        y_ = init_pos_dist(RandomEngine_);
    }

    // --- Movimento Casuale (per Veicoli 2...N) ---
    void move_randomly() {
        double theta = AngleDist_(RandomEngine_); // Angolo casuale [0, 2pi]
        move_with_angle(theta);
    }

    // --- Movimento Intelligente (per Veicolo 1) ---
    void move_smart(double R, const vector<Vehicle*>& all_vehicles) {
        int quadrant_counts[4] = {0, 0, 0, 0};

        // 1. Controlla tutti gli altri veicoli
        for (const auto& other_v : all_vehicles) {
            if (other_v == this) continue; // Ignora se stesso

            double dx = other_v->get_x() - this->x_;
            double dy = other_v->get_y() - this->y_;
            double dist = std::hypot(dx, dy); // Calcola distanza (ipotenusa)

            // Se il veicolo è nel raggio R
            if (dist <= R) {
                // Classifica in base al quadrante [cite: 263, 264, 265, 266]
                if (dx >= 0 && dy >= 0) {
                    quadrant_counts[0]++; // Q0: Nord-Est
                } else if (dx >= 0 && dy < 0) {
                    quadrant_counts[1]++; // Q1: Sud-Est
                } else if (dx < 0 && dy < 0) {
                    quadrant_counts[2]++; // Q2: Sud-Ovest
                } else {
                    quadrant_counts[3]++; // Q3: Nord-Ovest
                }
            }
        }

        // 2. Trova il quadrante con il minor numero di veicoli 
        int min_count = quadrant_counts[0];
        int best_quadrant = 0;
        for (int i = 1; i < 4; ++i) {
            if (quadrant_counts[i] < min_count) {
                min_count = quadrant_counts[i];
                best_quadrant = i;
            }
        }

        // 3. Scegli un angolo casuale all'interno del quadrante migliore [cite: 261]
        double angle_start = best_quadrant * PI / 2.0;
        double angle_end = (best_quadrant + 1) * PI / 2.0;
        uniform_real_distribution<double> quad_angle_dist(angle_start, angle_end);
        
        double theta = quad_angle_dist(RandomEngine_);
        
        // 4. Muovi in quella direzione
        move_with_angle(theta);
    }

    // --- Funzione di Movimento Base ---
    void move_with_angle(double theta) {
        // Applica le formule di movimento (Eq. 2, 3) [cite: 15, 16]
        x_ = x_ + T_ * V_ * sin(theta);
        y_ = y_ + T_ * V_ * cos(theta);
    }

    double get_x() const { return x_; }
    double get_y() const { return y_; }

private:
    double x_;
    double y_;
    double V_;
    double T_;
    default_random_engine& RandomEngine_;
    uniform_real_distribution<double>& AngleDist_; // Distribuzione completa [0, 2pi]
};


// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
void read_parameters(double& H, int& N, double& V, double& T, double& R) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[10];

    fscanf(fptr, "%s %lf", label, &H); // Orizzonte [cite: 25]
    fscanf(fptr, "%s %d", label, &N); // Veicoli [cite: 29]
    fscanf(fptr, "%s %lf", label, &V); // Velocita' [cite: 32]
    fscanf(fptr, "%s %lf", label, &T); // Time step [cite: 35]
    fscanf(fptr, "%s %lf", label, &R); // Raggio (Aggiunto per Ex2)
    
    fclose(fptr);
}

int main() {
    // Inizializzazione del motore casuale
    random_device myRandomDevice;
    unsigned int myseed = myRandomDevice();
    default_random_engine myRandomEngine(myseed);

    // Variabili per i parametri
    double H, V, T, R;
    int N;

    read_parameters(H, N, V, T, R);

    // Distribuzioni casuali
    uniform_real_distribution<double> init_pos_dist(-10.0, 10.0); // Posizione iniziale [cite: 19]
    uniform_real_distribution<double> angle_dist(0.0, 2.0 * PI); // Angolo [0, 2pi] [cite: 11]

    const int NUM_SIMULATIONS = 1000; 
    double total_sum_of_averages = 0.0;
    int sims_with_intervals = 0; // Contatore per le simulazioni con almeno 2 collisioni

    // Ciclo Monte Carlo [cite: 270]
    for (int sim = 0; sim < NUM_SIMULATIONS; ++sim) {
        // Creazione dei veicoli
        vector<Vehicle*> vehicles;
        for (int i = 0; i < N; ++i) {
            vehicles.push_back(new Vehicle(myRandomEngine, init_pos_dist, angle_dist, V, T));
        }

        vector<double> collision_times;
        bool was_v1_collided = false;
        double current_time = 0.0;

        // Ciclo di simulazione (fino a Orizzonte H)
        while (current_time < H) {
            current_time += T;

            // Muovi il Veicolo 1 (Smart)
            vehicles[0]->move_smart(R, vehicles);

            // Muovi gli altri veicoli (Random)
            for (int i = 1; i < N; ++i) {
                vehicles[i]->move_randomly();
            }

            // Controllo collisioni per Veicolo 1
            bool is_v1_collided = false;
            for (int i = 1; i < N; ++i) {
                double dist = std::hypot(vehicles[0]->get_x() - vehicles[i]->get_x(),
                                         vehicles[0]->get_y() - vehicles[i]->get_y());
                if (dist <= R) {
                    is_v1_collided = true;
                    break;
                }
            }

            // Rileva l' *inizio* di un evento di collisione
            if (is_v1_collided && !was_v1_collided) {
                collision_times.push_back(current_time);
            }
            was_v1_collided = is_v1_collided;
        }

        // Calcola il tempo medio TRA le collisioni per questa simulazione
        if (collision_times.size() > 1) {
            double sum_of_intervals = 0.0;
            for (size_t i = 1; i < collision_times.size(); ++i) {
                sum_of_intervals += (collision_times[i] - collision_times[i-1]);
            }
            double avg_time_this_sim = sum_of_intervals / (collision_times.size() - 1);
            total_sum_of_averages += avg_time_this_sim;
            sims_with_intervals++;
        }

        // Pulizia per questa simulazione
        for (auto v : vehicles) delete v;
    }

    // Calcolo della media finale
    double final_C_bar = 0.0;
    if (sims_with_intervals > 0) {
        final_C_bar = total_sum_of_averages / sims_with_intervals;
    } else {
        // Se non ci sono mai state >1 collisioni, il tempo medio è H
        final_C_bar = H;
    }

    // Apertura del file di output
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Stampa dell'intestazione [cite: 272]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 
    // Stampa del risultato [cite: 275]
    fprintf(fp_results, "C %lf\n", final_C_bar);
    
    fclose(fp_results);

    return 0;
}