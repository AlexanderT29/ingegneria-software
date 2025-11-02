#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <cmath>
#include <algorithm>
#include <set>

// Includiamo i componenti della libreria
#include "system.hpp"
#include "observer.hpp"
#include "mocc.hpp"

// --- Strutture Dati e Classe Drone (dall'Esercizio 1) ---

struct Position3D {
    real_t x, y, z;
};

struct Area3D {
    real_t x1, x2, y1, y2, z1, z2;
};

class Drone : public SystemObserver {
private:
    int id_;
    Position3D pos_;
    Area3D bounds_;
    urng_t& urng_;
    std::uniform_real_distribution<real_t> vel_dist_;
    bool is_operational_;

public:
    // 'a' (parametro velocità) è ora un argomento del costruttore
    Drone(int id, Area3D bounds, real_t a, urng_t& urng)
        : id_(id), bounds_(bounds), urng_(urng), 
          vel_dist_(-a, a), is_operational_(true) { // [cite: 102]
        
        std::uniform_real_distribution<real_t> x_dist(bounds.x1, bounds.x2);
        std::uniform_real_distribution<real_t> y_dist(bounds.y1, bounds.y2);
        std::uniform_real_distribution<real_t> z_dist(bounds.z1, bounds.z2);
        pos_ = {x_dist(urng_), y_dist(urng_), z_dist(urng_)};
    }

    void update() override {
        if (!is_operational_) return;
        real_t vx = vel_dist_(urng_);
        real_t vy = vel_dist_(urng_);
        real_t vz = vel_dist_(urng_);
        pos_.x = std::min(bounds_.x2, std::max(bounds_.x1, pos_.x + vx));
        pos_.y = std::min(bounds_.y2, std::max(bounds_.y1, pos_.y + vy));
        pos_.z = std::min(bounds_.z2, std::max(bounds_.z1, pos_.z + vz));
    }

    Position3D getPosition() const { return pos_; }
    bool isOperational() const { return is_operational_; }
    void setNonOperational() { is_operational_ = false; }
    int getID() const { return id_; }
};

real_t calculateDistance(Position3D p1, Position3D p2) {
    return std::sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2) + pow(p1.z - p2.z, 2));
}

// --- Funzione di Simulazione (dall'Esercizio 1) ---
// Esegue una simulazione completa e restituisce la frazione P di sopravvissuti
real_t run_single_simulation(int H, int N, real_t R, Area3D bounds, real_t a, urng_t& urng) {
    
    System system_clock;
    std::vector<Drone*> drones;

    for (int i = 0; i < N; ++i) {
        // Passiamo il valore 'a' specifico di questa run
        drones.push_back(new Drone(i, bounds, a, urng));
        system_clock.addObserver(drones.back());
    }

    for (int t = 0; t < H; ++t) {
        system_clock.next(); // Muovi i droni

        std::set<int> drones_to_remove;
        for (int i = 0; i < N; ++i) {
            if (!drones[i]->isOperational()) continue;
            for (int j = i + 1; j < N; ++j) {
                if (!drones[j]->isOperational()) continue;
                if (calculateDistance(drones[i]->getPosition(), drones[j]->getPosition()) <= R) {
                    drones_to_remove.insert(drones[i]->getID());
                    drones_to_remove.insert(drones[j]->getID());
                }
            }
        }
        for (int id : drones_to_remove) {
            drones[id]->setNonOperational();
        }
    }

    // Calcola il risultato P
    int Q_H = 0;
    for (const auto& drone : drones) {
        if (drone->isOperational()) {
            Q_H++;
        }
    }
    
    // Pulizia
    for (auto drone : drones) {
        delete drone;
    }
    
    return (N > 0) ? static_cast<real_t>(Q_H) / N : 0.0;
}

// --- Programma Principale (Simulazione Monte Carlo) ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";

    // 1. Lettura parametri (ignoreremo 'a' dal file)
    std::ifstream params("parameters.txt");
    int H, N;
    real_t a_from_file, R; // 'a_from_file' non verrà usato
    Area3D bounds;
    char dummy;

    params >> dummy >> H;
    params >> dummy >> N;
    params >> dummy >> a_from_file; // Leggiamo la riga A ma non la usiamo
    params >> dummy >> R;
    params >> bounds.x1 >> bounds.x2 >> bounds.y1 >> bounds.y2 >> bounds.z1 >> bounds.z2;
    params.close();

    // 2. Setup della Simulazione Monte Carlo [cite: 74-76]
    const int NUM_ITERATIONS = 1000;
    real_t P_best = 0.0;
    real_t a_best = 0.0;

    urng_t master_urng(std::random_device{}());
    // Generatore per 'a' nell'intervallo [0.1, 0.5] 
    std::uniform_real_distribution<real_t> a_dist(0.1, 0.5);

    // 3. Esecuzione del loop [cite: 76]
    for (int i = 0; i < NUM_ITERATIONS; ++i) {
        real_t current_a = a_dist(master_urng); // Scegli a 

        // Esegui la simulazione di collisione
        real_t current_P = run_single_simulation(H, N, R, bounds, current_a, master_urng);

        // Controlla se è il nuovo migliore 
        if (current_P > P_best) {
            P_best = current_P;
            a_best = current_a;
        }
    }

    // 4. Scrittura dei risultati 
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl;
    // Formattiamo come da esempio
    results << "P " << std::fixed << std::setprecision(2) << P_best << std::endl;
    results << "A " << std::fixed << std::setprecision(3) << a_best << std::endl;
    results.close();

    return 0;
}