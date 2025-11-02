#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <cmath> 
#include <random>
#include <limits>  
#include <numeric> 

#include "system.hpp"
#include "time.hpp"
#include "observer.hpp"
#include "mocc.hpp" 

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

using namespace std;

double H, V, T;
int M, N, Q, B; 

// NON serve più un prototipo per calculate_F_i qui

class Vehicle : public Observer<TimerEnded> {
public:
    virtual ~Vehicle() {}

    double x1, x2; 
    double z1, z2; 
    double chosen_theta;
    vector<Vehicle*>* all_vehicles; 
    int id;
    double A_param; 
    int N_param, Q_param;
    double V_param, T_param;
    default_random_engine& engine;
    uniform_real_distribution<double>& noise_dist;

    Vehicle(int id, double x1, double x2, double z1, double z2, 
            vector<Vehicle*>* all_vehicles, double A, int N, int Q, double V, double T,
            default_random_engine& engine, uniform_real_distribution<double>& noise_dist)
        : x1(x1), x2(x2), 
          z1(z1), z2(z2), 
          chosen_theta(0.0),
          all_vehicles(all_vehicles), 
          id(id), 
          A_param(A), 
          N_param(N), Q_param(Q), 
          V_param(V), T_param(T), 
          engine(engine), 
          noise_dist(noise_dist)
    {}

    void update(TimerEnded) override {
        choose_theta();
    }
    
    // FIX 1: Spostata l'implementazione di choose_theta FUORI dalla classe.
    // Qui rimane solo la dichiarazione.
    void choose_theta();

    void move() {
        double w1 = noise_dist(engine);
        double w2 = noise_dist(engine);
        x1 += T_param * V_param * sin(chosen_theta + w1);
        x2 += T_param * V_param * cos(chosen_theta + w2);
    }
};

// La funzione calculate_F_i ora è definita DOPO Vehicle,
// quindi può vedere la sua struttura interna.
double calculate_F_i(int i, const vector<Vehicle>& vehicles, double A, int N) {
    double term1 = 0.0;
    double term2 = 0.0;

    const Vehicle& vi = vehicles[i];

    term1 = A * (pow(vi.x1 - vi.z1, 2) + pow(vi.x2 - vi.z2, 2));

    for (int j = 0; j < N; ++j) {
        if (i == j) continue;
        const Vehicle& vj = vehicles[j];
        term2 += (pow(vj.x1 - vi.x1, 2) + pow(vj.x2 - vi.x2, 2));
    }

    return term1 - (1.0 - A) * term2;
}

// FIX 1 (continuazione): Implementazione di choose_theta
// Spostata qui, DOPO la definizione di calculate_F_i.
void Vehicle::choose_theta() {
    double best_F = numeric_limits<double>::max();
    double best_theta = 0.0;
    const double d_theta = 2.0 * M_PI / (double)Q_param;

    vector<Vehicle> test_state;
    for (Vehicle* v : *all_vehicles) {
        test_state.push_back(*v); 
    }

    for (int j = 1; j <= Q_param; ++j) {
        double test_theta = j * d_theta;
        
        Vehicle& test_self = test_state[id];
        test_self.x1 = (*all_vehicles)[id]->x1 + T_param * V_param * sin(test_theta);
        test_self.x2 = (*all_vehicles)[id]->x2 + T_param * V_param * cos(test_theta);

        // Ora questa chiamata è valida
        double test_F = ::calculate_F_i(id, test_state, A_param, N_param);

        if (test_F < best_F) {
            best_F = test_F;
            best_theta = test_theta;
        }

        test_self.x1 = (*all_vehicles)[id]->x1;
        test_self.x2 = (*all_vehicles)[id]->x2;
    }
    chosen_theta = best_theta; 
}


void read_parameters(double& H, int& M, int& N, int& B, double& V, int& Q, double& T) {
    FILE* fptr = fopen("parameters.txt", "r");
    if (!fptr) {
        fprintf(stderr, "Errore: impossibile aprire il file parameters.txt\n");
        exit(1);
    }
    char label[20];

    fscanf(fptr, "%s %lf", label, &H); 
    fscanf(fptr, "%s %d", label, &M);  
    fscanf(fptr, "%s %d", label, &N);  
    fscanf(fptr, "%s %d", label, &B);  
    fscanf(fptr, "%s %lf", label, &V); 
    fscanf(fptr, "%s %d", label, &Q);  
    fscanf(fptr, "%s %lf", label, &T); 
    
    fclose(fptr);
}

double run_single_simulation(double current_A, default_random_engine& engine) {
    
    uniform_real_distribution<double> pos_dist(-50.0, 50.0);
    uniform_real_distribution<double> noise_dist(-20.0, 2.0);

    System system;
    Timer main_timer(T, TimerMode::Repeating, T);
    system.addObserver(&main_timer);

    vector<Vehicle*> vehicles;
    for (int i = 0; i < N; ++i) {
        double x1_init = pos_dist(engine);
        double x2_init = pos_dist(engine);
        double z1, z2;
        if (N > 1) {
            z1 = -50.0 + 100.0 * (double)i / (double)(N - 1);
            z2 = -50.0 + 100.0 * (double)i / (double)(N - 1);
        } else { z1 = -50.0; z2 = -50.0; }

        vehicles.push_back(new Vehicle(i, x1_init, x2_init, z1, z2, 
                                     &vehicles, current_A, N, Q, V, T, 
                                     engine, noise_dist));
    }
    
    for (Vehicle* v : vehicles) {
        main_timer.addObserver(v);
    }

    long long total_collisions = 0;
    double current_time = 0.0;

    while (current_time < H) {

        system.next(); 

        for (Vehicle* v : vehicles) {
            v->move();
        }

        for (int i = 0; i < N; ++i) {
            for (int j = i + 1; j < N; ++j) {
                double dx = vehicles[i]->x1 - vehicles[j]->x1;
                double dy = vehicles[i]->x2 - vehicles[j]->x2;
                double dist_sq = dx * dx + dy * dy;

                if (dist_sq <= (0.1 * 0.1)) {
                    total_collisions++;
                }
            }
        }

        current_time += T;
    }

    for (Vehicle* v : vehicles) delete v;

    return (double)total_collisions / H;
}


int main() {
    random_device rd;

    read_parameters(H, M, N, B, V, Q, T);

    double best_A = -1.0;
    double best_C = numeric_limits<double>::max(); 

    for (int b_attempt = 0; b_attempt < B; ++b_attempt) {
        
        double current_A = (B == 1) ? 0.5 : (double)b_attempt / (double)(B - 1);
        
        double collision_rate_sum = 0.0;

        for (int i = 0; i < M; ++i) {
            default_random_engine sim_engine(rd()); 
            collision_rate_sum += run_single_simulation(current_A, sim_engine);
        }
        
        double current_C_avg = (M > 0) ? collision_rate_sum / (double)M : 0.0;

        if (current_C_avg < best_C) {
            best_C = current_C_avg;
            best_A = current_A;
        }
    }

    FILE* fp_results = fopen("results.txt", "w");
    
    // FIX 2: La variabile qui deve essere 'fp_results'
    if (!fp_results) {
        fprintf(stderr, "Errore: impossibile creare il file results.txt\n");
        return 1;
    }

    fprintf(fp_results, "2025-01-09-Alexander-Tesoro-1696034\n"); 
    
    fprintf(fp_results, "A %lf\n", best_A);
    fprintf(fp_results, "C %lf\n", best_C);
    
    fclose(fp_results);

    return 0;
}