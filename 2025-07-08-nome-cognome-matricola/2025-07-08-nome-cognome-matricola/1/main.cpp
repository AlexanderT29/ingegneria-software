#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <cmath> // Per sin, cos, pow, M_PI
#include <random>
#include <limits> // Per numeric_limits

// Assicura che M_PI sia definito (necessario su alcuni compilatori)
#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

using namespace std;

// Parametri globali letti da file
double H, A, V, T;
int M, N, Q;

/**
 * @brief Struttura per rappresentare un veicolo
 */
struct Vehicle {
    double x1, x2; // Posizione corrente [cite: 14]
    double z1, z2; // Posizione target [cite: 13, 29]
};

/**
 * @brief Legge i parametri di simulazione da "parameters.txt".
 * L'ordine di lettura segue l'esempio nel PDF .
 */
void read_parameters(double& H, int& M, int& N, double& A, double& V, int& Q, double& T) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[20];

    fscanf(fptr, "%s %lf", label, &H); // Orizzonte [cite: 38]
    fscanf(fptr, "%s %d", label, &M);  // Simulazioni Montecarlo [cite: 41]
    fscanf(fptr, "%s %d", label, &N);  // Numero veicoli [cite: 44]
    fscanf(fptr, "%s %lf", label, &A); // Parametro A [cite: 47]
    fscanf(fptr, "%s %lf", label, &V); // Velocità [cite: 50]
    fscanf(fptr, "%s %d", label, &Q);  // Quanti [cite: 53]
    fscanf(fptr, "%s %lf", label, &T); // Time step [cite: 56]
    
    fclose(fptr);
}

/**
 * @brief Calcola il valore della funzione F_i(X) per il veicolo 'i'.
 * Implementa la Formula (1) del PDF.
 */
double calculate_F_i(int i, const vector<Vehicle>& vehicles, double A, int N) {
    double term1 = 0.0;
    double term2 = 0.0;

    const Vehicle& vi = vehicles[i];

    // Termine 1: Distanza dal target
    // A * sum( (x_ik - z_ik)^2 ) 
    term1 = A * (pow(vi.x1 - vi.z1, 2) + pow(vi.x2 - vi.z2, 2));

    // Termine 2: Distanza dagli altri veicoli
    // -(1-A) * sum( (x_jk - x_ik)^2 ) 
    for (int j = 0; j < N; ++j) {
        if (i == j) continue;
        const Vehicle& vj = vehicles[j];
        term2 += (pow(vj.x1 - vi.x1, 2) + pow(vj.x2 - vi.x2, 2));
    }

    return term1 - (1.0 - A) * term2;
}

/**
 * @brief Esegue una singola simulazione Montecarlo completa.
 * @param engine Il motore di generazione casuale per questa simulazione.
 * @return Il collision rate (collisioni totali / H) per questa simulazione.
 */
double run_single_simulation(default_random_engine& engine) {
    
    // Distribuzioni per l'inizializzazione e il rumore
    uniform_real_distribution<double> pos_dist(-50.0, 50.0);   // Per posizioni iniziali 
    uniform_real_distribution<double> noise_dist(-20.0, 2.0);  // Per rumore w1, w2 [cite: 22]

    vector<Vehicle> vehicles(N);
    
    // Inizializza posizioni e target
    for (int i = 0; i < N; ++i) {
        // Posizione iniziale casuale 
        vehicles[i].x1 = pos_dist(engine);
        vehicles[i].x2 = pos_dist(engine);

        // Target deterministico 
        if (N > 1) {
            vehicles[i].z1 = -50.0 + 100.0 * (double)i / (double)(N - 1);
            vehicles[i].z2 = -50.0 + 100.0 * (double)i / (double)(N - 1);
        } else {
            // Caso N=1, il target è arbitrario (es. -50, -50)
            vehicles[i].z1 = -50.0;
            vehicles[i].z2 = -50.0;
        }
    }

    long long total_collisions = 0;
    double current_time = 0.0;
    vector<double> chosen_thetas(N); // Per memorizzare le decisioni
    const double d_theta = 2.0 * M_PI / (double)Q; // Dimensione di un quanto 

    // Loop di simulazione principale
    while (current_time < H) {

        // 1. FASE DI SCELTA (Decisione theta)
        // Tutti i veicoli scelgono il loro theta_i basandosi sullo stato CORRENTE
        vector<Vehicle> current_state = vehicles; // Copia stato per le decisioni

        for (int i = 0; i < N; ++i) {
            double best_F = numeric_limits<double>::max();
            double best_theta = 0.0;

            // Testa tutti i Q possibili angoli [cite: 20, 21]
            for (int j = 1; j <= Q; ++j) {
                double test_theta = j * d_theta;
                
                // Crea uno stato futuro ipotetico X_next (senza rumore, solo per veicolo i)
                vector<Vehicle> X_next = current_state;
                X_next[i].x1 = current_state[i].x1 + T * V * sin(test_theta);
                X_next[i].x2 = current_state[i].x2 + T * V * cos(test_theta);

                // Calcola F_i in questo stato ipotetico
                double test_F = calculate_F_i(i, X_next, A, N);

                if (test_F < best_F) {
                    best_F = test_F;
                    best_theta = test_theta;
                }
            }
            chosen_thetas[i] = best_theta; // Memorizza la scelta
        }

        // 2. FASE DI MOVIMENTO (Aggiornamento Posizione)
        // Tutti i veicoli si muovono SIMULTANEAMENTE usando il theta scelto
        for (int i = 0; i < N; ++i) {
            double w1 = noise_dist(engine); // [cite: 22]
            double w2 = noise_dist(engine); // [cite: 22]
            double theta_i = chosen_thetas[i];

            // Applica formule (2) e (3) [cite: 24]
            vehicles[i].x1 += T * V * sin(theta_i + w1);
            vehicles[i].x2 += T * V * cos(theta_i + w2);
        }

        // 3. FASE DI CONTROLLO COLLISIONI
        // Controlla le collisioni *dopo* che tutti si sono mossi
        for (int i = 0; i < N; ++i) {
            for (int j = i + 1; j < N; ++j) {
                double dx = vehicles[i].x1 - vehicles[j].x1;
                double dy = vehicles[i].x2 - vehicles[j].x2;
                double dist_sq = dx * dx + dy * dy;

                // Collisione se distanza <= 0.1 
                if (dist_sq <= (0.1 * 0.1)) {
                    total_collisions++;
                }
            }
        }

        // 4. Avanza il tempo
        current_time += T;
    }

    // Calcola il rate per questa singola simulazione 
    return (double)total_collisions / H;
}


// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
int main() {
    // Inizializzazione del motore casuale principale (per i seed)
    random_device rd;

    // Lettura parametri
    read_parameters(H, M, N, A, V, Q, T);

    double total_collision_rate_sum = 0.0;

    // Ciclo Monte Carlo (M simulazioni) [cite: 34]
    for (int i = 0; i < M; ++i) {
        // Crea un nuovo motore per ogni simulazione per garantire indipendenza
        default_random_engine sim_engine(rd()); 
        total_collision_rate_sum += run_single_simulation(sim_engine);
    }

    // Calcola il valore atteso (media) [cite: 34]
    double expected_collision_rate = total_collision_rate_sum / (double)M;

    // Scrittura file di output
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Stampa dell'intestazione (come da esempio) [cite: 73]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 
    
    // Stampa del collision rate [cite: 71, 74]
    fprintf(fp_results, "C %lf\n", expected_collision_rate);
    
    fclose(fp_results);

    return 0;
}