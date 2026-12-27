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


function set_params(n, inst, p, rate) {
    nInput.val(n);    nOutput.text(n);
    pInput.val(p);      pOutput.text(p);
    instInput.val(inst); instOutput.text(inst);
    rateInput.val(rate); rateOutput.text(rate);
    setRate();
    rebuild();
    draw();
}


const presets = [
    {"name": "volume law entanglement", n: 200, inst: 50, rate: 5, p: 0.05},
    {"name": "critical behavior",       n: 200, inst: 50, rate: 5, p: 0.16},
    {"name": "are law entanglement",    n: 200, inst: 50, rate: 5, p: 0.3},
]


let series = [0.0], gen = 0, dirty = false, isPaused = true, rebuildTimer = null, rateTimer = null;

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
    data_curve = [{
        x: series.map((_, i) => i),
        y: series,
        mode: "lines+markers",
        line: { color: "#22d3ee", width: 2 },
        name: "simulation",
    }];
    fit_curves = fit_all();

    Plotly.react("plot", data_curve.concat(fit_curves), layout, config);

}



function linearRegression(x, y) {
  let num = 0;
  let den = 0;

  for (let i = 0; i < x.length; i++) {
    num += x[i] * y[i];
    den += x[i] * x[i];
  }

  return num / den;
}

function average(arr) {
    return arr.reduce((a, b) => a + b) / arr.length;
}

function fit_all() {
    let pred_linear = fit_linear();
    let pred_log = fit_log();
    let pred_const = fit_const();

    return [{
        x: series.map((_, i) => i),
        y: pred_linear,
        mode: "lines",
        line: { color: "#ff2929", width: 0.75 },
        zorder: 1,
        name: "f(x)=a*x fit",
    }, {
        x: series.map((_, i) => i),
        y: pred_log,
        mode: "lines",
        line: { color: "#3dff27", width: 0.75 },
        zorder: 1,
        name: "f(x)=a*log(x) fit",
    }, {
        x: series.map((_, i) => i),
        y: pred_const,
        mode: "lines",
        line: { color: "#fff822", width: 0.75 },
        zorder: 1,
        name: "f(x)=a (constant) fit",
        visible: "legendonly",
    }];
}

function fit_linear() {
    let x = series.map((_, i) => i);
    let y = series;
    let coef = linearRegression(x, y);
    return x.map((n) => coef * n);
}

function fit_log() {
    let x = series.map((_, i) => i + 1);
    let y = series;
    let coef = linearRegression(x.map(Math.log), y);
    return x.map((n) => coef * Math.log(n));
}

function fit_const() {
    let y = series;
    return Array(y.length).fill(average(y));
}


function populatePresets() {
    const presetContainer = $("#preset-container");
    
    let html = '<select id="preset-select" class="w-full bg-gray-700 text-white p-3 rounded-lg">';
    html += '<option value="-1">-- Select a Preset --</option>';
    
    for (let i = 0; i < presets.length; i++) {
        html += `<option value="${i}">${presets[i].name}</option>`;
    }
    
    html += '</select>';

    presetContainer.html(html);
    
    $("#preset-select").on("change", function() {
        const index = parseInt($(this).val());
        if (index >= 0) {
            set_params(presets[index].n, presets[index].inst, presets[index].p, presets[index].rate)
        }
    });
}


// ---------- start ----------
populatePresets();
set_params(100, 100, 0, 3);