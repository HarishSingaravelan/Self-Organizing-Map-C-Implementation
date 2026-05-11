# Self-Organizing Map — C++ Implementation

> An unsupervised neural network that clusters high-dimensional data onto a 2D grid, trained concurrently using C++ threads.

---

## What it does

A Self-Organizing Map (SOM) takes labeled, multi-dimensional data and learns to arrange a grid of "cells" so that similar inputs land near each other. After training, each cell in the grid gravitates toward a particular cluster of the input space — revealing structure in the data without supervision.

This implementation covers the full pipeline:

```
CSV file → normalize → initialize grid → train (multi-threaded) → label map
```

---

## How to build

Requires **C++17** and a compiler with `std::thread` support.

```bash
g++ -std=c++17 -pthread -O2 \
    main.cpp dataset.cpp sample.cpp cell.cpp som.cpp \
    -o som
```

---

## How to run

```bash
./som <dataset> <width> <height> <lr> <lr_schedule> <radius> <epochs> <batch_size>
```

**Concrete example with the Iris dataset:**

```bash
./som iris.csv 5 5 0.5 0.9 2 100 4
```

| Argument | What it controls |
|---|---|
| `dataset` | Path to a comma-separated file: `label,v1,v2,...` |
| `width` / `height` | Grid dimensions |
| `lr` | Starting learning rate |
| `lr_schedule` | Decay multiplier per epoch (e.g. `0.9` → shrinks 10% each epoch) |
| `radius` | Neighborhood radius around the BMU; `-1` updates every cell |
| `epochs` | Full passes through the dataset |
| `batch_size` | Max samples processed in parallel |

### Input format

One sample per line, label first:

```
setosa,5.1,3.5,1.4,0.2
versicolor,7.0,3.2,4.7,1.4
virginica,6.3,3.3,6.0,2.5
```

---

## Internals

### Data flow

```
Dataset::read_samples_from_file()
    └─ Sample(line)              ← parses "label,v1,v2,..." via istringstream

Dataset::get_statistics()        ← per-dimension mean + std
Dataset::normalize()             ← z-score: x' = (x - μ) / σ
Dataset::shuffle()               ← mt19937 RNG, seeded from random_device
```

### Training loop (per epoch)

```
reset all cell label counts
│
for each sample (up to batch_size concurrently):
│   find BMU  ──── one thread per cell, stores distances[][]
│   get neighbors within radius
│   lock neighbor cells (std::unique_lock per cell)
│   update each neighbor's weights
│
decay learning rate × lr_schedule
print label count map
```

### Math

**BMU selection** — find the cell with smallest Euclidean distance to the sample:

```
d = sqrt( Σ (cell_i − sample_i)² )
```

**Neighborhood influence** — falls off with Manhattan distance from BMU:

```
θ = 1 / 2^( |Δx| + |Δy| )
```

**Weight update** — nudge cell weights toward the sample:

```
w_i ← w_i + θ · α · (sample_i − w_i)
```

---

## File reference

```
.
├── main.cpp          Entry point; argument parsing, dataset setup, training call
├── dataset.cpp/.hxx  File I/O, normalization, statistics, shuffle
├── sample.cpp/.hxx   CSV line → (label, values[]) parser
├── cell.cpp/.hxx     One SOM node — weights, label counts, mutex
└── som.cpp/.hxx      Grid init, BMU search, neighbor logic, threaded training
```

---

## Concurrency notes

Two levels of parallelism are used:

**1. BMU search** — every cell in the grid gets its own thread to compute its distance to the current sample. Results are written to a `distances[y][x]` matrix and read sequentially after all threads join.

**2. Batch training** — up to `batch_size` samples are processed simultaneously. Before a thread can update any cell, it acquires `std::unique_lock` on each neighboring cell's mutex. This prevents two threads from writing to the same cell at the same time.

> Increasing `batch_size` speeds up training but increases lock contention on shared cells. A value between 4–16 tends to work well for mid-sized grids.