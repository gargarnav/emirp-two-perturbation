# A Two-Perturbation Template for Near-Repunit Emirp Search

This repository contains the mathematical paper, empirical experiments, and high-performance search pipeline for the "Two-Perturbation Template for Near-Repunit Emirp Search".

## Repository Structure

- **`paper/`**: Contains the LaTeX source code (`emirp_paper.tex`) detailing the mathematical justification, theorems, and density heuristics of the two-perturbation template.
- **`experiments/`**: Contains Python scripts used to computationally verify the structural density advantage of the two-perturbation form at small digit bounds (e.g., $n \in \{50, 75, 100\}$). Includes the full execution logs and discovered prime examples.
- **`src/`**: Houses the C++ source code for the optimized, large-scale search architecture. This pipeline utilizes a rolling modular sieve combined with PFGW Fermat tests, scaling to candidates with over 100,000 digits.
- **`data/`**: Archives the output text logs and generated candidate sets from executing the core search pipeline.
- **`tools/`**: Contains required third-party binaries and resources, specifically the PFGW distribution necessary for ultra-fast probable-prime testing.

## Building the C++ Pipeline

To build the core `emirp_search` and `validate` binaries from `src/`:

```bash
mkdir build
cd build
cmake ..
make
```

## Running the Density Experiments

The experimental density checks are self-contained Python scripts. Note that finding double-perturbation emirps at $n=100$ takes a few minutes on modern hardware using `sympy.isprime`.

```bash
cd experiments
python3 verify_density.py
```
