#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <cstdio>
#include <cmath>
#include <numeric> // Per std::accumulate
#include <tuple>   // Per std::tuple
#include <limits>  // Per std::numeric_limits
#include <string>  // Per i label in fscanf

// Usiamo lo standard namespace per brevità
using namespace std;

// =================================================================
// 👤 Classe Customer (da Esercizio 3 / 4)
// =================================================================
/**
 * @brief Simula un cliente che genera richieste di prodotti a intervalli casuali.
 */
class Customer {
public:
    Customer(int N, double A, double B, default_random_engine& engine)
        : N_(N), 
          RandomEngine_(engine), 
          wait_time_dist_(A, B), 
          product_dist_(1, N) 
    {
        // Inizializza il timer per la prima richiesta (immediata)
        time_until_next_request_ = 0.0;
    }

    /**
     * @brief Aggiorna lo stato del cliente per un timestep T.
     * @return L'ID del prodotto richiesto (1..N) o 0 se nessuna richiesta.
     */
    int update(double T) {
        time_until_next_request_ -= T;
        if (time_until_next_request_ <= 0) {
            // Timer scaduto: genera nuova richiesta e resetta timer
            time_until_next_request_ = wait_time_dist_(RandomEngine_); // Imposta nuova attesa [A, B]
            return product_dist_(RandomEngine_); // Sceglie prodotto casuale 1..N
        } else {
            return 0; // Nessuna richiesta in questo timestep
        }
    }

private:
    int N_; // Numero di prodotti
    double time_until_next_request_;
    
    default_random_engine& RandomEngine_;
    uniform_real_distribution<double> wait_time_dist_; // Per [A, B]
    uniform_int_distribution<int> product_dist_; // Per [1, N]
};

// =================================================================
// 🖥️ Classe Server (da Esercizio 4)
// =================================================================
/**
 * @brief Simula un server che processa richieste per un prodotto.
 */
class Server {
public:
    Server(int id, int num_products, int max_initial_stock, double processing_time, default_random_engine& engine)
        : id_(id), N_(num_products), F_(processing_time), RandomEngine_(engine), 
          stock_dist_(1, max_initial_stock)
    {
        db_.resize(N_ + 1, 0); // Indici da 1 a N
        for (int j = 1; j <= N_; ++j) {
            db_[j] = stock_dist_(RandomEngine_); // Inizializza stock casuale [1, K]
        }
        busy_until_ = 0.0;
        current_product_ = 0;
    }

    /**
     * @brief Tenta di iniziare a processare una richiesta per product_id al tempo current_time.
     * @return true se il server è libero e inizia a processare, false altrimenti.
     */
    bool start_processing(int product_id, double current_time) {
        if (current_time >= busy_until_) {
            busy_until_ = current_time + F_; // Server occupato per F secondi
            current_product_ = product_id;
            return true;
        }
        return false; // Server occupato
    }

    /**
     * @brief Controlla se il server ha finito di processare al tempo current_time.
     * @return Una tupla (server_id, product_id, success_flag). Se (id != -1), il server ha finito.
     */
    tuple<int, int, int> check_completion(double current_time) {
        if (current_product_ > 0 && current_time >= busy_until_) {
            int product_id = current_product_;
            bool success = false;
            if (db_[product_id] > 0) { // Controlla stock
                db_[product_id]--; // Aggiorna DB
                success = true;
            }
            current_product_ = 0; // Server libero
            return make_tuple(id_, product_id, success ? 1 : 0); // Messaggio (i, j, 1) o (i, j, 0)
        }
        return make_tuple(-1, -1, -1); // Non ancora completato
    }
    
    /**
     * @brief Rifornisce il server con 'amount' items del prodotto 'product_id'.
     */
    void restock(int product_id, int amount) {
        if (product_id >= 1 && product_id <= N_) {
            db_[product_id] += amount;
        }
    }

private:
    int id_;
    int N_; // Numero prodotti
    double F_; // Tempo di calcolo
    vector<int> db_; // Database locale
    double busy_until_; // Timestamp fino a cui il server è occupato
    int current_product_; // Prodotto attualmente in elaborazione
    
    default_random_engine& RandomEngine_;
    uniform_int_distribution<int> stock_dist_; // Per inizializzazione stock [1, K]
};

// =================================================================
// 📡 Classe Dispatcher (da Esercizio 4)
// =================================================================
/**
 * @brief Simula il dispatcher che gestisce le code e la logica di restocking.
 */
class Dispatcher {
public:
    Dispatcher(int num_servers, int num_products, double processing_time, double restock_prob_p, 
               vector<Server*>& servers, default_random_engine& engine)
        : S_(num_servers), N_(num_products), D_(processing_time), p_(restock_prob_p), 
          servers_(servers), RandomEngine_(engine), 
          server_dist_(0, num_servers - 1), // Indici server [0, S-1]
          product_dist_(1, num_products)  // Indici prodotto [1, N]
    {
        total_requests_sent_ = 0;
        failed_sales_ = 0;
        busy_until_ = 0.0;
        processing_customer_request_ = false;
        pending_customer_request_ = 0;
        pending_server_response_ = make_tuple(-1,-1,-1);
    }

