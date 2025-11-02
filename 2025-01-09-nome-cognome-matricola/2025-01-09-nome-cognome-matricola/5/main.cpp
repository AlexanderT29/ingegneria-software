#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm> // Per std::sort

// Includiamo i componenti della libreria
#include "system.hpp"
#include "observer.hpp"
#include "notifier.hpp"
#include "math.hpp"
#include "mocc.hpp"

// --- 1. Struttura del messaggio (INVARIATA) ---
struct Message {
    int customer_id;
    real_t timestamp;
};

// --- 2. Classe Customer (INVARIATA DALL'ESERCIZIO 4) ---
class Customer : public SystemObserver, public Notifier<Message> {
private:
    int id_;
    real_t global_simulation_time_ = 0;
    real_t time_since_last_request_ = 0;
    real_t time_to_wait_;
    
    urng_t urng_;
    std::normal_distribution<real_t> distribution_;

    void generateNextWaitTime() {
        time_to_wait_ = distribution_(urng_);
        if (time_to_wait_ <= 0) time_to_wait_ = 1;
    }

public:
    Customer(int id, real_t avg, real_t stddev)
        : id_(id), urng_(std::random_device{}()), distribution_(avg, stddev) {
        generateNextWaitTime();
    }

    void update() override {
        global_simulation_time_++;
        time_since_last_request_++;

        if (time_since_last_request_ >= time_to_wait_) {
            Message msg = {id_, global_simulation_time_};
            notify(msg);
            time_since_last_request_ = 0;
            generateNextWaitTime();
        }
    }
};

// --- 3. Classe Dispatcher (INVARIATA DALL'ESERCIZIO 4) ---
// La sua logica di ordinamento garantisce già la Order Preservation
class Dispatcher : public SystemObserver, public Observer<Message>, public Notifier<Message> {
private:
    std::vector<int> per_channel_counts_;
    std::vector<Message> message_buffer_;

public:
    Dispatcher(int num_customers) : per_channel_counts_(num_customers, 0) {}

    void update(Message msg) override {
        per_channel_counts_[msg.customer_id]++;
        message_buffer_.push_back(msg);
    }

    void update() override {
        std::sort(message_buffer_.begin(), message_buffer_.end(), 
            [](const Message& a, const Message& b) {
                return a.timestamp < b.timestamp;
            });
        
        for (const auto& msg : message_buffer_) {
            notify(msg);
        }
        message_buffer_.clear();
    }

    int getChannelCount(int channel_id) const {
        return per_channel_counts_[channel_id];
    }
};

// --- 4. Classe Monitor (MODIFICATA PER QUESTO ESERCIZIO) ---
class Monitor : public Observer<Message> {
private:
    real_t last_timestamp_ = -1.0; // Inizializzato a un valore impossibile
    int order_violated_ = 0; 
public:
    void update(Message msg) override {
        // Se la proprietà è già stata violata, non facciamo altri controlli
        if (order_violated_ == 1) {
            return;
        }

        // Controlliamo se il timestamp del nuovo messaggio è minore del precedente
        if (msg.timestamp < last_timestamp_) {
            order_violated_ = 1; 
        }

        // Aggiorniamo l'ultimo timestamp visto
        last_timestamp_ = msg.timestamp;
    }

    // Restituisce il risultato finale della verifica
    int getVerificationResult() const {
        return order_violated_;
    }
};


// --- Programma Principale (leggermente modificato nell'output) ---
int main() {
    std::string root_dir_name = "2025-01-09-Alexander-Tesoro-1696034";

    std::ifstream params_file("parameters.txt");
    int N;
    real_t avg_T, stddev_T;
    std::string key;
    params_file >> key >> N;
    params_file >> key >> avg_T;
    params_file >> key >> stddev_T;
    params_file.close();

    System system_clock;
    Dispatcher dispatcher(N);
    Monitor monitor;
    std::vector<Customer*> customers;
    for (int i = 0; i < N; ++i) {
        customers.push_back(new Customer(i, avg_T, stddev_T));
    }

    system_clock.addObserver(&dispatcher);
    dispatcher.addObserver(&monitor);

    for (int i = 0; i < N; ++i) {
        system_clock.addObserver(customers[i]);
        customers[i]->addObserver(&dispatcher);
    }

    const int SIMULATION_STEPS = 1000000;
    for (int i = 0; i < SIMULATION_STEPS; ++i) {
        system_clock.next();
    }

    std::ofstream results_file("results.txt");
    results_file << root_dir_name << std::endl;
    for (int i = 0; i < N; ++i) {
        results_file << (i + 1) << " " << dispatcher.getChannelCount(i) << std::endl;
    }
    results_file << "M2 " << monitor.getVerificationResult() << std::endl;
    results_file.close();

    for (auto customer : customers) {
        delete customer;
    }

    return 0;
}