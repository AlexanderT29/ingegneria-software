#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <random>
#include <iomanip>

#include "mocc.hpp"
#include "math.hpp"

// Struttura per rappresentare una singola transizione del MDP
struct Transition {
    int to_state;
    real_t probability;
    real_t cost;
};

// Mappa per memorizzare il MDP: stato di partenza -> lista di transizioni possibili
using MdpGraph = std::map<int, std::vector<Transition>>;

int main() { // Rimosso (int argc, char* argv[])
    // --- MODIFICA RICHIESTA ---
    // Il nome della root directory è ora inserito direttamente nel codice.
    std::string root_dir_name = "2025-01-09-Alexander-Tesoro-1696034";
    // -------------------------

    // --- 1. Lettura e Parsing di parameters.txt ---
    std::ifstream params_file("parameters.txt");
    if (!params_file.is_open()) {
        std::cerr << "Errore: impossibile aprire parameters.txt" << std::endl;
        return 1;
    }

    int N = 0;
    MdpGraph mdp;
    std::string line;

    // Legge la prima riga per N
    std::getline(params_file, line);
    std::stringstream ss(line);
    char dummy;
    ss >> dummy >> N;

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
    Data cost_data; // Usiamo la classe Data per calcolare media e stddev

    // Inizializziamo il generatore di numeri casuali
    urng_t urng(std::random_device{}());
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        int current_state = 0; // Lo stato iniziale è sempre 0
        real_t total_cost = 0.0;
        
        // Simula un percorso finché non si raggiunge lo stato finale N-1
        while (current_state != N - 1) {
            real_t random_p = dist(urng);
            real_t cumulative_prob = 0.0;
            
            // Seleziona la prossima transizione in base alla probabilità
            for (const auto& transition : mdp[current_state]) {
                cumulative_prob += transition.probability;
                if (random_p <= cumulative_prob) {
                    total_cost += transition.cost;
                    current_state = transition.to_state;
                    break;
                }
            }
        }
        cost_data.insertDataPoint(total_cost);
    }

    // --- 3. Scrittura del file results.txt ---
    std::ofstream results_file("results.txt");
    if (!results_file.is_open()) {
        std::cerr << "Errore: impossibile creare results.txt" << std::endl;
        return 1;
    }

    // Scrive la prima riga con il nome della root directory
    results_file << root_dir_name << std::endl;

    // Scrive il valore atteso del costo
    results_file << "C " << std::fixed << std::setprecision(1) << cost_data.mean() << std::endl;
    
    results_file.close();

    return 0;
}