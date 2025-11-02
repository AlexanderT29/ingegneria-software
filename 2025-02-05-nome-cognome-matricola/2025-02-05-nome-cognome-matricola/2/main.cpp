#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm> // Per std::min e std::max

// Includiamo i componenti della libreria
#include "system.hpp"
#include "observer.hpp"
#include "math.hpp" // Per la classe Data
#include "mocc.hpp" // Per real_t e urng_t

// --- Strutture Dati e Classe Drone (dall'Esercizio 1) ---

struct Position {
    real_t x, y;
};

struct Area {
    real_t x1, x2, y1, y2;
};

// Contiene solo la posizione del punto monitorato
struct MonitoredPoint {
    Position pos;
};

class Drone : public SystemObserver {
private:
    Position pos_;
    Area bounds_;
    urng_t& urng_;
    std::uniform_real_distribution<real_t> vel_dist_;

public:
    Drone(Area bounds, urng_t& urng)
        : bounds_(bounds), urng_(urng), vel_dist_(-0.5, 0.5) {
        std::uniform_real_distribution<real_t> x_dist(bounds.x1, bounds.x2);
        std::uniform_real_distribution<real_t> y_dist(bounds.y1, bounds.y2);
        pos_ = {x_dist(urng_), y_dist(urng_)};
    }

    void update() override {
        real_t vx = vel_dist_(urng_);
        real_t vy = vel_dist_(urng_);
        pos_.x = std::min(bounds_.x2, std::max(bounds_.x1, pos_.x + vx));
        pos_.y = std::min(bounds_.y2, std::max(bounds_.y1, pos_.y + vy));
    }

    Position getPosition() const {
        return pos_;
    }
};

// --- Funzione per una singola simulazione ---
// Esegue una simulazione completa per H secondi e restituisce i valori medi
// di copertura per ogni punto monitorato.
std::vector<real_t> run_single_simulation(
    int H, int N, Area bounds,
    const std::vector<MonitoredPoint>& monitors,
    urng_t& urng)
{
    System system_clock;
    std::vector<Drone*> drones;
    // Vettore per memorizzare i dati di copertura per questa singola run
    std::vector<Data> coverage_data(monitors.size());

    // Crea i droni e li collega al clock
    for (int i = 0; i < N; ++i) {
        drones.push_back(new Drone(bounds, urng));
        system_clock.addObserver(drones.back());
    }

    // Esegue la simulazione per H passi
    for (int t = 0; t < H; ++t) {
        // Per ogni punto monitorato
        for (size_t i = 0; i < monitors.size(); ++i) {
            const auto& monitor = monitors[i];
            Area q_area = {
                monitor.pos.x - 1.0, monitor.pos.x + 1.0,
                monitor.pos.y - 1.0, monitor.pos.y + 1.0
            };

            int count = 0;
            // Contiamo quanti droni sono nell'area Q
            for (const auto& drone : drones) {
                Position d_pos = drone->getPosition();
                if (d_pos.x >= q_area.x1 && d_pos.x <= q_area.x2 &&
                    d_pos.y >= q_area.y1 && d_pos.y <= q_area.y2) {
                    count++;
                }
            }
            // Inseriamo il conteggio nella classe Data
            coverage_data[i].insertDataPoint(count);
        }
        // Fai muovere tutti i droni
        system_clock.next();
    }

    // Raccoglie i risultati (le medie)
    std::vector<real_t> results;
    for (const auto& data : coverage_data) {
        results.push_back(data.mean());
    }

    // Pulizia
    for (auto drone : drones) {
        delete drone;
    }

    return results;
}

// --- Programma Principale (Simulazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";

    // 1. Lettura parametri
    std::ifstream params("parameters.txt");
    real_t C;
    int H, N, M;
    Area bounds;
    char dummy;

    params >> dummy >> C; // [cite: 61]
    params >> dummy >> H;
    params >> dummy >> N;
    params >> bounds.x1 >> bounds.x2 >> bounds.y1 >> bounds.y2;
    params >> dummy >> M;

    std::vector<MonitoredPoint> monitors(M);
    for (int i = 0; i < M; ++i) {
        params >> monitors[i].pos.x >> monitors[i].pos.y;
    }
    params.close();

    // 2. Esecuzione della Simulazione Monte Carlo
    const int NUM_SIMULATIONS = 1000; // 
    int successful_runs = 0;
    urng_t master_urng(std::random_device{}());

    for (int i = 0; i < NUM_SIMULATIONS; ++i) {
        // Esegue una simulazione completa
        std::vector<real_t> coverages = run_single_simulation(
            H, N, bounds, monitors, master_urng
        );

        // Controlla la condizione: c(x,y,H) >= C per OGNI punto [cite: 58]
        bool all_met_threshold = true;
        for (real_t coverage : coverages) {
            if (coverage < C) {
                all_met_threshold = false;
                break;
            }
        }

        if (all_met_threshold) {
            successful_runs++;
        }
    }

    // 3. Calcolo della probabilità finale
    real_t probability = (real_t)successful_runs / NUM_SIMULATIONS;

    // 4. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    // Formattiamo come da esempio (es. 0.75) [cite: 68]
    results << "P " << std::fixed << std::setprecision(2) << probability << std::endl;
    results.close();

    return 0;
}