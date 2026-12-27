// ---------- plot settings ----------
const axisStyle = {
    showline: true,
    mirror: true,
    linecolor: "#525252",
    gridcolor: "#333333",
    zeroline: false,
    ticks: "outside",
    tickcolor: "#525252",
};

const layout = {
    xaxis: { ...axisStyle, title: { text: "time step" } },
    yaxis: { ...axisStyle, title: { text: "mean entanglement entropy S" }, rangemode: "tozero" },
    paper_bgcolor: "rgba(0,0,0,0)",
    plot_bgcolor: "#1f1f1f",
    font: { family: "Inter, sans-serif", color: "#d4d4d4", size: 13 },
    margin: { l: 70, r: 20, t: 20, b: 60 },
    uirevision: "keep",
};

const config = { responsive: true, displayModeBar: false };

// ---------- page elements ----------
const nInput = $("#qbits-number");
const nOutput = $("#qbits-number-output");
const pInput = $("#p-measure");
const pOutput = $("#p-measure-output");
const instInput = $("#nof-instances");
const instOutput = $("#nof-instances-output");
const rateInput = $("#rate");
const rateOutput = $("#rate-output");
const playPauseButton = $("#play-pause-button");


const worker = new Worker("js/worker.js");
let series = [0.0], gen = 0, dirty = false, isPaused = false, rebuildTimer = null, rateTimer = null;

worker.onmessage = ({ data }) => {
    if (data.gen !== gen) return;
    series.push(data.S);
    dirty = true;
};


function rebuild() {
    series = [0.0];
    dirty = true;
    worker.postMessage({ type: "rebuild", gen: ++gen, params: {
        n: parseInt(nInput.val()),
        p: parseFloat(pInput.val()),
        inst: parseInt(instInput.val()),
    }});
}

function scheduleRebuild() {
    clearTimeout(rebuildTimer);
    rebuildTimer = setTimeout(rebuild, 200);
}

function set_qbit_number(v) { nOutput.text(v); scheduleRebuild(); }
function set_instances(v)   { instOutput.text(v); scheduleRebuild(); }


function setRate() {
    worker.postMessage({ type: "rate", rate: parseFloat(rateInput.val()) });
} 


function scheduleSetRate() {
    clearTimeout(rateTimer);
    rateTimer = setTimeout(setRate, 200);
}


function set_rate(v) { rateOutput.text(v); scheduleSetRate(); }

function set_p_measure(v) {
    pOutput.text(v);
    worker.postMessage({ type: "p", p: parseFloat(v) });
}

function reset() {
    series = [0.0];
    dirty = true;
    worker.postMessage({ type: "reset", gen: ++gen });
}

function quench() {
    series.push(0.0);
    worker.postMessage({ type: "quench" });
}

function play_pause() {
    isPaused = !isPaused;
    playPauseButton.text(isPaused ? "play_arrow" : "pause");
    worker.postMessage({ type: "pause", paused: isPaused });
}


function draw() {
    requestAnimationFrame(draw);
    if (!dirty) return;
    dirty = false;
    Plotly.react("plot", [{
        x: series.map((_, i) => i),
        y: series,
        mode: "lines",
        line: { color: "#22d3ee", width: 2 },
    }], layout, config);
}

// ---------- start ----------
nInput.val(100);    nOutput.text(100);
pInput.val(0);      pOutput.text(0);
instInput.val(100); instOutput.text(100);
rateInput.val(1); rateOutput.text(1);
setRate();
rebuild();
draw();