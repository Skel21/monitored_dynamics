#ifndef TRAJECTORY_H
#define TRAJECTORY_H
#include "./params.h"
#include <Eigen/Dense>
#include <unsupported/Eigen/KroneckerProduct>
#include <cmath>
#include <complex>
#include <iostream>
#include <random>
#include <vector>
#include <algorithm>

using Eigen::Index;
using State = Eigen::VectorXcd;




class Trajectory {
public:
    Trajectory(const Params& _p, uint64_t id)
        : p(_p), rng(p.seed + id), fair_coin(0.5), g(0.0, 1.0), psi(random_product_state()), odd(false) {}
    
    void step();
    void reset();
    void quench();
    double bipartite_entanglement_entropy();
    double renyi2_entropy();


private:
    Eigen::Matrix4cd haar4();
    State random_product_state();
    void apply_brick(bool);
    int measure_Z(int);

    const Params& p;
    std::mt19937_64 rng;
    std::bernoulli_distribution fair_coin;
    std::normal_distribution<double> g;
    State psi;
    bool odd;
};


void Trajectory::step() {
    apply_brick(odd);
    odd = !odd;
    for (int qbit = 0; qbit < p.n; qbit++) {
        if (std::bernoulli_distribution(p.p_measure)(rng)) measure_Z(qbit);
    }
}

void Trajectory::reset() {
    psi = random_product_state();
    odd = false;
}


Eigen::Matrix4cd Trajectory::haar4() {
    Eigen::Matrix4cd Z;
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++)
            Z(i, j) = {g(rng), g(rng)};

    Eigen::HouseholderQR<Eigen::Matrix4cd> qr(Z);
    Eigen::Matrix4cd Q = qr.householderQ();
    for (int i = 0; i < 4; i++) {
        std::complex<double> r = qr.matrixQR()(i, i);
        if (std::abs(r) > 0.0) {
            Q.col(i) *= r / std::abs(r);
        }
    }
    return Q;
}

State Trajectory::random_product_state() {
    State _psi = State::Ones(1);
    for (int i = 0; i < p.n; i++) {
        Eigen::Vector2cd s = Eigen::Vector2cd::Unit(fair_coin(rng) ? 0 : 1);
        _psi = Eigen::kroneckerProduct(_psi, s).eval();
    }
    return _psi;
}


void apply_gate(State& psi, const Eigen::Matrix4cd& U, int n, int q) {
    const Index lo = Index(1) << (n - 2 - q);
    for (Index base = 0; base < psi.size(); base += 4 * lo)
        for (Index j = 0; j < lo; ++j) {
            const Index i = base + j;
            Eigen::Vector4cd v(psi(i), psi(i + lo), psi(i + 2*lo), psi(i + 3*lo));
            v = U * v;
            psi(i) = v(0); psi(i + lo) = v(1); psi(i + 2*lo) = v(2); psi(i + 3*lo) = v(3);
        }
}


void Trajectory::apply_brick(bool odd) {
    for (int q = static_cast<int>(odd); q < p.n - 1; q += 2) {
        Eigen::Matrix4cd H = haar4();
        apply_gate(psi, H, p.n, q);
    }
}


int Trajectory::measure_Z(int q) {
    const Index s = Index(1) << (p.n - 1 - q);
    const Index N = psi.size();

    double prob_one = 0.0;
    for (Index base = 0; base < N; base += 2 * s)
        prob_one += psi.segment(base + s, s).squaredNorm();
    prob_one = std::clamp(prob_one, 0.0, 1.0);

    const int outcome = std::bernoulli_distribution(prob_one)(rng) ? 1 : 0;
    const double prob_outcome = outcome ? prob_one : 1.0 - prob_one;
    const double norm_factor = 1.0 / std::sqrt(prob_outcome);

    for (Index base = 0; base < N; base += 2 * s) {
        psi.segment(base + outcome * s, s) *= norm_factor;
        psi.segment(base + (1 - outcome) * s, s).setZero();
    }
    return outcome;
}


double Trajectory::bipartite_entanglement_entropy() {
    const int cut = p.n / 2;
    const Index A_size = Index(1) << cut;
    const Index B_size = Index(1) << (p.n - cut);

    using RowMat = Eigen::Matrix<std::complex<double>, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
    Eigen::MatrixXcd Psi = Eigen::Map<const RowMat>(psi.data(), A_size, B_size);  // no / or %

    Eigen::BDCSVD<Eigen::MatrixXcd> svd(Psi);   // no U/V requested -> singular values only
    const auto& s = svd.singularValues();       // descending

    double entropy = 0.0;
    for (Index j = 0; j < s.size(); ++j) {
        const double l = s(j) * s(j);
        if (l > 1e-15) entropy -= l * std::log(l);
    }
    return entropy;
}


void Trajectory::quench() {
    for (int qbit = 0; qbit < p.n; qbit++) {
        measure_Z(qbit);
    }
}


double Trajectory::renyi2_entropy() {
    const int cut = p.n / 2;
    const Index A_size = Index(1) << cut;
    const Index B_size = Index(1) << (p.n - cut);

    using RowMat = Eigen::Matrix<std::complex<double>, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
    Eigen::Map<const RowMat> Psi(psi.data(), A_size, B_size);   // no copy

    double purity;
    if (A_size <= B_size) {
        Eigen::MatrixXcd rho = Psi * Psi.adjoint();   // A x A
        purity = rho.squaredNorm();
    } else {
        Eigen::MatrixXcd rho = Psi.adjoint() * Psi;   // B x B
        purity = rho.squaredNorm();
    }
    return -std::log(purity);
}


#endif