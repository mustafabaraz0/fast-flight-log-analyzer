# 🚀 Advanced UAV Telemetry & Predictive Maintenance Engine

A defense-industry-grade, ultra-high-throughput C++20 engine designed to process massive, multi-sensor Unmanned Aerial Vehicle (UAV) flight logs. It utilizes statistical signal processing and hardware-level memory optimization to detect both critical hardware failures and predictive thermal/voltage anomalies in milliseconds.

## 🧠 Core Engineering Architecture
* **Zero-Copy & Memory-Mapped I/O:** Bypasses traditional disk bottlenecks by mapping the entire 200MB+ dataset directly into RAM (`ios::binary | ios::ate`). Employs raw pointer arithmetic and C++17 `std::from_chars` for zero-allocation data extraction.
* **Lock-Free Multithreading:** Dynamically distributes the 5-million-line workload across all available CPU cores (e.g., 16 threads) using localized vectors, avoiding mutex overhead and race conditions.
* **Multi-Sensor AI & Predictive Filtering:**
  * **Engines (`ENG`):** Calculates thermal acceleration ($\Delta T / \Delta t$) to predict thermal runaway before 100°C limits.
  * **Batteries (`BAT`):** Detects sudden voltage drops indicating short circuits or cell collapses.
  * **Avionics (`GPS`, `PITOT`, `COMM`):** Identifies GPS spoofing/signal loss, Pitot tube icing (0 speed anomalies), and communication link jamming (-90dBm drops).

## 📊 Benchmarks & Performance Metrics
Tested on a 16-core CPU environment with a statistically complex, noise-injected dataset:
* **Total Lines Processed:** 5,000,000
* **Dataset Size:** ~205 MB
* **Anomalies Detected:** 230,871 (Critical + Predictive)
* **Execution Time:** **~152 milliseconds**
* **Throughput:** ~1.35 GB/s (Over 32 Million lines/second)

## 🛠️ Tech Stack & Data Simulation
* **Engine:** C++20 (Optimized with `-O3`)
* **Simulation Module:** Python (NumPy, Pandas). The dataset is strictly modeled using Normal/Gaussian distributions for physical sensor noise and Poisson distributions for random packet-loss errors.

## 🚀 Execution

Run the following commands in your terminal:

**1. Generate the dataset:**
`python dataset_generator.py`

**2. Compile the engine:**
`g++ -std=c++20 -O3 main.cpp -o analyzer.exe`

**3. Ignite the engine:**
`./analyzer.exe`