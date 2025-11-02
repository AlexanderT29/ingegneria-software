#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <deque>
#include <numeric> // Per std::accumulate

#include "math.hpp" 
#include "mocc.hpp" 

// Struttura per memorizzare lo stato di un singolo server
struct Server {
    std::vector<real_t> cache;      
    std::vector<int> sales_db;      
    std::deque<int> customer_fifo;  
    int update_timer;               

    Server(int k, const std::vector<real_t>& initial_db) 
        : cache(initial_db), sales_db(k, 0), update_timer(0) {}
};

// Funzione helper per scegliere un'azione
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
 * il numero totale di oversells per quella run.
 */
long long run_single_simulation(
    int H, int n, int k, real_t a,
    const std::vector<real_t>& p_probs,
    const std::vector<real_t>& f_probs,
    urng_t& urng,
    std::uniform_real_distribution<real_t>& dist) 
{
    // --- Inizializzazione ---
    // Partiamo con 100 unità per prodotto, come da nostra correzione
    std::vector<real_t> central_db(k, 100.0); 
    long long oversell_count = 0;
    
    std::deque<int> supplier_fifo; 
    std::deque<std::vector<int>> server_update_fifo; 

    std::vector<Server> servers;
    for(int i = 0; i < n; ++i) {
        servers.emplace_back(k, central_db);
    }

    // --- Loop di Simulazione (per H secondi) ---
    for (int t = 0; t < H; ++t) {
        
        // --- 1. Clienti generano richieste ---
        for (int i = 0; i < n; ++i) {
            int req = choose_from_probs(p_probs, urng, dist);
            if (req > 0 && servers[i].customer_fifo.size() < 1000) {
                servers[i].customer_fifo.push_back(req - 1);
            }
        }
        
        // --- 2. Fornitore genera rifornimenti ---
        int sup_req = choose_from_probs(f_probs, urng, dist);
        if (sup_req > 0) {
            supplier_fifo.push_back(sup_req - 1);
        }
        
        // --- 3. Server processano il lavoro ---
        for (int i = 0; i < n; ++i) {
            if (servers[i].update_timer > 0) {
                // Server bloccato per aggiornamento DB
                servers[i].update_timer--;
                if (servers[i].update_timer == 0) {
                    // Aggiornamento finito: ricarica la cache dal DB
                    servers[i].cache = central_db;
                    // E resetta il contatore delle vendite locali
                    std::fill(servers[i].sales_db.begin(), servers[i].sales_db.end(), 0);
                }
            } else {
                // Server non bloccato, processa una richiesta se c'è
                if (!servers[i].customer_fifo.empty()) {
                    int product_idx = servers[i].customer_fifo.front();
                    servers[i].customer_fifo.pop_front();
                    
                    // Controlla la disponibilità locale [cite: 178]
                    if (servers[i].cache[product_idx] > servers[i].sales_db[product_idx]) {
                        // Vendita riuscita (localmente), registra la vendita [cite: 177]
                        servers[i].sales_db[product_idx]++;
                    }
                }
                
                // --- LOGICA DI AGGIORNAMENTO CORRETTA ---
                // Il server decide di aggiornare il DB con probabilità 'a' [cite: 182]
                // Lo fa solo se ha effettivamente vendite da riportare
                int total_sales = 0;
                for(int s : servers[i].sales_db) total_sales += s;

                if (dist(urng) < a && total_sales > 0) 
                {
                    servers[i].update_timer = 10; // Bloccato per 10 sec [cite: 184]
                    // Invia le vendite accumulate al DB
                    server_update_fifo.push_back(servers[i].sales_db);
                    // NOTA: il sales_db si resetta SOLO quando l'aggiornamento FINISCE
                }
            }
        }
        
        // --- 4. DB Centrale processa le code (un item per coda per tick) ---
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
                    oversell_count += static_cast<long long>(std::abs(central_db[i]));
                    central_db[i] = 0; // Saturazione a 0
                }
            }
        }
    }
    return oversell_count;
}

// --- Programma Principale (Simulazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";
    const int NUM_SIMULATIONS = 1000;

    // 1. Lettura parametri
    std::ifstream params("parameters.txt");
    int H, n, k;
    real_t a;
    params >> H >> n >> k >> a;
    
    std::vector<real_t> p_probs(k + 1);
    params >> p_probs[0]; 
    for(int i = 1; i <= k; ++i) params >> p_probs[i];
    
    std::vector<real_t> f_probs(k + 1);
    params >> f_probs[0];
    for(int i = 1; i <= k; ++i) params >> f_probs[i];
    
    params.close();

    // 2. Esecuzione della Simulazione Monte Carlo
    long long total_oversells = 0;
    urng_t urng(std::random_device{}());
    std::uniform_real_distribution<real_t> dist(0.0, 1.0);

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        total_oversells += run_single_simulation(H, n, k, a, p_probs, f_probs, urng, dist);
    }

    // 3. Calcolo dei risultati finali
    long long S = total_oversells;
    real_t R = (n > 0 && H > 0) ? (static_cast<real_t>(S) / (static_cast<real_t>(n) * H)) : 0.0;

    // 4. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    results << "S " << S << std::endl;
    results << "R " << std::fixed << std::setprecision(2) << R << std::endl;
    results.close();

    return 0;
}