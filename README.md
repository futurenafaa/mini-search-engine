# C++17 Mini Search Engine

A simple search engine I built from scratch in **C++17** using only the standard library—no external dependencies. It reads `.txt` and `.md` files from a folder, indexes every word in memory, and ranks search results by relevance using **TF-IDF**.

I built this project to get hands-on practice with C++17, inverted indexes, text ranking, and basic performance benchmarking.

## What It Does
- **Cleans text:** Converts words to lowercase and removes punctuation.
- **Builds an inverted index:** Maps each word to the documents it appears in and how often (`word -> {doc_id -> count}`).
- **Ranks results with TF-IDF:** Gives higher scores to documents that match your search words more often—especially for rarer words across the folder.
- **Interactive CLI menu:** Search documents, check index stats, run a speed benchmark, or switch folders without restarting.
- **Built-in timing:** Uses `std::chrono` to measure how long indexing and each query take.

## Benchmarks
Tested on a **2019 MacBook Pro** (compiled with `clang++ -std=c++17 -O2`) using **550 generated `.txt` files** (`13,200` total words, `572` unique words):

| Metric | Result |
| :--- | :--- |
| Indexing time (550 docs) | **165.687 ms** |
| `"search engine"` (550 matches) | 0.8733 ms |
| `"fast ranking algorithm"` (550 matches) | 0.1022 ms |
| `"document index performance"` (550 matches) | 0.1178 ms |
| `"cpp memory map"` (550 matches) | 0.0800 ms |
| `"information retrieval"` (550 matches) | 0.0847 ms |
| **Average query time** | **0.2516 ms** |

## How to Build & Run
```bash
clang++ -std=c++17 -Wall -Wextra -O2 src/main.cpp -o search_engine
./search_engine
```

If you're using VS Code, you can also press **Cmd + Shift + B** to compile using the included build task.
