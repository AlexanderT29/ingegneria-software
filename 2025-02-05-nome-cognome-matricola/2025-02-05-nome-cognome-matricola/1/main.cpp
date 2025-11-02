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

// --- Strutture Dati Utili ---

struct Position {
    real_t x, y;
};

// Definisce un'area rettangolare
struct Area {
    real_t x1, x2, y1, y2;
};

// Contiene la posizione di un punto monitorato e l'oggetto
// per calcolare la media della copertura
struct MonitoredPoint {
    Position pos;
    Data data; //
};

// --- Classe Drone ---
// Un drone è un osservatore del sistema.
// Si muove ad ogni tick del clock.
class Drone : public SystemObserver {
private:
    Position pos_;
    Area bounds_; // I confini dell'area A in cui muoversi
    urng_t& urng_; // Generatore casuale (condiviso)
    std::uniform_real_distribution<real_t> vel_dist_;

public:
    Drone(Area bounds, urng_t& urng)
        : bounds_(bounds), urng_(urng), vel_dist_(-0.5, 0.5) {
        // Inizializza la posizione iniziale casuale 
        std::uniform_real_distribution<real_t> x_dist(bounds.x1, bounds.x2);
        std::uniform_real_distribution<real_t> y_dist(bounds.y1, bounds.y2);
        pos_ = {x_dist(urng_), y_dist(urng_)};
    }

    // Metodo chiamato da system_clock.next()
    void update() override {
        // 1. Sceglie velocità casuali 
        real_t vx = vel_dist_(urng_);
        real_t vy = vel_dist_(urng_);

        // 2. Calcola la nuova posizione (T=1) e la blocca nei confini [cite: 96]
        pos_.x = std::min(bounds_.x2, std::max(bounds_.x1, pos_.x + vx));
        pos_.y = std::min(bounds_.y2, std::max(bounds_.y1, pos_.y + vy));
    }

    Position getPosition() const {
        return pos_;
    }
};

// --- Programma Principale ---
int main() {
    // Usiamo la data dell'esame del PDF [cite: 75]
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";

    // 1. Lettura parametri
    std::ifstream params("parameters.txt");
    int H, N, M;
    Area bounds;
    char dummy;

    params >> dummy >> H; 
    params >> dummy >> N; 
    params >> bounds.x1 >> bounds.x2 >> bounds.y1 >> bounds.y2; 
    params >> dummy >> M; 

    std::vector<MonitoredPoint> monitors(M);
    for (int i = 0; i < M; ++i) {
        params >> monitors[i].pos.x >> monitors[i].pos.y; 
    }
    params.close();

    // 2. Setup della Simulazione
    System system_clock;
    urng_t urng(std::random_device{}());
    std::vector<Drone*> drones;

    for (int i = 0; i < N; ++i) {
        drones.push_back(new Drone(bounds, urng));
        system_clock.addObserver(drones.back());
    }

    // 3. Esecuzione della Simulazione
    for (int t = 0; t < H; ++t) {
        // Per ogni punto monitorato
        for (auto& monitor : monitors) {
            // Definiamo l'area Q(x,y) = [x-1, x+1] x [y-1, y+1]
            Area q_area = {
                monitor.pos.x - 1.0, monitor.pos.x + 1.0,
                monitor.pos.y - 1.0, monitor.pos.y + 1.0
            };

            int count = 0;
            // Contiamo quanti droni sono in quest'area (q(x,y,t)) 
            for (const auto& drone : drones) {
                Position d_pos = drone->getPosition();
                if (d_pos.x >= q_area.x1 && d_pos.x <= q_area.x2 &&
                    d_pos.y >= q_area.y1 && d_pos.y <= q_area.y2) {
                    count++;
                }
            }
            
            // Inseriamo il conteggio per calcolare la media 
            monitor.data.insertDataPoint(count);
        }

        // Fai muovere tutti i droni al passo t+1
        system_clock.next();
    }

    // 4. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl; 
    results << std::fixed << std::setprecision(2); 

    for (const auto& monitor : monitors) {
        results << monitor.pos.x << " " << monitor.pos.y << " "
                << monitor.data.mean() << std::endl; 
    }
    results.close();

    // 5. Pulizia
    for (auto drone : drones) {
        delete drone;
    }

    return 0;
}