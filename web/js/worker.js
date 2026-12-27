let sim = null, ready = false, paused = false, params = null, gen = 0, maxRate = 1000;

var Module = {
    locateFile: f => "../wasm/" + f,
    onRuntimeInitialized: () => { ready = true; build(); tick(); },
};
importScripts("../wasm/qsim.js");

function build() {
    if (!ready || !params) return;
    if (sim) sim.delete();
    sim = new Module.Simulation(params.n, params.p, params.inst, 1234);
}

onmessage = ({ data: m }) => {
    if (m.gen !== undefined) gen = m.gen;
    if (m.type === "rebuild") { params = m.params; build(); }
    if (m.type === "p")       { if (params) params.p = m.p; if (sim) sim.set_p_measure(m.p); }
    if (m.type === "reset" && sim)  sim.reset();
    if (m.type === "quench" && sim) sim.quench();
    if (m.type === "pause")   paused = m.paused;
    if (m.type === "rate") maxRate = m.rate;
};

function tick() {
    const start = performance.now();
    if (sim && !paused) {
        sim.step();
        sim.step();
        postMessage({ gen, S: sim.mean_entropy() });
    }
    const elapsed = performance.now() - start;
    setTimeout(tick, Math.max(0, 1000 / maxRate - elapsed));
}