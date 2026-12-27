# Measurement-Induced Phase Transition Simulation

This is an interactive simulation of the [measurement-induced phase transition (MIPT)](https://doi.org/10.48550/arXiv.1901.08092).

To simulate large systems and clearly see the entanglement scaling, the simulation is limited to Clifford circuits. Two-qubit gates are drawn uniformly at random from the two-qubit Clifford group and applied to an initial product state in a brickwork pattern. After each layer of random gates, each qubit is measured in the computational basis with probability `p`.

The two-qubit Clifford group is generated from CNOT, phase, and Hadamard gates via an exhaustive breadth-first search, and its elements are applied to the qubits using a [tableau algorithm](https://doi.org/10.48550/arXiv.quant-ph/0406196).

The entanglement entropy is calculated from the rank of the tableau via Gaussian elimination.

Implementation details can be found [here](https://github.com/Skel21/monitored_dynamics).