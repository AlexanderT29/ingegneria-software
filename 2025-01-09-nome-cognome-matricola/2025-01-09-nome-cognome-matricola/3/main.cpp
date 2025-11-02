#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>

// Includiamo i componenti della libreria
#include "system.hpp"
#include "observer.hpp"
#include "notifier.hpp"
#include "math.hpp"
#include "mocc.hpp"

// --- Componente 1: Il Customer (CON LA CORREZIONE) ---
class Customer : public SystemObserver, public Notifier<real_t> {
private:
    // ---- MODIFICHE QUI ----
    real_t global_simulation_time_ = 0; // 1. NUOVO: Un contatore per il tempo globale che non si resetta mai.
    real_t time_since_last_request_ = 0; // (Era 'current_time_') Contatore interno che si resetta.
    // ---------------------

    real_t time_to_wait_;
    
    urng_t urng_;
    std::normal_distribution<real_t> distribution_;

    void generateNextWaitTime() {
        time_to_wait_ = distribution_(urng_);
        if (time_to_wait_ <= 0) {
            time_to_wait_ = 1;
        }
    }

public:
    Customer(real_t avg, real_t stddev)
        : urng_(std::random_device{}()), distribution_(avg, stddev) {
        generateNextWaitTime();
    }

    // Questo metodo viene chiamato ad ogni "tick" del System
    void update() override {
        // ---- MODIFICHE QUI ----
        global_simulation_time_++; // 2. Incrementiamo SEMPRE il tempo globale.
        time_since_last_request_++; // Incrementiamo il contatore dell'attesa.
        // ---------------------

        if (time_since_last_request_ >= time_to_wait_) {
            // ---- MODIFICA CRUCIALE ----
            // 3. Notifichiamo il TEMPO GLOBALE, non il contatore interno.
            notify(global_simulation_time_);
            // -------------------------
            
            // Riavvia il ciclo di attesa
            time_since_last_request_ = 0;
            generateNextWaitTime();
        }
    }
};

// --- Componente 2: Il Monitor (NESSUNA MODIFICA NECESSARIA) ---
// Questa classe funziona già correttamente, a patto di ricevere il tempo giusto.
class Monitor : public Observer<real_t> {
private:
    Data time_interval_data_;
    real_t last_request_time_ = 0;
    bool is_first_request_ = true;

public:
    void update(real_t request_time) override {
        if (is_first_request_) {
            is_first_request_ = false;
        } else {
            real_t interval = request_time - last_request_time_;
            time_interval_data_.insertDataPoint(interval);
        }
        last_request_time_ = request_time;
    }

    real_t getAvg() const {
        return time_interval_data_.mean();
    }

    real_t getStdDev() const {
        return time_interval_data_.stddev();
    }
};


// --- Programma Principale (NESSUNA MODIFICA NECESSARIA) ---
int main() {
    std::string root_dir_name = "2025-01-09-Alexander-Tesoro-1696034";

    std::ifstream params_file("parameters.txt");
    real_t avg_T, stddev_T;
    std::string line, key;
    params_file >> key >> avg_T;
    params_file >> key >> stddev_T;
    params_file.close();

    System system_clock;
    Customer customer(avg_T, stddev_T);
    Monitor monitor;

    system_clock.addObserver(&customer);
    customer.addObserver(&monitor);

    const int SIMULATION_STEPS = 1000000;
    for (int i = 0; i < SIMULATION_STEPS; ++i) {
        system_clock.next();
    }

    std::ofstream results_file("results.txt");
    results_file << root_dir_name << std::endl;
    results_file << "Avg " << std::fixed << std::setprecision(0) << monitor.getAvg() << std::endl;
    results_file << "StdDev " << std::fixed << std::setprecision(0) << monitor.getStdDev() << std::endl;
    results_file.close();

    return 0;
}