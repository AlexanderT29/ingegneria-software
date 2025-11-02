#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <deque>    // Per la coda delle richieste
#include <map>

// Non abbiamo più bisogno di math.hpp, ma includiamo mocc.hpp
#include "mocc.hpp" 

// Definizioni di tipo
using real_t = double;
using urng_t = std::default_random_engine;

// Matrice di transizione per la Catena di Markov
using MarkovMatrix = std::vector<std::vector<real_t>>;

/**
 * Sceglie lo stato successivo (come in Ex3 e 4)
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
    return 2;
}

/**
 * Esegue una singola simulazione per H secondi e restituisce 'true' se
 * la coda ha MAI superato L, 'false' altrimenti.
 */
bool run_single_simulation(int H, const MarkovMatrix& p, real_t T1, real_t T2, urng_t& urng, int L) {
    
    int customer_state = 0;
    std::deque<int> request_queue;
    real_t server_time_busy = 0.0;
    
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);

    for (int t = 0; t < H; ++t) {
        
        // 1. Logica del Server
        if (server_time_busy > 0.0) {
            server_time_busy -= 1.0; 
        }
        
        if (server_time_busy <= 0.0) {
            if (!request_queue.empty()) {
                int job_type = request_queue.front();
                request_queue.pop_front();
                server_time_busy = (job_type == 1) ? T1 : T2;
            }
        }
        
        // 2. Logica del Customer
        int next_state = choose_next_state(customer_state, p, urng, dist);
        
        if (next_state == 1 || next_state == 2) {
            request_queue.push_back(next_state);
        }
        
        // --- MODIFICA CHIAVE ---
        // Controlliamo se la coda ha superato la soglia L [cite: 259]
        if (request_queue.size() > L) {
            // Se la soglia è superata anche solo una volta,
            // questa simulazione conta come "successo" e possiamo fermarci.
            return true;
        }
        // ---------------------
        
        customer_state = next_state;
    }
    
    // Se il loop finisce senza aver mai superato L, questa run è un "fallimento"
    return false;
}

// --- Programma Principale (Simulazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";
    const int H = 10000;
    const int NUM_SIMULATIONS = 1000;

    // 1. Lettura parametri
    std::ifstream params("parameters.txt");
    int L; // La nuova soglia [cite: 256]
    char dummy;
    
    params >> dummy >> L; // Legge la prima riga per L

    MarkovMatrix p(3, std::vector<real_t>(3));
    real_t T1, T2;
    int i, j;
    real_t prob;

    for (int k = 0; k < 9; ++k) {
        params >> i >> j >> prob;
        p[i][j] = prob;
    }
    params >> T1;
    params >> T2;
    params.close();

    // 2. Esecuzione della Simulazione Monte Carlo
    int exceeded_runs = 0; // Contatore per le run "riuscite"
    urng_t master_urng(std::random_device{}());

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        // Eseguiamo una run e vediamo se ha superato la soglia
        if (run_single_simulation(H, p, T1, T2, master_urng, L)) {
            exceeded_runs++;
        }
    }

    // 3. Calcolo della probabilità finale
    real_t probability = (real_t)exceeded_runs / NUM_SIMULATIONS;

    // 4. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    // Formato richiesto "P <valore della probabilità>" [cite: 262]
    results << "P " << std::fixed << std::setprecision(2) << probability << std::endl;
    results.close();

    return 0;
}