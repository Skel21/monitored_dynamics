# Measurement-Induced Phase Transition Simulation

For efficiency and readability, written in C++ and compiled to WebAssembly using Emscripten, with javascript frontend.

**Live demo:** [https://skel21.github.io/monitored_dynamics/](https://skel21.github.io/monitored_dynamics/)

## Project structure
```
.
├── cpp
│   ├── main.cpp                   # Emscripten bindings
│   └── src
│       ├── clifford_generator.h   # Generator of the 2-qubit Clifford group
│       ├── clifford.h             # Defines the Clifford tableau, action of the gates and entropy calculation
│       ├── params.h               # Simulation parameters
│       └── trajectory.h           # Simulation of a general circuit with Haar random gates (deprecated)
├── README.md
└── web
    ├── css
    │   └── style.css
    ├── DESCRIPTION.md
    ├── index.html
    └── js
        ├── simulation.js
        └── worker.js
```