    /**
     * @brief Riceve una richiesta dal cliente (se product_id > 0).
     */
    void receive_customer_request(int product_id) {
        if (product_id > 0) {
            customer_request_queue_.push(product_id);
        }
    }

    /**
     * @brief Riceve una risposta (completamento task) da un server.
     */
    void receive_server_response(const tuple<int, int, int>& response) {
        server_response_queue_.push(response);
    }

    /**
     * @brief Aggiorna lo stato del dispatcher per un timestep T al tempo current_time.
     */
    void update(double current_time) {
        // 1. Controlla se il dispatcher ha finito un task
        if (current_time >= busy_until_) {
            if (processing_customer_request_ && pending_customer_request_ > 0) {
                // Task completato: Invia richiesta a un server casuale
                int server_index = server_dist_(RandomEngine_); // Scegli server [0, S-1]
                servers_[server_index]->start_processing(pending_customer_request_, current_time);
                total_requests_sent_++; // Incrementa contatore B
                pending_customer_request_ = 0;
                processing_customer_request_ = false;
            } 
            else if (!processing_customer_request_ && get<0>(pending_server_response_) != -1) {
                 // Task completato: Gestisci risposta del server (restocking)
                int server_id = get<0>(pending_server_response_);
                int product_id = get<1>(pending_server_response_);
                int success_flag = get<2>(pending_server_response_);

                if (success_flag == 0) { // Mancata vendita
                    failed_sales_++; // Incrementa contatore A
                    
                    // Logica di restocking basata sulla probabilità p
                    double rand_p = uniform_real_distribution<double>(0.0, 1.0)(RandomEngine_);
                    if (rand_p <= p_) {
                        // Restock stesso server, stesso prodotto
                        servers_[server_id]->restock(product_id, 10);
                    } else {
                        // Restock server casuale, prodotto casuale
                        int rand_server_idx = server_dist_(RandomEngine_);
                        int rand_product_id = product_dist_(RandomEngine_);
                        servers_[rand_server_idx]->restock(rand_product_id, 10);
                    }
                }
                pending_server_response_ = make_tuple(-1,-1,-1);
            }
             busy_until_ = current_time; // Libero ora
        }

        // 2. Se libero, inizia un nuovo task (priorità alle risposte dei server)
        if (current_time >= busy_until_) {
            if (!server_response_queue_.empty()) {
                pending_server_response_ = server_response_queue_.front();
                server_response_queue_.pop();
                busy_until_ = current_time + D_; // Occupa per D secondi
                processing_customer_request_ = false; // Sta processando risposta server
            } else if (!customer_request_queue_.empty()) {
                pending_customer_request_ = customer_request_queue_.front();
                customer_request_queue_.pop();
                busy_until_ = current_time + D_; // Occupa per D secondi
                processing_customer_request_ = true; // Sta processando richiesta cliente
            }
        }
    }

    long long get_total_requests_sent() const { return total_requests_sent_; }
    long long get_failed_sales() const { return failed_sales_; }

private:
    int S_; // Numero server
    int N_; // Numero prodotti
    double D_; // Tempo calcolo dispatcher
    double p_; // Probabilità restock
    vector<Server*>& servers_; // Riferimento ai server
    
    queue<int> customer_request_queue_; // Coda richieste cliente
    queue<tuple<int, int, int>> server_response_queue_; // Coda risposte server (i, j, flag)
    
    long long total_requests_sent_; // Contatore B (richieste totali inviate ai server)
    long long failed_sales_; // Contatore A (mancate vendite)
    
    double busy_until_; // Timestamp fino a cui il dispatcher è occupato
    bool processing_customer_request_; // True se sta processando richiesta cliente
    int pending_customer_request_; // ID prodotto in attesa di essere inviato
    tuple<int, int, int> pending_server_response_; // Risposta server in attesa
    
    default_random_engine& RandomEngine_;
    uniform_int_distribution<int> server_dist_; // Per scegliere server [0, S-1]
    uniform_int_distribution<int> product_dist_; // Per scegliere prodotto [1, N]
};

// =================================================================
// ⚙️ Funzione di Lettura Parametri (per Esercizio 5)
// =================================================================
/**
 * @brief Legge i parametri di simulazione e ottimizzazione da "parameters.txt".
 */
void read_parameters(int& M, int& W, double& H, int& N, double& A, double& B, double& T, 
                     int& S, int& K, double& D, double& F) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[20]; // Aumentato per sicurezza

    fscanf(fptr, "%s %d", label, &M);   // M (Simulazioni) [cite: 18]
    fscanf(fptr, "%s %d", label, &W);   // W (Budget Ottimizzatore) [cite: 20]
    fscanf(fptr, "%s %lf", label, &H);  // H (Orizzonte) [cite: 22]
    fscanf(fptr, "%s %d", label, &N);   // N (Prodotti) [cite: 24]
    fscanf(fptr, "%s %lf", label, &A);  // A (Min attesa) [cite: 26]
    fscanf(fptr, "%s %lf", label, &B);  // B (Max attesa) [cite: 29]
    fscanf(fptr, "%s %lf", label, &T);  // T (Time step) [cite: 31]
    fscanf(fptr, "%s %d", label, &S);   // S (Server) [cite: 33]
    fscanf(fptr, "%s %d", label, &K);   // K (Max Stock Iniziale) [cite: 35]
    fscanf(fptr, "%s %lf", label, &D);  // D (Tempo Dispatcher) [cite: 37]
    fscanf(fptr, "%s %lf", label, &F);  // F (Tempo Server) [cite: 38]
    
    fclose(fptr);
}

