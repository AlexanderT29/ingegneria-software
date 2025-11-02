#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <cstdio>
#include <cmath>
#include <numeric> // For std::accumulate
#include <tuple>   // For server responses

using namespace std;

// Forward Declarations
class Dispatcher; 

// =================================================================
// 👤 Classe Customer (da Esercizio 3)
// =================================================================
class Customer {
public:
    Customer(int N, double A, double B, default_random_engine& engine)
        : N_(N), 
          RandomEngine_(engine), 
          wait_time_dist_(A, B), 
          product_dist_(1, N) 
    {
        time_until_next_request_ = 0.0; // Richiesta immediata all'inizio
    }

    // Aggiorna lo stato del cliente per un timestep T
    // Restituisce l'ID del prodotto richiesto (1..N) o 0 se nessuna richiesta
    int update(double T) {
        time_until_next_request_ -= T;
        if (time_until_next_request_ <= 0) {
            // Timer scaduto: genera nuova richiesta e resetta timer
            time_until_next_request_ = wait_time_dist_(RandomEngine_); // Imposta nuova attesa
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
// 🖥️ Classe Server
// =================================================================
class Server {
public:
    Server(int id, int num_products, int max_initial_stock, double processing_time, default_random_engine& engine)
        : id_(id), N_(num_products), F_(processing_time), RandomEngine_(engine), 
          stock_dist_(1, max_initial_stock)
    {
        db_.resize(N_ + 1, 0); // Indici da 1 a N
        for (int j = 1; j <= N_; ++j) {
            db_[j] = stock_dist_(RandomEngine_); // Inizializza stock casuale [1, K] [cite: 133]
        }
        busy_until_ = 0.0;
        current_product_ = 0;
    }

    // Tenta di iniziare a processare una richiesta per product_id al tempo current_time
    // Restituisce true se il server è libero, false altrimenti
    bool start_processing(int product_id, double current_time) {
        if (current_time >= busy_until_) {
            busy_until_ = current_time + F_; // Server occupato per F secondi [cite: 132]
            current_product_ = product_id;
            return true;
        }
        return false; // Server occupato
    }

    // Controlla se il server ha finito di processare al tempo current_time
    // Se sì, restituisce la risposta (server_id, product_id, success_flag) e si libera
    // Altrimenti, restituisce un tuple con id -1
    tuple<int, int, int> check_completion(double current_time) {
        if (current_product_ > 0 && current_time >= busy_until_) {
            int product_id = current_product_;
            bool success = false;
            if (db_[product_id] > 0) { // Controlla stock [cite: 130]
                db_[product_id]--; // Aggiorna DB [cite: 130]
                success = true;
            }
            current_product_ = 0; // Server libero
            return make_tuple(id_, product_id, success ? 1 : 0); // Messaggio (i, j, 1) o (i, j, 0) [cite: 130, 131]
        }
        return make_tuple(-1, -1, -1); // Non ancora completato
    }
    
    // Rifornisce il server con 'amount' items del prodotto 'product_id'
    void restock(int product_id, int amount) {
        if (product_id >= 1 && product_id <= N_) {
            db_[product_id] += amount;
        }
    }

    bool is_busy(double current_time) const {
        return current_time < busy_until_;
    }

private:
    int id_;
    int N_; // Numero prodotti
    double F_; // Tempo di calcolo
    vector<int> db_; // Database locale [cite: 128]
    double busy_until_; // Timestamp fino a cui il server è occupato
    int current_product_; // Prodotto attualmente in elaborazione
    
    default_random_engine& RandomEngine_;
    uniform_int_distribution<int> stock_dist_; // Per inizializzazione stock [1, K]
};

// =================================================================
// 📡 Classe Dispatcher
// =================================================================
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

    // Riceve una richiesta dal cliente
    void receive_customer_request(int product_id) {
        if (product_id > 0) { // Ignora richieste 0 [cite: 126]
            customer_request_queue_.push(product_id);
        }
    }

    // Riceve una risposta da un server
    void receive_server_response(const tuple<int, int, int>& response) {
        server_response_queue_.push(response);
    }

    // Aggiorna lo stato del dispatcher per un timestep T al tempo current_time
    void update(double current_time) {
        // 1. Controlla se il dispatcher ha finito un task
        if (current_time >= busy_until_) {
            if (processing_customer_request_ && pending_customer_request_ > 0) {
                // Task completato: Invia richiesta a un server casuale
                int server_index = server_dist_(RandomEngine_); // Scegli server [0, S-1] [cite: 125]
                servers_[server_index]->start_processing(pending_customer_request_, current_time); // Avvia server (se libero)
                // Nota: Assumiamo FIFO infinita sul server, quindi aggiungiamo sempre
                // Nella realtà, qui si gestirebbe la coda del server
                total_requests_sent_++; // Incrementa contatore B [cite: 139]
                pending_customer_request_ = 0;
                processing_customer_request_ = false;
            } 
            else if (!processing_customer_request_ && get<0>(pending_server_response_) != -1) {
                 // Task completato: Gestisci risposta del server (restocking)
                int server_id = get<0>(pending_server_response_);
                int product_id = get<1>(pending_server_response_);
                int success_flag = get<2>(pending_server_response_);

                if (success_flag == 0) { // Mancata vendita [cite: 134]
                    failed_sales_++; // Incrementa contatore A [cite: 138]
                    
                    double rand_p = uniform_real_distribution<double>(0.0, 1.0)(RandomEngine_);
                    if (rand_p <= p_) {
                        // Restock stesso server, stesso prodotto [cite: 135]
                        servers_[server_id]->restock(product_id, 10);
                    } else {
                        // Restock server casuale, prodotto casuale [cite: 136]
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
                busy_until_ = current_time + D_; // Occupa per D secondi [cite: 127]
                processing_customer_request_ = false; // Sta processando risposta server
            } else if (!customer_request_queue_.empty()) {
                pending_customer_request_ = customer_request_queue_.front();
                customer_request_queue_.pop();
                busy_until_ = current_time + D_; // Occupa per D secondi [cite: 127]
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
    
    long long total_requests_sent_; // Contatore B
    long long failed_sales_; // Contatore A
    
    double busy_until_; // Timestamp fino a cui il dispatcher è occupato
    bool processing_customer_request_; // True se sta processando richiesta cliente, false se risposta server
    int pending_customer_request_; // ID prodotto in attesa di essere inviato
    tuple<int, int, int> pending_server_response_; // Risposta server in attesa di essere processata
    
    default_random_engine& RandomEngine_;
    uniform_int_distribution<int> server_dist_; // Per scegliere server [0, S-1]
    uniform_int_distribution<int> product_dist_; // Per scegliere prodotto [1, N]
};

// =================================================================
// 🎯 Logica Principale (main) e Simulatore
// =================================================================
void read_parameters(int& M, double& H, int& N, double& A, double& B, double& T, 
                     int& S, int& K, double& p, double& D, double& F) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[10];

    fscanf(fptr, "%s %d", label, &M); // Simulazioni Montecarlo [cite: 146]
    fscanf(fptr, "%s %lf", label, &H); // Orizzonte [cite: 148]
    fscanf(fptr, "%s %d", label, &N); // Prodotti [cite: 150]
    fscanf(fptr, "%s %lf", label, &A); // Min A [cite: 152]
    fscanf(fptr, "%s %lf", label, &B); // Max B [cite: 153]
    fscanf(fptr, "%s %lf", label, &T); // Time step [cite: 155]
    fscanf(fptr, "%s %d", label, &S); // Server [cite: 157]
    fscanf(fptr, "%s %d", label, &K); // Max Stock Iniziale [cite: 159]
    fscanf(fptr, "%s %lf", label, &p); // Probabilità p [cite: 161]
    fscanf(fptr, "%s %lf", label, &D); // Tempo Dispatcher [cite: 163]
    fscanf(fptr, "%s %lf", label, &F); // Tempo Server [cite: 164]
    
    fclose(fptr);
}

// Esegue una singola simulazione e restituisce il valore q = A/B
double run_single_simulation(double H, int N, double A, double B, double T, 
                             int S, int K, double p_prob, double D, double F, 
                             default_random_engine& engine) 
{
    Customer customer(N, A, B, engine);
    vector<Server*> servers;
    for (int i = 0; i < S; ++i) {
        servers.push_back(new Server(i, N, K, F, engine));
    }
    Dispatcher dispatcher(S, N, D, p_prob, servers, engine);

    double current_time = 0.0;

    // Ciclo di simulazione principale
    while (current_time < H) {
        
        // 1. Aggiorna Cliente e invia richieste al Dispatcher
        int customer_output = customer.update(T);
        dispatcher.receive_customer_request(customer_output);

        // 2. Aggiorna Dispatcher (gestisce code interne, avvia task)
        dispatcher.update(current_time);

        // 3. Aggiorna Server (controlla completamento task, invia risposte)
        for (Server* server : servers) {
            tuple<int, int, int> response = server->check_completion(current_time);
            if (get<0>(response) != -1) { // Se il server ha completato un task
                dispatcher.receive_server_response(response);
            }
        }
        
        // Avanza il tempo
        current_time += T;
    }

    // Calcola q alla fine della simulazione [cite: 141, 142]
    long long total_sent = dispatcher.get_total_requests_sent();
    long long failed = dispatcher.get_failed_sales();
    double q = (total_sent > 0) ? (double)failed / total_sent : 0.0;

    // Pulizia
    for (Server* server : servers) {
        delete server;
    }
    
    return q;
}


int main() {
    // Inizializzazione del motore casuale
    random_device myRandomDevice;
    unsigned int myseed = myRandomDevice();
    default_random_engine myRandomEngine(myseed);

    // Variabili per i parametri
    int M, N, S, K;
    double H, A, B, T, p_prob, D, F;

    read_parameters(M, H, N, A, B, T, S, K, p_prob, D, F);

    vector<double> q_results; // Vettore per memorizzare i risultati q di ogni simulazione

    // Ciclo Monte Carlo [cite: 143]
    for (int i = 0; i < M; ++i) {
        // Crea una nuova istanza del motore casuale per ogni simulazione
        // per garantire indipendenza (opzionale ma buona pratica)
        default_random_engine sim_engine(myRandomDevice()); 
        
        double q_sim = run_single_simulation(H, N, A, B, T, S, K, p_prob, D, F, sim_engine);
        q_results.push_back(q_sim);
    }

    // Calcola la media dei risultati q [cite: 143]
    double sum_q = accumulate(q_results.begin(), q_results.end(), 0.0);
    double final_q_avg = (M > 0) ? sum_q / M : 0.0;

    // Apertura del file di output
    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    // Stampa dell'intestazione [cite: 179]
    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 
    // Stampa del risultato q [cite: 181]
    fprintf(fp_results, "Q %lf\n", final_q_avg);
    
    fclose(fp_results);

    return 0;
}