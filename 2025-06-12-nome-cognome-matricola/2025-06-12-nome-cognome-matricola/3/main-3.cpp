#include <iostream>
#include <random>
#include <vector>
#include <cstdio>

using namespace std;

// =================================================================
// 👤 Classe Customer
// =================================================================
class Customer {
public:
    Customer(int N, double A, double B, default_random_engine& engine)
        : N_(N), 
          RandomEngine_(engine), 
          wait_time_dist_(A, B), 
          product_dist_(1, N) 
    {
        // Inizializza il timer per la prossima richiesta (a 0 per la prima richiesta)
        time_until_next_request_ = 0.0;
    }

    // Funzione chiamata ad ogni time step T
    // Restituisce l'output del cliente (0 o ID prodotto)
    int next_step(double T) {
        
        // Sottrae il tempo trascorso (T) dal timer
        time_until_next_request_ -= T;

        if (time_until_next_request_ <= 0) {
            // Timer scaduto: fai una nuova richiesta
            return make_request();
        } else {
            // Timer non ancora scaduto: attendi (output 0)
            return 0;
        }
    }

    // Funzione per gestire la richiesta iniziale al tempo t=0
    int first_request() {
        return make_request();
    }

private:
    // Effettua una richiesta e reimposta il timer
    int make_request() {
        // Sceglie un tempo di attesa casuale (es. 1.7 secondi) dall'intervallo [A, B]
        time_until_next_request_ = wait_time_dist_(RandomEngine_);
        
        // Sceglie un prodotto casuale da 1 a N
        return product_dist_(RandomEngine_);
    }

    int N_; // Numero di prodotti
    double time_until_next_request_;
    
    default_random_engine& RandomEngine_;
    uniform_real_distribution<double> wait_time_dist_; // Per [A, B]
    uniform_int_distribution<int> product_dist_; // Per [1, N]
};


// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
void read_parameters(double& H, int& N, double& A, double& B, double& T) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[10];

    fscanf(fptr, "%s %lf", label, &H); // Orizzonte [cite: 272]
    fscanf(fptr, "%s %d", label, &N); // Prodotti [cite: 274]
    fscanf(fptr, "%s %lf", label, &A); // Min A [cite: 276]
    fscanf(fptr, "%s %lf", label, &B); // Max B [cite: 277]
    fscanf(fptr, "%s %lf", label, &T); // Time step [cite: 278]
    
    fclose(fptr);
}

int main() {
    // Inizializzazione del motore casuale
    random_device myRandomDevice;
    unsigned int myseed = myRandomDevice();
    default_random_engine myRandomEngine(myseed);

    // Variabili per i parametri
    double H, A, B, T;
    int N;

    read_parameters(H, N, A, B, T);

    // Creazione del Cliente
    Customer customer(N, A, B, myRandomEngine);

    // Apertura del file di output
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Stampa dell'intestazione [cite: 291]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 

    double current_time = 0.0;
    
    // Gestione tempo t=0 (come da esempio output) [cite: 295, 300]
    int output = customer.first_request();
    fprintf(fp_results, "%.1lf %d\n", 0.0, output);

    // Ciclo di simulazione
    while (current_time < H) {
        current_time += T; // Il tempo avanza del time step T

        if (current_time > H) break; 
        
        // Chiedi al cliente il suo output per questo time step
        output = customer.next_step(T);

        // Stampa l'output (formato: t i) [cite: 294]
        fprintf(fp_results, "%.1lf %d\n", current_time, output);
    }

    // Pulizia
    fclose(fp_results);

    return 0;
}