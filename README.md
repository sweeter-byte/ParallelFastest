# Speeding up FaSTest: Parallel Cardinality Estimation of Subgraph Matching

This repository contains the official source code accompanying the paper:

Maoyin Ran, Xinyi Fu, and Zhaokang Wang. "Speeding up FaSTest: Parallel
Cardinality Estimation of Subgraph Matching". In *Proceedings of the 9th
International Joint Conference on APWeb-WAIM*, edited by Jiajia Li, Richard
Chbeir, Lei Li, Chuanyu Zong, Yanfeng Zhang, and Mengxuan Zhang, pages 631-647.
Springer Nature Singapore, Singapore. DOI:
https://doi.org/10.1007/978-981-95-5640-3_40

The implementation is written in C++20 and builds the `Fastest` executable for
subgraph cardinality estimation with parallel preprocessing and filtering
components.

## Citation

If you use this code in your research, please cite the paper:

```bibtex
@inproceedings{ran_fastest_parallel,
  author    = {Maoyin Ran and Xinyi Fu and Zhaokang Wang},
  title     = {Speeding up FaSTest: Parallel Cardinality Estimation of Subgraph Matching},
  booktitle = {Proceedings of the 9th International Joint Conference on APWeb-WAIM},
  pages     = {631--647},
  publisher = {Springer Nature Singapore},
  doi       = {10.1007/978-981-95-5640-3_40}
}
```

## Overview

This codebase includes:

- graph loading and preprocessing
- candidate-space construction and refinement
- tree-based and graph-based sampling
- optional triangle and four-cycle structural filtering
- OpenMP and TBB based parallel components used in the paper implementation

## Requirements

The current source tree requires:

- CMake 3.21 or newer
- a C++20 compiler
- OpenMP
- Boost (`system`, `filesystem`)
- GSL
- oneTBB / TBB

The code has been validated locally with GCC 13 and CMake 3.22.

## Build

```sh
cmake -S . -B build
cmake --build build -j
```

The executable will be generated as:

```sh
build/Fastest
```

## Data Preparation

The runtime expects datasets under `dataset/<name>/` with the following layout:

```text
dataset/
  yeast/
    yeast.graph
    yeast_ans.txt
    query_graph/
      query_dense_4_1.graph
      ...
```

The benchmark datasets and query graphs used by this project are not bundled as
part of the source release. They should be placed under `dataset/` using the
layout above.

The dataset organization used here is compatible with the benchmark resources
released by RapidMatch:

- https://github.com/RapidsAtHKUST/RapidMatch/

## Input Format

Graph files use the following text format:

```text
t [#Vertex] [#Edge]
v [ID] [Label] [Degree]
v [ID] [Label] [Degree]
...
e [Src] [Dst] [EdgeLabel]
```

Edge labels are optional. Missing edge labels are treated as zero.

Example:

```text
t 4 3
v 0 0 1
v 1 0 2
v 2 1 2
v 3 0 1
e 0 1
e 1 2
e 2 3
```

## Usage

The current driver supports:

- `-d <dataset>`: dataset name under `dataset/`
- `-q <path>`: text file containing query graph file names
- `-K <int>`: initial sampling budget
- `-x`: preprocess only, then exit before query evaluation
- `--threads <int>`: number of OpenMP threads
- `--STRUCTURE X`: disable structural filtering
- `--STRUCTURE 3`: enable triangle filtering
- `--STRUCTURE 4`: enable triangle and four-cycle filtering

The driver also accepts `--group_size` and `--incident_edges_size` for
compatibility with older command lines, although they are not active algorithm
knobs in the current source tree.

Important runtime note:

- dataset paths are currently resolved relative to the working directory
- the executable should therefore be run from inside the build directory unless
  the path handling in the driver is changed

Example commands:

```sh
cd build
./Fastest -d yeast
./Fastest -d yeast --STRUCTURE 3
./Fastest -d yeast --STRUCTURE 4 --threads 8
./Fastest -d yeast -x --STRUCTURE X
```

## Minimal Validation

A minimal smoke-test script is provided:

```sh
./scripts/validate_smoke.sh
```

It configures a fresh build, checks the `yeast` dataset layout, runs an
index-only test, and then runs one query as a basic end-to-end validation.

## Repository Structure

```text
driver/                 command-line entry point
lib/Base/               shared utilities
lib/DataStructure/      graph representation and configuration
lib/SpecialSubgraphs/   local triangle and four-cycle enumeration
lib/SubgraphMatching/   candidate-space construction and filtering
lib/SubgraphCounting/   estimation and sampling
scripts/                local validation helper scripts
dataset/                benchmark datasets and query graphs
```

## Reproducibility Notes

This repository is a source release for the paper implementation. It currently
includes the core code and a smoke-test script, but it does not include a full
artifact pipeline for regenerating every table or figure from the paper.

## License

This repository is licensed under `GPL-3.0-or-later`. See
[`LICENSE`](/home/ranmaoyin/parallelFastest/LICENSE) for the project notice and
[`COPYING`](/home/ranmaoyin/parallelFastest/COPYING) for the full GNU GPL v3
license text.
