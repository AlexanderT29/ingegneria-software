#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <cmath>     // Per sqrt e pow
#include <algorithm> // Per std::min e std::max
#include <set>       // Per gestire la rimozione

// Includiamo i componenti della libreria
#include "system.hpp"   // Per System e SystemObserver
#include "observer.hpp"
#include "mocc.hpp"     // Per real_t e urng_t

// --- Strutture Dati Utili ---

struct Position3D {
    real_t x, y, z;
};

// Definisce un'area 3D
struct Area3D {
    real_t x1, x2, y1, y2, z1, z2;
};

// --- Classe Drone ---
// Un drone è un osservatore del sistema.
// Si muove ad ogni tick del clock.
class Drone : public SystemObserver {
private:
    int id_;
    Position3D pos_;
    Area3D bounds_;
    urng_t& urng_; // Generatore casuale (condiviso)
    std::uniform_real_distribution<real_t> vel_dist_;
    bool is_operational_;

public:
    Drone(int id, Area3D bounds, real_t a, urng_t& urng)
        : id_(id), bounds_(bounds), urng_(urng), 
          vel_dist_(-a, a), is_operational_(true) {
        
        // Inizializza la posizione iniziale casuale [cite: 213]
        std::uniform_real_distribution<real_t> x_dist(bounds.x1, bounds.x2);
        std::uniform_real_distribution<real_t> y_dist(bounds.y1, bounds.y2);
        std::uniform_real_distribution<real_t> z_dist(bounds.z1, bounds.z2);
        pos_ = {x_dist(urng_), y_dist(urng_), z_dist(urng_)};
    }

    // Metodo chiamato da system_clock.next()
    void update() override {
        // Un drone non operativo non si muove più [cite: 243-244]
        if (!is_operational_) {
            return;
        }

        // 1. Sceglie velocità casuali [cite: 209]
        real_t vx = vel_dist_(urng_);
        real_t vy = vel_dist_(urng_);
        real_t vz = vel_dist_(urng_);

        // 2. Calcola la nuova posizione (T=1) e la blocca nei confini [cite: 211-212]
        pos_.x = std::min(bounds_.x2, std::max(bounds_.x1, pos_.x + vx));
        pos_.y = std::min(bounds_.y2, std::max(bounds_.y1, pos_.y + vy));
        pos_.z = std::min(bounds_.z2, std::max(bounds_.z1, pos_.z + vz));
    }

    // --- Metodi helper ---
    Position3D getPosition() const { return pos_; }
    bool isOperational() const { return is_operational_; }
    void setNonOperational() { is_operational_ = false; }
    int getID() const { return id_; }
};

// Funzione helper per calcolare la distanza Euclidea 3D
real_t calculateDistance(Position3D p1, Position3D p2) {
    return std::sqrt(
        std::pow(p1.x - p2.x, 2) +
        std::pow(p1.y - p2.y, 2) +
        std::pow(p1.z - p2.z, 2)
    );
}

// --- Programma Principale ---
int main() {
    std::string root_dir_name = "2025-02-05-Alexander-Tesoro-1696034";

    // 1. Lettura parametri [cite: 215-232]
    std::ifstream params("parameters.txt");
    int H, N;
    real_t a, R;
    Area3D bounds;
    char dummy;

    params >> dummy >> H;    // Orizzonte di simulazione [cite: 218]
    params >> dummy >> N;    // Numero di droni [cite: 221]
    params >> dummy >> a;    // Parametro velocità 'a' [cite: 224]
    params >> dummy >> R;    // Distanza di collisione 'R' [cite: 227]
    params >> bounds.x1 >> bounds.x2 >> bounds.y1 >> bounds.y2 >> bounds.z1 >> bounds.z2; // Area A [cite: 231]
    params.close();

    // 2. Setup della Simulazione
    System system_clock;
    urng_t urng(std::random_device{}());
    std::vector<Drone*> drones;

    for (int i = 0; i < N; ++i) {
        drones.push_back(new Drone(i, bounds, a, urng));
        system_clock.addObserver(drones.back());
    }

    // 3. Esecuzione della Simulazione
    for (int t = 0; t < H; ++t) {
        // 3.a. Fai muovere tutti i droni
        system_clock.next();

        // 3.b. Controlla le collisioni
        std::set<int> drones_to_remove; // Usiamo un set per evitare duplicati

        // Iteriamo su tutte le coppie uniche (i < j)
        for (int i = 0; i < N; ++i) {
            if (!drones[i]->isOperational()) continue;

            for (int j = i + 1; j < N; ++j) {
                if (!drones[j]->isOperational()) continue;

                real_t dist = calculateDistance(drones[i]->getPosition(), drones[j]->getPosition());
                
                // Se la distanza è minore o uguale a R, entrambi diventano non operativi [cite: 243]
                if (dist <= R) {
                    drones_to_remove.insert(drones[i]->getID());
                    drones_to_remove.insert(drones[j]->getID());
                }
            }
        }

        // 3.c. Rimuovi i droni in collisione dalla simulazione
        for (int id : drones_to_remove) {
            drones[id]->setNonOperational();
        }
    }

    // 4. Calcolo dei risultati finali
    int Q_H = 0; // Numero di droni operativi alla fine [cite: 245]
    for (const auto& drone : drones) {
        if (drone->isOperational()) {
            Q_H++;
        }
    }
    
    // Frazione di droni operativi [cite: 258]
    real_t P = (N > 0) ? static_cast<real_t>(Q_H) / N : 0.0; 

    // 5. Scrittura dei risultati
    std::ofstream results("results.txt");
    results << root_dir_name << std::endl; // Prima riga [cite: 248]
    results << "Q " << Q_H << std::endl;      // Droni operativi [cite: 251-252]
    results << "N " << N << std::endl;        // Droni iniziali [cite: 254-255]
    // Formattiamo P con 2 decimali, come nell'esempio [cite: 263]
    results << "P " << std::fixed << std::setprecision(2) << P << std::endl; 
    results.close();

    // 6. Pulizia
    for (auto drone : drones) {
        delete drone;
    }

    return 0;
}