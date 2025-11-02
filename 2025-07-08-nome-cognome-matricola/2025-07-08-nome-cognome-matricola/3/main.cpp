#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <cstdio>
#include <cmath>
#include <numeric> // Per std::accumulate
#include <map>     // Per il DB del server

// Include dalla libreria fornita
#include "system.hpp"
#include "time.hpp"     // Contiene Stopwatch (e Timer)
#include "observer.hpp"
#include "notifier.hpp"
#include "mocc.hpp" // Per real_t

using namespace std;

// --- Costanti per i parametri mancanti nel PDF ---
// L'utente ha specificato K=10 e Q=10
const int K_INIT_STOCK = 10;
const int Q_RESTOCK_AMOUNT = 10;
// ---

// Parametri globali letti da file
double H, T, A, B, p_prob, F, G;
int M, N, S;

// =================================================================
// 🖥️ Classe Server
// =================================================================
// Eredita da Observer<StopwatchElapsedTime>
class Server : public Observer<StopwatchElapsedTime>, public Notifier<int> {
private:
    map<int, int> db; 
    queue<int> request_queue;
    
    double busy_until;
    double current_time; // Questo ora si aggiornerà correttamente
    int pending_response; 
    
    default_random_engine& engine;
    uniform_real_distribution<double> restock_dist;
    
    double p_param, F_param, G_param;
    int N_param;

public:
    Server(int N, double p, double F, double G, default_random_engine& engine)
        : busy_until(0.0), current_time(0.0), pending_response(0),
          engine(engine), restock_dist(0.0, 1.0),
          p_param(p), F_param(F), G_param(G), N_param(N)
    {
        // Inizializza DB con valori casuali [0, K]
        uniform_int_distribution<int> stock_dist(0, K_INIT_STOCK);
        for (int i = 1; i <= N_param; ++i) {
            db[i] = stock_dist(engine);
        }
    }
    
    // Metodo per ricevere una richiesta dal cliente
    void receive_request(int product_id) {
        request_queue.push(product_id);
    }

    // Riceve StopwatchElapsedTime (che è un real_t, cioè double)
    void update(StopwatchElapsedTime new_time) override {
        current_time = new_time; // Es. 1.0, 2.0, 3.0...

        // 1. Se siamo occupati, non facciamo nulla
        if (current_time < busy_until) {
            return;
        }

        // 2. Se abbiamo finito un task, inviamo la notifica
        if (pending_response != 0) {
            Notifier<int>::notify(pending_response);
            pending_response = 0;
        }
        
        // 3. Se siamo liberi e la coda è vuota, non facciamo nulla
        if (request_queue.empty()) {
            return;
        }

        // 4. Se siamo liberi e c'è una richiesta, la processiamo
        int j = request_queue.front();
        request_queue.pop();
        
        if (db[j] > 0) {
            // Successo
            db[j]--; 
            pending_response = j; 
            busy_until = current_time + F_param; // Es. 3.0 + 2.0 = 5.0
        } else {
            // Fallimento
            pending_response = -j;
            
            if (restock_dist(engine) <= p_param) {
                db[j] += Q_RESTOCK_AMOUNT;
                busy_until = current_time + G_param; // Es. 3.0 + 5.0 = 8.0
            } else {
                busy_until = current_time + F_param;
            }
        }
    }
};

// =================================================================
// 👤 Classe Customer
// =================================================================
// Eredita da Observer<StopwatchElapsedTime>
class Customer : public Observer<StopwatchElapsedTime>, public Observer<int> {
private:
    double time_until_request;
    long long missed_sales_count;

    vector<Server*>& servers;
    int S_param, N_param;
    
    default_random_engine& engine;
    uniform_real_distribution<double> wait_dist;
    uniform_int_distribution<int> server_dist;
    uniform_int_distribution<int> product_dist;

public:
    Customer(double A, double B, int S, int N, vector<Server*>& servers, default_random_engine& engine)
        : missed_sales_count(0), servers(servers), S_param(S), N_param(N),
          engine(engine), 
          wait_dist(A, B),       
          server_dist(0, S - 1), // Indici 0..S-1
          product_dist(1, N)   // Prodotti 1..N
    {
        time_until_request = 0.0;
    }

    // Metodo chiamato dallo Stopwatch ad ogni T secondi
    void update(StopwatchElapsedTime) override {
        time_until_request -= T; // T globale
        
        if (time_until_request <= 0) {
            time_until_request = wait_dist(engine); // Reimposta timer
            
            int s_index = server_dist(engine); 
            int i_product = product_dist(engine);
            
            servers[s_index]->receive_request(i_product);
        }
    }

    // Metodo chiamato dalle notifiche dei Server
    void update(int response) override {
        if (response < 0) {
            // È un messaggio -j, mancata vendita
            missed_sales_count++;
        }
    }

    long long get_missed_sales() const {
        return missed_sales_count;
    }
};

// =================================================================
// ⚙️ Funzione Lettura Parametri
// =================================================================
void read_parameters() {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[20];

    fscanf(fptr, "%s %lf", label, &H); 
    fscanf(fptr, "%s %lf", label, &T); 
    fscanf(fptr, "%s %d", label, &M);  
    fscanf(fptr, "%s %d", label, &N);  
    fscanf(fptr, "%s %lf", label, &A); 
    fscanf(fptr, "%s %lf", label, &B); 
    fscanf(fptr, "%s %lf", label, &p_prob); 
    fscanf(fptr, "%s %d", label, &S);  
    fscanf(fptr, "%s %lf", label, &F); 
    fscanf(fptr, "%s %lf", label, &G); 
    
    fclose(fptr);
}

// =================================================================
// ධ Funzione Simulazione Singola
// =================================================================
double run_single_simulation(default_random_engine& engine) {
    
    System system;
    // FIX: Usa Stopwatch con il time step T
    Stopwatch stopwatch(T);
    system.addObserver(&stopwatch);

    // Crea i Server
    vector<Server*> servers;
    for (int i = 0; i < S; ++i) {
        servers.push_back(new Server(N, p_prob, F, G, engine));
    }
    
    // Crea il Customer
    Customer customer(A, B, S, N, servers, engine);
    
    // Connetti gli osservatori
    stopwatch.addObserver(&customer); // Stopwatch notifica il cliente
    for (Server* s : servers) {
        stopwatch.addObserver(s); // Stopwatch notifica i server
        s->addObserver(&customer);    // I server notificano il cliente
    }

    // Ciclo di simulazione
    double current_time = 0.0;
    while (current_time < H) {
        system.next(); // Avanza la simulazione di T
        current_time += T;
    }

    // Raccolta risultati
    long long total_missed_sales = customer.get_missed_sales();
    
    // Pulizia
    for (Server* s : servers) {
        delete s;
    }

    // Calcola il rate
    if (H > 0) {
        return (double)total_missed_sales / H;
    } else {
        return 0.0;
    }
}

// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
int main() {
    read_parameters();

    random_device rd;
    vector<double> results;

    // Ciclo Monte Carlo
    for (int i = 0; i < M; ++i) {
        default_random_engine sim_engine(rd());
        results.push_back(run_single_simulation(sim_engine));
    }

    // Calcola la media (valore atteso)
    double sum = accumulate(results.begin(), results.end(), 0.0);
    double expected_rate = (M > 0) ? sum / M : 0.0; 

    // Scrittura file di output
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Intestazione con il tuo nome
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n");
    // Formato di output
    fprintf(fp_results, "V %lf\n", expected_rate);
    
    fclose(fp_results);

    return 0;
}