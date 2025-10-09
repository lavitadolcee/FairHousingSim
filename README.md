# FairHousingSim  
*A simulation of Israel’s real-world “Price for the Tenant” housing lottery — engineered for fairness, performance, and clarity.*

---

## Overview  
**FairHousingSim** is a C-based simulation inspired by the **real government “Price for the Tenant” (מחיר למשתכן)** housing allocation program in Israel.  
The system models how candidates apply for subsidized apartments, how cities define availability ranges, and how lotteries are conducted under fairness and priority constraints.

Built as part of an academic project, this simulator demonstrates **modular system design, efficient data structures, and reproducible logic** — bridging theoretical computer science with real-world social systems.

---

## Core Features
- **Realistic Scenario Modeling** – candidates, cities, and apartments modeled after real-world parameters.  
- **Dynamic Range System** – automatic range computation for cities (price bands, capacity, applicant grouping).  
- **Enum-based Architecture** – type-safe identifiers for cities, states, and events to improve clarity and maintainability.  
- **Efficient Linked Lists** – for fast insertions, deletions, and sorting operations across candidate and apartment pools.  
- **Discrete Event Simulation (DES)** – supports both batch lottery mode and event-driven simulation of candidate arrivals.  
- **Robust File Management** – CSV and binary loaders for apartments, candidates, and results; audit trail for reproducibility.  
- **Performance-Oriented Design** – optimized loops, early exits, memory safety checks, and minimal reallocations.  

---

## Architecture Overview
The project follows a **modular and layered structure**:

| Module | Responsibility |
|--------|----------------|
| `candidate.[ch]` | Loading and managing candidate data (ID, city preference, eligibility, state). |
| `apartment.[ch]` | Apartment data, availability control, and city grouping. |
| `range.[ch]` | Range calculations per city (min/max prices, capacity buckets). |
| `lottery.[ch]` | Lottery mechanism — random weighted selection with fairness validation. |
| `simulation.[ch]` | Discrete Event Simulation mode (arrival times, queue management, teller logic). |
| `utils.[ch]` | Generic helpers, sorting, and color-coded output. |
| `filemaker.[ch]` | File handling for structured CSV/BIN input/output. |

---

## Technical Highlights
- **Range System Optimization:**  
  Each city automatically computes its apartment range (min/max price, ID range, and available slots).  
  This enables O(1) lookups and avoids scanning the entire dataset each time.
  
- **Enum-Driven Logic:**  
  Cities, candidate states, and unallocation reasons are represented with enums, ensuring clear, compile-time-safe decision logic.

- **Dynamic Memory & Struct-in-Struct Design:**  
  Each `User` struct owns a dynamic array of `Habit` (or in this context — candidates own apartment lists), ensuring data encapsulation and avoiding pointer leaks.

- **Sorting by Multiple Criteria:**  
  Uses layered comparisons (city → range → candidate ID) to maintain deterministic, fair allocation.

- **Efficient Linked List Traversal:**  
  All traversals use minimal pointer reassignments and early breaks to optimize speed in simulations with hundreds of entities.

---

## Simulation Modes
### 1. **Lottery Mode**
Runs a single fair draw per city — all candidates participate, allocations are stored, and fairness metrics are calculated.

### 2. **DES Mode (Discrete Event Simulation)**
Simulates arrivals over time. Each candidate event triggers:
- Queue updates  
- Teller availability check  
- Allocation attempt (via `try_allocate()`)  
- Logging of allocation/unallocation events  

This mode visualizes how timing and concurrency affect fairness.

---

## Outputs
- **`summary.csv`** – list of allocated candidates per city, with fairness notes.  
- **`lo**

