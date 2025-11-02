#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <deque>    // Per la coda delle richieste
#include <map>

// Includiamo i componenti della libreria
#include "math.hpp" // Per la classe Data
#include "mocc.hpp" // Per real_t e urng_t

// Definizioni di tipo dalla libreria
using real_t = double;
using urng_t = std::default_random_engine;

// Matrice di transizione per la Catena di Markov
using MarkovMatrix = std::vector<std::vector<real_t>>;

/**
 * Sceglie lo stato successivo basandosi sulla riga della matrice di Markov
 * per lo stato corrente.
 */
int choose_next_state(int current_state, const MarkovMatrix& p, urng_t& urng, 
                      std::uniform_real_distribution<real_t>& dist) {
    real_t r = dist(urng);
    if (r < p[current_state][0]) {
        return 0;
    }
    if (r < p[current_state][0] + p[current_state][1]) {
        return 1;
    }
    return 2; // Assumendo che p_i,0 + p_i,1 + p_i,2 = 1
}

/**
 * Esegue una singola simulazione per H secondi e restituisce N/H.
 */
real_t run_single_simulation(int H, const MarkovMatrix& p, real_t T1, real_t T2, urng_t& urng) {
    
    int customer_state = 0;   // Il cliente inizia in stato 0 (idle) [cite: 11]
    bool was_active = false;  // Flag per tracciare la definizione di "customer" [cite: 47]
    int customers_served_count = 0;
    
    std::deque<int> request_queue; // Coda per le richieste 
    real_t server_time_busy = 0.0; // Tempo rimanente per il job corrente del server
    
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);

    // Esegui per H passi (secondi)
    for (int t = 0; t < H; ++t) {
        
        // 1. Logica del Server (processa 1 secondo di lavoro)
        if (server_time_busy > 0.0) {
            server_time_busy -= 1.0; // T=1 secondo [cite: 9]
        }
        
        // Se il server è libero, prova a prendere un nuovo job
        if (server_time_busy <= 0.0) {
            if (!request_queue.empty()) {
                int job_type = request_queue.front();
                request_queue.pop_front();
                
                server_time_busy = (job_type == 1) ? T1 : T2;
            }
        }
        
        // 2. Logica del Customer (transizione di stato)
        int next_state = choose_next_state(customer_state, p, urng, dist);
        
        if (next_state == 1 || next_state == 2) {
            // Il cliente ha inviato una richiesta
            request_queue.push_back(next_state);
            was_active = true; // Il cliente è stato "attivo"
        }
        
        if (next_state == 0 && was_active) {
            // Il cliente è tornato idle dopo essere stato attivo:
            // questo conta come un cliente servito 
            customers_served_count++;
            was_active = false;
        }
        
        customer_state = next_state;
    }
    
    // Ritorna il rateo N/H per questa singola esecuzione [cite: 50]
    return (real_t)customers_served_count / (real_t)H;
}

// --- Programma Principale (Simulazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";
    const int H = 10000;
    const int NUM_SIMULATIONS = 1000;

    // 1. Lettura parametri
    std::ifstream params("parameters.txt");
    MarkovMatrix p(3, std::vector<real_t>(3));
    real_t T1, T2;
    int i, j;
    real_t prob;

    // Legge i 9 valori della matrice di Markov [cite: 17-27]
    for (int k = 0; k < 9; ++k) {
        params >> i >> j >> prob;
        p[i][j] = prob;
    }
    // Legge T1 e T2 [cite: 28, 29]
    params >> T1;
    params >> T2;
    params.close();

    // 2. Esecuzione della Simulazione Monte Carlo
    Data stats; // Usiamo la classe Data per calcolare la media dei risultati
    urng_t master_urng(std::random_device{}());

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        real_t n_over_h = run_single_simulation(H, p, T1, T2, master_urng);
        stats.insertDataPoint(n_over_h);
    }

    // 3. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    // Formattiamo come da esempio
    results << "Avg " << std::fixed << std::setprecision(2) << stats.mean() << std::endl;
    results.close();

    return 0;
}