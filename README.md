# MedFlow 💊

**Inter-pharmacy medicine exchange and demand tracking system**
*Towards zero medicine wastage and no local shortage.*

MedFlow is a C++17 terminal application that connects the medicine stocks of several
pharmacies into one shared, synchronised database. Each pharmacy runs its own MedFlow
node. The nodes record stock batch by batch and watch every batch's expiry date, so the
system can see what one pharmacy cannot see alone: **a batch about to expire on one shelf
is exactly what another pharmacy is about to run out of.**

> Software Project Lab 1 (SPL-1) · Department of CSE, Islamic University of Technology (IUT)

---

## The problem

In Bangladesh, a lot of medicine never reaches a patient because it expires on the wrong shelf.

- Consumer-rights drives found expired drugs at about **93%** of 200 Dhaka pharmacies checked (2018–19).
- DGDA mobile courts destroyed expired medicine worth **Tk 36.4 crore** in 2019, and another **Tk 30 crore** in 2020.
- At the same time, other pharmacies and patients face **shortages of the same medicines**.

Each pharmacy manages its stock alone. A pharmacy with too much of a medicine cannot see the
pharmacy two kilometres away that is running out, and neither can see how demand changes
with the season. Existing tools (paper registers, single-shop POS software, the government
eLMIS) don't let pharmacies match surplus to need **before** the medicine expires.

## How MedFlow solves it

MedFlow turns many isolated stocks into one shared view and acts on it with three simple,
explainable rules:

1. **Sell the right batch.** Every sale comes from the batch that expires first
   (**FEFO**, First Expiry First Out). Expired batches can never be sold.
2. **Know how long stock will last.** For each medicine at each pharmacy, MedFlow computes the
   daily sales rate, adjusts it with a **seasonal index** learned from past sales, and estimates
   the **days of cover**.
3. **Move stock before it expires or runs out.** A pharmacy that will run out before its next
   supplier delivery is marked **NEEDY**. A batch that can't be sold before expiry is marked
   **SURPLUS**. MedFlow pairs them and suggests a **transfer** that both pharmacies confirm.

## Key features

| ID | Feature | What it does |
|----|---------|--------------|
| F1 | Medicine & batch inventory | Register medicines, receive stock by batch code, quantity and expiry date |
| F2 | FEFO sales | Sell from the earliest-expiring usable batches; every movement is logged |
| F3 | Expiry & low-stock alerts | List expired, near-expiry (e.g. 60 days) and low-stock items with the reason |
| F4 | Days of cover & seasonal demand | Daily rate × seasonal index, days of cover, top medicines by season |
| F5 | Surplus & shortage detection | Mark NEEDY pharmacies and SURPLUS batches |
| F6 | Inter-pharmacy exchange | Suggest transfers; receiver accepts, sender confirms; stock moves atomically |
| F7 | Live sync & offline mode | Instant `[SYNC]` notices on other nodes; offline cache, outbox and replay |
| F8 | Reports & CSV export | Stock summary, wastage rescued, seasonal demand report for companies |

## Architecture

```mermaid
flowchart LR
    subgraph PC1["Computer 1"]
        PG[("PostgreSQL server<br/>shared database")]
        A["MedFlow node<br/>Pharmacy A"]
        CA[("SQLite cache")]
    end
    subgraph PC2["Computer 2"]
        B["MedFlow node<br/>Pharmacy B"]
        CB[("SQLite cache")]
    end
    A <-->|libpq| PG
    B <-->|"libpq over LAN"| PG
    A --- CA
    B --- CB
    PG -. "NOTIFY stock_changed" .-> A
    PG -. "NOTIFY stock_changed" .-> B
```

- **One shared PostgreSQL database** on a host computer, reachable over the **local network only**.
- **Every write is one transaction**, with row locks (`SELECT ... FOR UPDATE`) so stock never goes
  negative and no unit is counted twice, even when two pharmacies grab the same batch at once.
- **Live updates** through PostgreSQL `LISTEN/NOTIFY`: a background thread on each node prints
  `[SYNC]` notices as soon as another pharmacy changes stock.
- **Offline mode:** if the network drops, the node keeps selling from its local SQLite cache and
  stores operations in an outbox. On reconnect it replays them safely (each operation has a
  unique ID, so nothing is applied twice) and reports any conflicts.
- **Layered OOP design:** terminal UI → services (`InventoryService`, `DemandAnalyzer`,
  `ExchangeMatcher`, `SyncManager`) → repositories. `IRepository` is an abstract interface with
  `PgRepository` (server) and `SqliteRepository` (offline cache) behind it.

No internet is used. Data goes in and out only over the LAN and through CSV files.

## Example: rescuing a near-expiry batch

Pharmacy A (Mirpur) has 300 strips of Amoxicillin 500 mg expiring in 45 days and sells about
2 a day. Pharmacy B (Uttara) has 20 strips, sells 8 a day, and its supplier needs 5 days.

- A can sell only 2 × 45 = 90 strips in time → **210 strips are SURPLUS**.
- B has 20 / 8 = 2.5 days of cover, less than 5 + 2 safety days → **B is NEEDY**.
- MedFlow suggests moving **210 strips** from A to B. B accepts, A confirms, one transaction
  moves the stock. **210 strips saved from waste, and B's shortage avoided.**

## Tech stack

| Tool | Used for |
|------|----------|
| C++17 + STL | Main language: classes, polymorphism, `std::thread` / `std::mutex` |
| PostgreSQL 16 + libpq | Shared database, transactions, row locks, `LISTEN/NOTIFY` |
| SQLite 3 | Local offline cache and outbox |
| CMake + GCC | Build on Linux (Ubuntu) and Windows (MSYS2) |
| Git + GitHub | Version control, feature branches, pull requests |

## Project status

🚧 **Early development.** Planned 16-week schedule (16 Nov 2026 to 7 Mar 2027), with four
checkpoints:

- [ ] **W2** – Two-PC connection test over LAN
- [ ] **W5** – Single-node inventory demo (FEFO sales, alerts)
- [ ] **W8** – Live sync on two computers
- [ ] **W12** – Integrated build (exchange algorithm + transfers)
- [ ] **W16** – Final demonstration

## Repository layout (planned)

```
code/   C++ source, CMake build, SQL scripts, tests
doc/    proposal, presentations, reports and setup guides
```

Build and run instructions will be added together with the code.

## Limitations

- Terminal only, no graphical or web interface.
- Built for a small local network with a few nodes, not the open internet.
- Uses generated sample data only. No real pharmacy, patient or prescription data.
- Forecasts use simple averages and seasonal indexes. They are advice, not guarantees.
- Suggests and records transfers, but does not handle delivery, payment or regulatory approval.

## Team

**Group 4**

| Name | Student ID |
|------|------------|
| Md. Jahin Hossain | 240042158 |
| Waseef Munir | 240042148 |
| Mugdho Ranin Rahman Mahee | 240042154 |

**Supervisor:** Samia Nawsheen, Junior Lecturer, Department of CSE, IUT
