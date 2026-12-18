#include "./src/params.h"
#include "./src/trajectory.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/bind.h>
#endif
#include <vector>

class Simulation {
public:
    Simulation(int n, double p_measure, int instances, int seed)
        : p{n, p_measure, instances, (uint64_t)seed}
    {
        trajs.reserve(instances);
        for (int i = 0; i < instances; i++) trajs.emplace_back(p, i);
    }
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    void step()   { for (auto& t : trajs) t.step(); }
    void reset()  { for (auto& t : trajs) t.reset(); }
    void quench() { for (auto& t : trajs) t.quench(); }

    double mean_entropy() {
        double m = 0;
        for (auto& t : trajs) m += t.bipartite_entanglement_entropy();
        return m / trajs.size();
    }
    double mean_renyi2() {
        double m = 0;
        for (auto& t : trajs) m += t.renyi2_entropy();
        return m / trajs.size();
    }

    // run k layers, return the mean entropy after each one (single JS call)
    std::vector<double> run(int layers) {
        std::vector<double> out;
        out.reserve(layers);
        for (int l = 0; l < layers; l++) { step(); out.push_back(mean_entropy()); }
        return out;
    }

    void set_p_measure(double pm) { p.p_measure = pm; }

    void reconfigure(int n, double pm, int instances, int seed) {
        trajs.clear();                      // trajectories reference p, so clear before changing it
        p.n = n; p.p_measure = pm; p.instances = instances; p.seed = seed;
        trajs.reserve(instances);
        for (int i = 0; i < instances; i++) trajs.emplace_back(p, i);
    }

private:
    Params p;                       // declared before trajs: trajectories hold a reference
    std::vector<Trajectory> trajs;
};

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_BINDINGS(sim) {
    emscripten::register_vector<double>("VectorDouble");
    emscripten::class_<Simulation>("Simulation")
        .constructor<int, double, int, int>()
        .function("step", &Simulation::step)
        .function("reset", &Simulation::reset)
        .function("quench", &Simulation::quench)
        .function("mean_entropy", &Simulation::mean_entropy)
        .function("mean_renyi2", &Simulation::mean_renyi2)
        .function("run", &Simulation::run)
        .function("set_p_measure", &Simulation::set_p_measure)
        .function("reconfigure", &Simulation::reconfigure);
}
#endif

#ifndef __EMSCRIPTEN__
#include <iostream>
int main() {
    Simulation sim(12, 0.1, 5, 1234);
    for (int l = 0; l < 20; l++) { sim.step(); sim.step(); std::cout << sim.mean_entropy() << "\n"; }
}
#endif