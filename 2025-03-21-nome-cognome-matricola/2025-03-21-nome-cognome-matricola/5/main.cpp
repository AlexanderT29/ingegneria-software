#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <deque>
#include <numeric> // Per std::accumulate
#include <limits>  // Per std::numeric_limits

#include "math.hpp" 
#include "mocc.hpp" 

// Definizioni di tipo
using real_t = double;
using urng_t = std::default_random_engine;

// Struttura Server (invariata)
struct Server {
    std::vector<real_t> cache;      
    std::vector<int> sales_db;      
    std::deque<int> customer_fifo;  
    int update_timer;               

    Server(int k, const std::vector<real_t>& initial_db) 
        : cache(initial_db), sales_db(k, 0), update_timer(0) {}
};

// Funzione helper per scegliere un'azione (invariata)
int choose_from_probs(const std::vector<real_t>& probs, urng_t& urng, 
                      std::uniform_real_distribution<real_t>& dist) {
    real_t r = dist(urng);
    real_t cumulative = 0.0;
    for (size_t i = 0; i < probs.size(); ++i) {
        cumulative += probs[i];
        if (r < cumulative) {
            return i;
        }
    }
    return probs.size() - 1;
}

/**
 * Esegue una singola simulazione per H secondi e restituisce
 * una coppia: <total_transactions, total_oversells>
 */
std::pair<long long, long long> run_single_simulation(
    int H, int n, int k, real_t a, // 'a' è ora un parametro
    const std::vector<real_t>& p_probs,
    const std::vector<real_t>& f_probs,
    urng_t& urng,
    std::uniform_real_distribution<real_t>& dist) 
{
    // --- Inizializzazione ---
    std::vector<real_t> central_db(k, 100.0); // Stock iniziale
    long long transaction_count = 0; 
    long long oversell_count = 0;
    
    std::deque<int> supplier_fifo; 
    std::deque<std::vector<int>> server_update_fifo; 

    std::vector<Server> servers;
    for(int i = 0; i < n; ++i) {
        servers.emplace_back(k, central_db);
    }

    // --- Loop di Simulazione (per H secondi) ---
    for (int t = 0; t < H; ++t) {
        
        // --- 1. Clienti ---
        for (int i = 0; i < n; ++i) {
            int req = choose_from_probs(p_probs, urng, dist);
            if (req > 0 && servers[i].customer_fifo.size() < 1000) {
                servers[i].customer_fifo.push_back(req - 1);
            }
        }
        
        // --- 2. Fornitore ---
        int sup_req = choose_from_probs(f_probs, urng, dist);
        if (sup_req > 0) {
            supplier_fifo.push_back(sup_req - 1);
        }
        
        // --- 3. Server ---
        for (int i = 0; i < n; ++i) {
            if (servers[i].update_timer > 0) {
                servers[i].update_timer--;
                if (servers[i].update_timer == 0) {
                    servers[i].cache = central_db;
                    std::fill(servers[i].sales_db.begin(), servers[i].sales_db.end(), 0);
                }
            } else {
                if (!servers[i].customer_fifo.empty()) {
                    transaction_count++; // CONTA LA TRANSAZIONE
                    
                    int product_idx = servers[i].customer_fifo.front();
                    servers[i].customer_fifo.pop_front();
                    
                    if (servers[i].cache[product_idx] > servers[i].sales_db[product_idx]) {
                        servers[i].sales_db[product_idx]++;
                    }
                }
                
                int total_sales = 0;
                for(int s : servers[i].sales_db) total_sales += s;

                if (dist(urng) < a && total_sales > 0) 
                {
                    servers[i].update_timer = 10; 
                    server_update_fifo.push_back(servers[i].sales_db);
                }
            }
        }
        
        // --- 4. DB Centrale ---
        if (!supplier_fifo.empty()) {
            int product_idx = supplier_fifo.front();
            supplier_fifo.pop_front();
            central_db[product_idx]++;
        }
        
        if (!server_update_fifo.empty()) {
            std::vector<int> sales = server_update_fifo.front();
            server_update_fifo.pop_front();
            
            for (int i = 0; i < k; ++i) {
                central_db[i] -= sales[i];
                if (central_db[i] < 0) {
                    oversell_count += static_cast<long long>(std::abs(central_db[i])); // CONTA L'OVERSELL
                    central_db[i] = 0; 
                }
            }
        }
    }
    return {transaction_count, oversell_count};
}

// --- Programma Principale (Ottimizzazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";
    const int NUM_SIMULATIONS = 1000;

    // 1. Lettura parametri (Notare che 'a' non viene letto)
    std::ifstream params("parameters.txt");
    int H, n, k;
    params >> H >> n >> k; // 
    
    std::vector<real_t> p_probs(k + 1);
    params >> p_probs[0]; 
    for(int i = 1; i <= k; ++i) params >> p_probs[i];
    
    std::vector<real_t> f_probs(k + 1);
    params >> f_probs[0];
    for(int i = 1; i <= k; ++i) params >> f_probs[i];
    
    params.close();

    // 2. Setup Ottimizzazione Monte Carlo
    urng_t urng(std::random_device{}());
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);
    // 'a' è una probabilità, quindi la cerchiamo nell'intervallo [0.0, 1.0]
    std::uniform_real_distribution<real_t> a_dist(0.0, 1.0); 

    real_t a_best = 0.0;
    real_t W_best = 0.0;
    real_t S_best = 0.0;
    real_t J_best = std::numeric_limits<real_t>::lowest();

    // 3. Esecuzione del loop di ottimizzazione
    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        
        real_t current_a = a_dist(urng); // Scegli un 'a' casuale
        
        // Esegui una singola simulazione con questo 'a'
        auto counts = run_single_simulation(H, n, k, current_a, p_probs, f_probs, urng, dist);
        
        long long Z_run_count = counts.first;
        long long S_run_count = counts.second;

        // Calcola i ratei per QUESTA SINGOLA RUN
        real_t W_run_rate = (n > 0 && H > 0) ? (static_cast<real_t>(Z_run_count) / (real_t)(n * H)) : 0.0;
        real_t S_run_rate = (n > 0 && H > 0) ? (static_cast<real_t>(S_run_count) / (real_t)(n * H)) : 0.0;
        
        // Calcola il J per questa run [cite: 12]
        real_t J_run = W_run_rate - S_run_rate;
        
        // Controlla se è il nuovo migliore
        if (J_run > J_best) {
            J_best = J_run;
            a_best = current_a;
            W_best = W_run_rate;
            S_best = S_run_rate;
        }
    }

    // 4. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    results << std::fixed << std::setprecision(2);
    results << "A " << a_best << std::endl;
    results << "W " << W_best << std::endl;
    results << "S " << S_best << std::endl;
    results << "J " << J_best << std::endl;
    results.close();

    return 0;
}