// =================================================================
// ධ Funzione Simulazione Singola (da Esercizio 4)
// =================================================================
/**
 * @brief Esegue una singola simulazione completa per un dato valore di p.
 * @return La probabilità q = A/B (mancate vendite / richieste totali) per questa run.
 */
double run_single_simulation(double H, int N, double A, double B, double T, 
                             int S, int K, double p_prob, double D, double F, 
                             default_random_engine& engine) 
{
    // 1. Inizializzazione Entità
    Customer customer(N, A, B, engine);
    vector<Server*> servers;
    for (int i = 0; i < S; ++i) {
        servers.push_back(new Server(i, N, K, F, engine));
    }
    Dispatcher dispatcher(S, N, D, p_prob, servers, engine);

    double current_time = 0.0;

    // 2. Ciclo di simulazione principale (basato sul tempo)
    while (current_time < H) {
        
        // 2a. Aggiorna Cliente e invia richieste al Dispatcher
        int customer_output = customer.update(T);
        dispatcher.receive_customer_request(customer_output);

        // 2b. Aggiorna Dispatcher (gestisce code interne, avvia task)
        dispatcher.update(current_time);

        // 2c. Aggiorna Server (controlla completamento task, invia risposte)
        for (Server* server : servers) {
            tuple<int, int, int> response = server->check_completion(current_time);
            if (get<0>(response) != -1) { // Se il server ha completato un task
                dispatcher.receive_server_response(response);
            }
        }
        
        // 2d. Avanza il tempo
        current_time += T;
    }

    // 3. Calcola q alla fine della simulazione
    long long total_sent = dispatcher.get_total_requests_sent();
    long long failed = dispatcher.get_failed_sales();
    double q = (total_sent > 0) ? (double)failed / total_sent : 0.0;

    // 4. Pulizia
    for (Server* server : servers) {
        delete server;
    }
    
    return q;
}


// =================================================================
// 🎯 Logica Principale (main per Esercizio 5)
// =================================================================
int main() {
    // Inizializzazione del motore casuale principale (per seed)
    random_device myRandomDevice;

    // Variabili per i parametri
    int M, W, N, S, K;
    double H, A, B, T, D, F;

    // Leggi i parametri (inclusa la W, esclusa la p)
    read_parameters(M, W, H, N, A, B, T, S, K, D, F);

    // Variabili per tracciare il risultato migliore
    double best_p = -1.0;
    double best_q = numeric_limits<double>::max(); // Vogliamo minimizzare q 

    // 1. Ciclo di Ottimizzazione (W tentativi) [cite: 15, 20]
    for (int w_attempt = 0; w_attempt < W; ++w_attempt) {
        
        // Determina il valore di p da testare
        // Usiamo una griglia lineare da 0.0 a 1.0
        // (Gestisce il caso W=1 per evitare divisione per zero)
        double current_p = (W == 1) ? 0.5 : (double)w_attempt / (double)(W - 1);

        vector<double> q_results; // Vettore per i risultati di questo p

        // 2. Ciclo Monte Carlo (M simulazioni per stimare q per questo p) 
        for (int i = 0; i < M; ++i) {
            // Crea un nuovo motore per ogni simulazione per garantire indipendenza
            default_random_engine sim_engine(myRandomDevice()); 
            
            double q_sim = run_single_simulation(H, N, A, B, T, S, K, current_p, D, F, sim_engine);
            q_results.push_back(q_sim);
        }

        // Calcola la media dei risultati q per il 'current_p' testato
        double sum_q = accumulate(q_results.begin(), q_results.end(), 0.0);
        double current_q_avg = (M > 0) ? sum_q / M : 0.0;

        // 3. Aggiorna il best se questo p è migliore
        if (current_q_avg < best_q) {
            best_q = current_q_avg;
            best_p = current_p;
        }

        // (Opzionale: stampa progresso)
        // printf("Tentativo %d/%d: p = %.4f -> q_avg = %.4f (Best p=%.4f, Best q=%.4f)\n", 
        //        w_attempt + 1, W, current_p, current_q_avg, best_p, best_q);
    }

    // 4. Stampa il risultato finale
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Stampa dell'intestazione (come da esempio) [cite: 53, 58]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 
    
    // Stampa dei risultati ottimali trovati (formato da esempio) [cite: 58, 59]
    fprintf(fp_results, "P %lf\n", best_p);
    fprintf(fp_results, "Q %lf\n", best_q);
    
    fclose(fp_results);

    return 0;
}