#ifndef CLIFFORD_GENERATOR_H
#define CLIFFORD_GENERATOR_H

#include <array>
#include <iostream>
#include <queue>
#include <set>
#include <vector>
#include <random>
#include <string>
#include <cstdint>


enum Basis : int { I = 0, X = 1, Y = 2, Z = 3 };
using Word = std::vector<uint8_t>;


struct Pauli1 {
    Basis b = I;
    int sign = 1;
    bool operator<(const Pauli1& o) const {
        if (b != o.b) return b < o.b;
        return sign < o.sign;
    }
};


struct Pauli2 {
    Pauli1 q0, q1;
    bool operator<(const Pauli2& o) const {
        if (q0 < o.q0) return true;
        if (o.q0 < q0) return false;
        return q1 < o.q1;
    }
};


using Clifford2 = std::array<Pauli2, 4>;


constexpr std::array<std::array<Basis, 4>, 4> MUL_BASIS = {{
    {I, X, Y, Z},
    {X, I, Z, Y},
    {Y, Z, I, X},
    {Z, Y, X, I},
}};


Pauli1 apply1(char gate, Pauli1 p) {
    if (p.b == I) return p;
    if (gate == 'H') {
        if (p.b == X) return {Z, p.sign};
        if (p.b == Z) return {X, p.sign};
        return {Y, -p.sign};
    }
    if (p.b == Z) return {Z, p.sign};
    if (p.b == X) return {Y, p.sign};
    return {X, -p.sign};
}


Pauli2 apply_gate_pauli2(int gate, Pauli2 p) {
    if (gate == 0) { p.q0 = apply1('H', p.q0); return p; }
    if (gate == 1) { p.q0 = apply1('S', p.q0); return p; }
    if (gate == 2) { p.q1 = apply1('H', p.q1); return p; }
    if (gate == 3) { p.q1 = apply1('S', p.q1); return p; }

    Basis c = (gate == 4) ? p.q0.b : p.q1.b;   // control
    Basis t = (gate == 4) ? p.q1.b : p.q0.b;   // target
    if ((c == X && t == Z) || (c == Y && t == Y))
        p.q0.sign = -p.q0.sign;

    if (gate == 4) { // CNOT 0->1
        if (p.q0.b == X || p.q0.b == Y) p.q1.b = MUL_BASIS[p.q1.b][X];
        if (p.q1.b == Z || p.q1.b == Y) p.q0.b = MUL_BASIS[p.q0.b][Z];
    } else {         // CNOT 1->0
        if (p.q1.b == X || p.q1.b == Y) p.q0.b = MUL_BASIS[p.q0.b][X];
        if (p.q0.b == Z || p.q0.b == Y) p.q1.b = MUL_BASIS[p.q1.b][Z];
    }
    return p;
}


Clifford2 apply_gate_c2(int gate, Clifford2 u) {
    for (Pauli2& row : u) {
        row = apply_gate_pauli2(gate, row);
        row.q0.sign *= row.q1.sign;   // move q1's sign onto q0
        row.q1.sign = 1;
    }
    return u;
}


Clifford2 identity_cliff2() {
    return {{
        Pauli2{{X, 1}, {I, 1}},
        Pauli2{{Z, 1}, {I, 1}},
        Pauli2{{I, 1}, {X, 1}},
        Pauli2{{I, 1}, {Z, 1}},
    }};
}


struct Entry {
    Clifford2 key;
    Word word;
};


inline std::vector<Entry> build_table() {
    std::vector<Entry> table;

    Clifford2 start = identity_cliff2();
    std::queue<int> q;
    std::set<Clifford2> seen;

    table.push_back({start, {}});
    seen.insert(start);
    q.push(0);

    while (!q.empty()) {
        int idx = q.front();
        q.pop();

        Clifford2 cur = table[idx].key;
        Word cur_word = table[idx].word; // copy, not reference

        for (int g = 0; g < 6; ++g) {
            Clifford2 next = apply_gate_c2(g, cur);
            if (seen.insert(next).second) {
                Word next_word = cur_word;
                next_word.push_back(static_cast<uint8_t>(g));

                q.push(static_cast<int>(table.size()));
                table.push_back({next, next_word});
            }
        }
    }
    return table;
}


inline const std::vector<Entry>& clifford_table() {
    static const std::vector<Entry> table = build_table();  // runs only once
    return table;
}


class CliffordGenerator {
public:
    CliffordGenerator(std::mt19937_64& _rng)
        : rng(_rng), distr(0, clifford_table().size() - 1) {}  // note the -1

    const Word& draw_random() {   // reference, so no string copy
        return clifford_table()[distr(rng)].word;
    }

private:
    std::mt19937_64& rng;
    std::uniform_int_distribution<std::size_t> distr;
};

#endif