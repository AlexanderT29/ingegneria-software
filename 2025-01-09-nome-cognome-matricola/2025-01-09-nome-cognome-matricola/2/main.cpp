#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <random>
#include <iomanip>

#include "mocc.hpp"
// La classe Data non è più necessaria, ma includiamo le altre per coerenza
#include "math.hpp"

// Struttura per rappresentare una singola transizione del MDP
struct Transition {
    int to_state;
    real_t probability;
    real_t cost;
};

// Mappa per memorizzare il MDP: stato di partenza -> lista di transizioni possibili
using MdpGraph = std::map<int, std::vector<Transition>>;

int main() {
    std::string root_dir_name = "2025-01-09-Alexander-Tesoro-1696034";

    // --- 1. Lettura e Parsing di parameters.txt ---
    std::ifstream params_file("parameters.txt");
    if (!params_file.is_open()) {
        std::cerr << "Errore: impossibile aprire parameters.txt" << std::endl;
        return 1;
    }

    real_t max_cost_C = 0.0;
    int N = 0;
    MdpGraph mdp;
    std::string line;

    // Legge la prima riga per il costo C 
    std::getline(params_file, line);
    std::stringstream cost_ss(line);
    char dummy_char;
    cost_ss >> dummy_char >> max_cost_C;

    // Legge la seconda riga per N
    std::getline(params_file, line);
    std::stringstream n_ss(line);
    n_ss >> dummy_char >> N;

    // Legge le transizioni
    while (std::getline(params_file, line)) {
        std::stringstream line_ss(line);
        char type;
        int from, to;
        real_t prob, cost;
        line_ss >> type >> from >> to >> prob >> cost;

        if (type == 'A') {
            mdp[from].push_back({to, prob, cost});
        }
    }
    params_file.close();

    // --- 2. Esecuzione della Simulazione Monte Carlo ---
    const int NUM_SIMULATIONS = 1000;
    int successful_simulations = 0; // Contatore per le simulazioni con costo <= C
    
    urng_t urng(std::random_device{}());
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        int current_state = 0;
        real_t total_cost = 0.0;
        
        while (current_state != N - 1) {
            real_t random_p = dist(urng);
            real_t cumulative_prob = 0.0;
            
            for (const auto& transition : mdp[current_state]) {
                cumulative_prob += transition.probability;
                if (random_p <= cumulative_prob) {
                    total_cost += transition.cost;
                    current_state = transition.to_state;
                    break;
                }
            }
        }
        
        // Controlla se il costo di questa simulazione rispetta il vincolo
        if (total_cost <= max_cost_C) {
            successful_simulations++;
        }
    }

    // Calcola la probabilità
    real_t probability = (real_t)successful_simulations / NUM_SIMULATIONS;

    // --- 3. Scrittura del file results.txt ---
    std::ofstream results_file("results.txt");
    if (!results_file.is_open()) {
        std::cerr << "Errore: impossibile creare results.txt" << std::endl;
        return 1;
    }

    results_file << root_dir_name << std::endl;

    // Scrive la probabilità calcolata con il formato richiesto 
    results_file << "P " << std::fixed << std::setprecision(2) << probability << std::endl;
    
    results_file.close();

    return 0;
}