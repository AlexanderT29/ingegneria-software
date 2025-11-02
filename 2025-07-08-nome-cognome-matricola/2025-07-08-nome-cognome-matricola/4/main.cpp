#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <cstdio>
#include <cmath>
#include <numeric> // Per std::accumulate
#include <map>     // Per il DB del server
#include <utility> // Per std::pair

#include "system.hpp"
#include "time.hpp"     
#include "observer.hpp"
#include "notifier.hpp"
#include "mocc.hpp" 

using namespace std;

// --- FIX: Rimosse le costanti K_INIT_STOCK e Q_RESTOCK_AMOUNT ---

// Parametri globali letti da file
double H, T, A, B, p_prob, F, G;
int M, N, S, K, Q; // Aggiunti K e Q

// =================================================================
// 🖥️ Classe Server
// =================================================================
class Server : public Observer<StopwatchElapsedTime>, public Notifier<int> {
private:
    map<int, int> db; 
    queue<int> request_queue;
    double busy_until, current_time;
    int pending_response; 
    default_random_engine& engine;
    uniform_real_distribution<double> restock_dist;
    double p_param, F_param, G_param;
    int N_param;

public:
    // FIX: Passiamo K e Q al costruttore
    Server(int N, double p, double F, double G, int K_val, int Q_val, default_random_engine& engine)
        : busy_until(0.0), current_time(0.0), pending_response(0),
          engine(engine), restock_dist(0.0, 1.0),
          p_param(p), F_param(F), G_param(G), N_param(N)
    {
        // Usa K_val (letto da file)
        uniform_int_distribution<int> stock_dist(0, K_val); 
        for (int i = 1; i <= N_param; ++i) {
            db[i] = stock_dist(engine);
        }
    }
    
    void receive_request(int product_id) {
        request_queue.push(product_id);
    }

    void update(StopwatchElapsedTime new_time) override {
        current_time = new_time; 

        if (current_time < busy_until) {
            return;
        }

        if (pending_response != 0) {
            Notifier<int>::notify(pending_response);
            pending_response = 0;
        }
        
        if (request_queue.empty()) {
            return;
        }

        int j = request_queue.front();
        request_queue.pop();
        
        if (db[j] > 0) {
            db[j]--; 
            pending_response = j; 
            busy_until = current_time + F_param;
        } else {
            pending_response = -j;
            
            if (restock_dist(engine) <= p_param) {
                // FIX: Usa Q (parametro globale)
                db[j] += Q; 
                busy_until = current_time + G_param;
            } else {
                busy_until = current_time + F_param;
            }
        }
    }
};

// =================================================================
// 👤 Classe Customer
// =================================================================
class Customer : public Observer<StopwatchElapsedTime>, public Observer<int> {
private:
    double time_until_request;
    long long missed_sales_count;       
    long long total_requests_sent;    
    long long total_responses_received; 

    vector<Server*>& servers;
    int S_param, N_param;
    
    default_random_engine& engine;
    uniform_real_distribution<double> wait_dist;
    uniform_int_distribution<int> server_dist;
    uniform_int_distribution<int> product_dist;

public:
    Customer(double A, double B, int S, int N, vector<Server*>& servers, default_random_engine& engine)
        : missed_sales_count(0), 
          total_requests_sent(0),     
          total_responses_received(0), 
          servers(servers), S_param(S), N_param(N),
          engine(engine), 
          wait_dist(A, B),       
          server_dist(0, S - 1), 
          product_dist(1, N)   
    {
        time_until_request = 0.0;
    }

    void update(StopwatchElapsedTime) override {
        time_until_request -= T;
        
        if (time_until_request <= 0) {
            time_until_request = wait_dist(engine);
            
            int s_index = server_dist(engine); 
            int i_product = product_dist(engine);
            
            servers[s_index]->receive_request(i_product);
            total_requests_sent++;
        }
    }

    void update(int response) override {
        total_responses_received++; 

        if (response < 0) {
            missed_sales_count++;
        }
    }

    long long get_missed_sales() const { return missed_sales_count; }
    long long get_total_requests_sent() const { return total_requests_sent; }
    long long get_total_responses_received() const { return total_responses_received; }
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
    
    // FIX: Aggiunta lettura K e Q
    fscanf(fptr, "%s %d", label, &K);
    fscanf(fptr, "%s %d", label, &Q);
    
    fclose(fptr);
}

// =================================================================
// ධ Funzione Simulazione Singola
// =================================================================
pair<double, double> run_single_simulation(default_random_engine& engine) {
    
    System system;
    Stopwatch stopwatch(T);
    system.addObserver(&stopwatch);

    vector<Server*> servers;
    for (int i = 0; i < S; ++i) {
        // FIX: Passa K e Q (letti da file) al Server
        servers.push_back(new Server(N, p_prob, F, G, K, Q, engine));
    }
    
    Customer customer(A, B, S, N, servers, engine);
    
    stopwatch.addObserver(&customer); 
    for (Server* s : servers) {
        stopwatch.addObserver(s);
        s->addObserver(&customer); 
    }

    double current_time = 0.0;
    while (current_time < H) {
        system.next();
        current_time += T;
    }

    long long total_missed_sales = customer.get_missed_sales();
    long long total_requests = customer.get_total_requests_sent();
    long long total_responses = customer.get_total_responses_received();
    
    for (Server* s : servers) {
        delete s;
    }

    double V_rate = (H > 0) ? (double)total_missed_sales / H : 0.0;
    double W_rate = (total_requests > 0) ? (double)total_responses / total_requests : 0.0;

    return make_pair(V_rate, W_rate);
}

// =================================================================
// 🎯 Logica Principale (main)
// =================================================================
int main() {
    read_parameters();

    random_device rd;
    vector<double> v_results; 
    vector<double> w_results; 

    for (int i = 0; i < M; ++i) {
        default_random_engine sim_engine(rd());
        
        pair<double, double> rates = run_single_simulation(sim_engine);
        v_results.push_back(rates.first);
        w_results.push_back(rates.second);
    }

    double v_sum = accumulate(v_results.begin(), v_results.end(), 0.0);
    double expected_v_rate = (M > 0) ? v_sum / M : 0.0; 

    double w_sum = accumulate(w_results.begin(), w_results.end(), 0.0);
    double expected_w_rate = (M > 0) ? w_sum / M : 0.0;

    FILE* fp_results = fopen("results.txt", "w");
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n");
    fprintf(fp_results, "V %lf\n", expected_v_rate);
    fprintf(fp_results, "W %lf\n", expected_w_rate);
    
    fclose(fp_results);

    return 0;
}