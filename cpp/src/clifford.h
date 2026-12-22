#ifndef CLIFFORD_H
#define CLIFFORD_H

#include "./params.h"
#include "./clifford_generator.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>
#include <string>
#include <random>
using namespace std;


inline int pauli_code(bool x, bool z) { return (x ? 1 : 0) + (z ? 2 : 0); }


inline constexpr int phase_table[4][4] = {
    //  I   X   Z   Y
    {   0,  0,  0,  0 },   // I * ...
    {   0,  0, -1, +1 },   // X * ...   (X*Z = -iY, X*Y = +iZ)
    {   0, +1,  0, -1 },   // Z * ...   (Z*X = +iY, Z*Y = -iX)
    {   0, -1, +1,  0 },   // Y * ...   (Y*X = -iZ, Y*Z = +iX)
};


inline int g(bool x1, bool z1, bool x2, bool z2) {
    return phase_table[pauli_code(x1, z1)][pauli_code(x2, z2)];
}


struct Tableau {
    Tableau(int n_qubits, mt19937_64& _rng, bernoulli_distribution& _fair_coin)
        : n(n_qubits), x(2 * n + 1, vector<bool>(n, false)), z(2 * n + 1, vector<bool>(n, false)),
          sign(2 * n + 1, false), rng(_rng), fair_coin(_fair_coin){

        reset();
    }

    int n;
    vector<vector<bool>> x, z;  // x[row][qbit], z[row][qbit] 
    vector<bool> sign;             // sign[row]
    std::mt19937_64& rng;
    std::bernoulli_distribution& fair_coin;

    int destabilizer_row(int k) const { return k; }
    int stabilizer_row(int k)   const { return n + k; }

    void reset() {
        for (auto& row : x) {
            std::fill(row.begin(), row.end(), false);
        }
        
        for (auto& row : z) {
            std::fill(row.begin(), row.end(), false);
        }

        std::fill(sign.begin(), sign.end(), false);

        for (int k = 0; k < n; k++) {
            x[destabilizer_row(k)][k] = true;
            z[stabilizer_row(k)][k] = true;
        }
    }

    void rowsum(int h, int i) {
        int total = 0;
        if (sign[h]) total += 2;
        if (sign[i]) total += 2;

        for (int j = 0; j < n; j++) {
            total += g(x[i][j], z[i][j], x[h][j], z[h][j]);
        
            x[h][j] = x[i][j] != x[h][j];
            z[h][j] = z[i][j] != z[h][j];
        }

        total = ((total % 4) + 4) % 4;
        sign[h] = (total == 2);
    }

    void cnot(int a, int b) { // control (a) -> target (b)
        for (int i = 0; i < 2*n; i++) {
            sign[i] = sign[i] != (x[i][a] && z[i][b] && (x[i][b] == z[i][a]));
            x[i][b] = x[i][b] != x[i][a];
            z[i][a] = z[i][a] != z[i][b];
        }
    }

    void hadamard(int a) {
        for (int i = 0; i < 2*n; i++) {
            sign[i] = sign[i] != (x[i][a] & z[i][a]);
            bool xia = x[i][a];
            x[i][a] = z[i][a];
            z[i][a] = xia;
        }
    }

    void phase(int a) {
        for (int i = 0; i < 2*n; i++) {
            sign[i] = sign[i] != (x[i][a] & z[i][a]);
            z[i][a] = z[i][a] != x[i][a];
        }
    }

    bool measure(int a) {
        int p;
        bool exists = false;
        for (p = n; p < 2*n; p++) {
            if (x[p][a]) {
                exists = true;
                break;
            }
        }

        if (exists) {
            for (int i = 0; i < 2*n; i++) {
                if (i == p || i == p - n || !x[i][a]) continue;
                rowsum(i, p);
            }
            
            int rownum = p - n;

            for (int col = 0; col < n; col++) {
                x[rownum][col] = x[p][col];
                z[rownum][col] = z[p][col];
            }
            sign[rownum] = sign[p];

            for (int col = 0; col < n; col++) {
                x[p][col] = false;
                z[p][col] = false;
            }

            sign[p] = fair_coin(rng);
            z[p][a] = true;

            return sign[p];
        }
        else {
            for (int col = 0; col < n; col++) {
                x[2 * n][col] = false;
                z[2 * n][col] = false;
            }
            sign[2 * n] = false;

            for (int i = 0; i < n; i++) {
                if (x[i][a]) {
                    rowsum(2 * n, i + n);
                }
            }
            return sign[2*n];
        }
    }

    // Entropy (in bits) of qubits [0, n/2): rank_GF2(stabilizers restricted to A) - |A|
    double entanglement_entropy() const {
        const int cut = n / 2;
        vector<vector<bool>> m(n, vector<bool>(2 * cut, false));

        for (int k = 0; k < n; k++) {
            for (int i = 0; i < cut; i++) {
                m[k][i]       = x[stabilizer_row(k)][i];
                m[k][i + cut] = z[stabilizer_row(k)][i];
            }
        }

        int rank = 0;
        for (int col = 0; col < 2 * cut && rank < n; col++) {
            int pivot = rank;
            while (pivot < n && !m[pivot][col]) pivot++;
            if (pivot == n) continue;  // no pivot in this column

            std::swap(m[rank], m[pivot]);
            for (int row = rank + 1; row < n; row++) {
                if (!m[row][col]) continue;
                for (int j = col; j < 2 * cut; j++) {
                    m[row][j] = m[row][j] != m[rank][j];
                }
            }
            rank++;
        }
        return rank - cut;
    }
};


class TrajectoryClifford {
public:
    TrajectoryClifford(const Params& _p, uint64_t id)
        : p(_p), rng(p.seed + id), fair_coin(0.5), odd(false), state(p.n, rng, fair_coin),
           gate_generator(rng) {}
    
    void step() {
        apply_brick();
        odd = !odd;
        for (int qbit = 0; qbit < p.n; qbit++) {
            if (std::bernoulli_distribution(p.p_measure)(rng)) measure_Z(qbit);
        }
    }

    void reset() {
        state.reset();
        odd = false;
    }

    void quench() {
        for (int i = 0; i < p.n; i++) {
            measure_Z(i);
        }
    }

    double entanglement_entropy() {
        return state.entanglement_entropy();
    }

private:
    void apply_brick() {
        for (int i = odd ? 1 : 0; i < p.n - 1; i += 2) {
            for (uint8_t g : gate_generator.draw_random()) {
                switch (g) {
                    case 0: state.hadamard(i);      break;  // H0
                    case 1: state.phase(i);         break;  // S0
                    case 2: state.hadamard(i + 1);  break;  // H1
                    case 3: state.phase(i + 1);     break;  // S1
                    case 4: state.cnot(i, i + 1);   break;  // CNOT01
                    case 5: state.cnot(i + 1, i);   break;  // CNOT10
                }
            }
        }
    }

    int measure_Z(int q) {
        return state.measure(q);
    }

    const Params& p;
    mt19937_64 rng;
    bernoulli_distribution fair_coin;
    bool odd;
    Tableau state;
    CliffordGenerator gate_generator;
};

#endif