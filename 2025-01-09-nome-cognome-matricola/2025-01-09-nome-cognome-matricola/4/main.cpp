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

// --- 1. Definiamo la struttura del messaggio ---
// Un messaggio contiene l'ID del mittente e il timestamp di creazione
struct Message {
    int customer_id;
    real_t timestamp;
};

// --- 2. Classe Customer (aggiornata dall'esercizio 3) ---
// Ora il Customer invia un oggetto 'Message' invece di un semplice 'real_t'
class Customer : public SystemObserver, public Notifier<Message> {
private:
    int id_; // ID univoco del customer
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
            // Crea e invia un messaggio completo
            Message msg = {id_, global_simulation_time_};
            notify(msg);
            
            time_since_last_request_ = 0;
            generateNextWaitTime();
        }
    }
};

// --- 3. Classe Dispatcher (il cuore dell'esercizio) ---
// È un osservatore di due cose:
// 1. Dei messaggi dei Customer (Observer<Message>)
// 2. Del clock di sistema (SystemObserver), per sapere quando processare il buffer
// È anche un Notifier per inviare il flusso unificato di messaggi al Monitor
class Dispatcher : public SystemObserver, public Observer<Message>, public Notifier<Message> {
private:
    std::vector<int> per_channel_counts_;
    std::vector<Message> message_buffer_;

public:
    Dispatcher(int num_customers) : per_channel_counts_(num_customers, 0) {}

    // Metodo chiamato dai Customer quando inviano un messaggio
    void update(Message msg) override {
        per_channel_counts_[msg.customer_id]++;
        message_buffer_.push_back(msg);
    }

    // Metodo chiamato dal System ad ogni tick
    // Usato per processare i messaggi raccolti in quel tick e inviarli in ordine
    void update() override {
        // Ordina i messaggi raccolti in questo time step per timestamp
        std::sort(message_buffer_.begin(), message_buffer_.end(), 
            [](const Message& a, const Message& b) {
                return a.timestamp < b.timestamp;
            });
        
        // Invia i messaggi ordinati al Monitor
        for (const auto& msg : message_buffer_) {
            notify(msg);
        }

        // Svuota il buffer per il prossimo time step
        message_buffer_.clear();
    }

    int getChannelCount(int channel_id) const {
        return per_channel_counts_[channel_id];
    }
};

// --- 4. Classe Monitor (semplificata) ---
// Osserva il Dispatcher e conta il numero totale di messaggi
class Monitor : public Observer<Message> {
private:
    int total_message_count_ = 0;

public:
    void update(Message msg) override {
        total_message_count_++;
    }

    int getTotalCount() const {
        return total_message_count_;
    }
};


// --- Programma Principale ---
int main() {
    std::string root_dir_name = "2025-01-09-Alexander-Tesoro-1696034";

    // 1. Lettura dei parametri
    std::ifstream params_file("parameters.txt");
    int N;
    real_t avg_T, stddev_T;
    std::string key;
    params_file >> key >> N;
    params_file >> key >> avg_T;
    params_file >> key >> stddev_T;
    params_file.close();

    // 2. Creazione dei componenti
    System system_clock;
    Dispatcher dispatcher(N);
    Monitor monitor;
    std::vector<Customer*> customers;
    for (int i = 0; i < N; ++i) {
        customers.push_back(new Customer(i, avg_T, stddev_T));
    }

    // 3. Connessione dei componenti ("cablaggio")
    system_clock.addObserver(&dispatcher); // Il clock guida il dispatcher per il flush del buffer
    dispatcher.addObserver(&monitor);      // Il dispatcher notifica il monitor

    for (int i = 0; i < N; ++i) {
        system_clock.addObserver(customers[i]);   // Il clock guida ogni customer
        customers[i]->addObserver(&dispatcher); // Ogni customer notifica il dispatcher
    }

    // 4. Esecuzione della simulazione
    const int SIMULATION_STEPS = 1000000;
    for (int i = 0; i < SIMULATION_STEPS; ++i) {
        system_clock.next();
    }

    // 5. Scrittura dei risultati
    std::ofstream results_file("results.txt");
    results_file << root_dir_name << std::endl;
    for (int i = 0; i < N; ++i) {
        results_file << (i + 1) << " " << dispatcher.getChannelCount(i) << std::endl;
    }
    results_file << "M1 " << monitor.getTotalCount() << std::endl;
    results_file.close();

    // 6. Pulizia della memoria
    for (auto customer : customers) {
        delete customer;
    }

    return 0;
}