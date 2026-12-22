// ---------- state ----------
let sim = null;
let isPaused = false;
let rebuildTimer = null;

let series = [], xs = [];
const layout = {
    xaxis: { title: "time step" }, yaxis: { title: "S" },
    paper_bgcolor: "rgba(0,0,0,0)", plot_bgcolor: "rgba(0,0,0,0)",
    font: { color: "#d4d4d4" },
};

const N_MAX = 1000;            // memory grows as 2^n per instance
const SEED = 1234;

const nInput = $("#qbits-number");
const nOutput = $("#qbits-number-output");
const pInput = $("#p-measure");
const pOutput = $("#p-measure-output");
const instInput = $("#nof-instances");
const instOutput = $("#nof-instances-output");
const playPauseButton = $("#play-pause-button");

function currentParams() {
    return {
        n: Math.min(Math.max(parseInt(nInput.val()), 2), N_MAX),
        p: parseFloat(pInput.val()),
        inst: Math.max(parseInt(instInput.val()), 1),
    };
}

function rebuild() {
    const { n, p, inst } = currentParams();
    if (sim) sim.delete();               // embind objects are not garbage collected
    sim = new Module.Simulation(n, p, inst, SEED);
    series = [];
}

function scheduleRebuild() {
    clearTimeout(rebuildTimer);
    rebuildTimer = setTimeout(() => { if (sim) rebuild(); }, 200);
}

function set_qbit_number(v) {
    nOutput.text(v);
    scheduleRebuild();
}

function set_instances(v) {
    instOutput.text(v);
    scheduleRebuild();
}

function set_p_measure(v) {
    pOutput.text(v);
    if (!sim) return;
    sim.set_p_measure(parseFloat(v));    // same states keep evolving
}

function reset() {
    if (!sim) return;
    sim.reset();
    series = [];
}

function quench() {
    if (!sim) return;
    sim.quench();
}

function play_pause() {
    isPaused = !isPaused;
    playPauseButton.text(isPaused ? "play_arrow" : "pause");
}

function loop() {
    requestAnimationFrame(loop);
    if (!isPaused && sim) {
        sim.step();
        sim.step();                       // two layers = one full brickwork period
        series.push(sim.mean_entropy());
        Plotly.react("plot", [{x: series.map((_, i) => i + 1), y: series, mode: "lines+markers" }], {
            xaxis: { title: "time step" },
            yaxis: { title: "mean S" },
            paper_bgcolor: "rgba(0,0,0,0)",
            plot_bgcolor: "rgba(0,0,0,0)",
            font: { color: "#d4d4d4" },
        });
    }
}

Module.onRuntimeInitialized = () => {
    nInput.val(100);        nOutput.text(100);
    pInput.val(0.0);       pOutput.text(0.0);
    instInput.val(100);      instOutput.text(100);

    rebuild();
    requestAnimationFrame(loop);
    console.log("WASM Module Loaded");
};