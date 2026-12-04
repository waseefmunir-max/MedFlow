# MedFlow – Software Requirements

**Project:** MedFlow – Inter-Pharmacy Medicine Exchange and Demand Tracking System
**Course:** SWE 4304 Software Project Lab 1, Group 4 (Jahin 240042158, Waseef 240042148, Mahee 240042154)
**Supervisor:** Samia Nawsheen
**Version:** 0.9 (draft, open questions in §8) · 3 December 2026
**Source:** Proposal report (15 Nov 2026), sections 6–13. Section numbers like "§9.3" below point to that report.

> **How to read this.** Every requirement has an ID and is written as "The system shall …" so it can be tested.
> Lines marked **[R]** are small *refinements*: the report does not say this exactly, so we picked the simplest
> rule that fits it. Anything bigger is not decided here. It is an open question in §8.

---

## 1. Purpose and scope

MedFlow is a C++17 terminal program. Each pharmacy runs one copy (a **node**) on its own computer. All nodes share
one PostgreSQL 16 database on a host computer in the same local network (LAN). Every node also keeps a local SQLite
cache so it can keep selling when the network is down.

MedFlow has two goals (§1):

1. **Zero medicine wastage:** find batches that will expire unsold and move them to a pharmacy that can sell them.
2. **No local shortage:** estimate how many days each medicine will last and find stock elsewhere before it runs out.

### 1.1 Terms

| Term | Meaning |
|---|---|
| Node | One running copy of MedFlow for one pharmacy (`node_id`, `pharmacy_id` in `config/node.conf`). |
| Batch | A lot of one medicine with one batch code and one expiry date, held by one pharmacy. |
| Usable stock (S) | Sum of qty of the pharmacy's **non-expired** batches of a medicine. |
| Expired | A batch is expired when *today > expiry_date* (it can still be sold on its expiry date). **[R]** |
| FEFO | First Expiry, First Out: always sell from the batch that expires first (WHO TRS 1025). |
| r | Daily sales rate (§9.3): average daily sales of the last 30 days × seasonal index of the coming month. |
| D | Days of cover = S / r. |
| L, k | Supplier lead time and safety days of a pharmacy (`pharmacy.lead_time_days`, `pharmacy.safety_days`). |
| C | Target cover = 30 days. |
| t_b | Days until batch b expires. |
| NEEDY | A pharmacy whose cover of a medicine is too short: D < L + k. |
| SURPLUS | Part of a batch that the pharmacy cannot sell before it expires. |
| Online / Offline | Node can / cannot reach the PostgreSQL server. |
| Outbox | Ordered list of operations made offline, kept in SQLite until they are replayed. |
| op_id | UUID of one operation. Stored in `applied_ops` so an operation is never applied twice. |

### 1.2 Users

One kind of user: **pharmacy staff** at the node's terminal. There is no login and no roles in the semester build
(see Q9). Pharmaceutical companies do not use MedFlow directly; they receive CSV reports (F8).

---

## 2. Constraints (fixed, not negotiable for this semester)

| ID | Constraint | Source |
|---|---|---|
| CON-1 | Language C++17 with the STL; build with CMake and GCC/G++. | §7.1, §11 |
| CON-2 | Terminal (command-line) interface only. No GUI, no web page. | §7.1, §7.2 |
| CON-3 | One executable per pharmacy node. | §7.1 |
| CON-4 | One shared PostgreSQL 16 server on a host PC, accessed with libpq over the LAN. | §7.1, §11 |
| CON-5 | Local cache and outbox in SQLite 3 (amalgamation, compiled into the project). | §11 |
| CON-6 | **No internet.** Nodes talk only to the server over the LAN. Data enters/leaves only through the program or through files (CSV). | Teachers' advice |
| CON-7 | Demonstrated live on at least two computers. | §7.1, §13 |
| CON-8 | Only fictional generated data. No patient data, no prescriptions. | §7.2, §10 |
| CON-9 | Database password lives in the local `config/node.conf`, which is never committed to Git. | §13.1 |

---

## 3. Functional requirements

Each feature F1–F8 comes from the table in §8. Acceptance criteria (**AC**) say how we will test it.
UC1–UC4 are the use cases in §8, S1–S6 are the demo scenarios in §13.1.

### F1 – Medicine and batch inventory

| ID | Requirement |
|---|---|
| FR-1.1 | The system shall let the user register a medicine with name, strength, form and unit (e.g. "Napa", "500 mg", "tablet", "strip"). |
| FR-1.2 | The system shall reject a medicine whose name + strength + form already exist, and say so. **[R]** |
| FR-1.3 | The system shall list the medicine catalogue (shared by all pharmacies), searchable by name. |
| FR-1.4 | The system shall let the user receive stock for the node's own pharmacy by entering medicine, batch code, quantity and expiry date. |
| FR-1.5 | The system shall reject a receipt whose quantity is not a positive whole number, or whose expiry date is invalid or already past. **[R]** |
| FR-1.6 | If the same batch code of the same medicine already exists at this pharmacy with the same expiry date, the system shall add the quantity to it; if the expiry date differs, it shall reject the receipt. **[R]** |
| FR-1.7 | Every receipt shall create one `RECEIVE` row in `stock_movement` with time and op_id, in the same transaction as the batch change. |
| FR-1.8 | The system shall show stock per pharmacy: for each medicine, total usable stock and its batches (code, expiry date, qty, days left) in FEFO order. Other pharmacies' stock is read-only. |
| FR-1.9 | All catalogue and stock data shall be stored in the shared database and be the same after the program is closed and started again. |

**AC-F1:** (a) Register "Napa 500 mg tablet" twice → second attempt is refused. (b) Receive 100 strips of batch NAP-1101,
quit, restart → batch still shows 100 strips (W3 check "catalogue saved and reloaded"). (c) Receive qty 0, −5, "abc" or
an expiry of yesterday → refused with a message, nothing written. (d) Every receipt has a matching `RECEIVE` movement.

### F2 – FEFO sales

| ID | Requirement |
|---|---|
| FR-2.1 | The system shall let the user sell a quantity of a medicine from the node's own pharmacy. |
| FR-2.2 | The system shall take the quantity from the usable batches with the earliest expiry date first, moving to the next batch when one runs out. |
| FR-2.3 | The system shall never sell from an expired batch. |
| FR-2.4 | If the quantity is larger than usable stock, the system shall refuse the whole sale, change nothing, and show the usable quantity. **[R]** (no partial sales) |
| FR-2.5 | Each batch touched by a sale shall get one `SALE` row in `stock_movement`; the whole sale is one transaction (all rows or none). |
| FR-2.6 | After a sale, the system shall show which batches were used and how much was taken from each. |

**AC-F2 (W4 unit tests):** Pharmacy has X (expires in 10 days, 5 strips), Y (30 days, 10 strips), Z (expired yesterday, 50 strips).
(a) Sell 8 → X = 0, Y = 7, Z = 50; two `SALE` rows (5 from X, 3 from Y). (b) Sell 20 → refused ("only 15 usable"), nothing changes.
(c) Force an error in the middle of a sale → rollback, stock unchanged.

### F3 – Expiry and low-stock alerts

| ID | Requirement |
|---|---|
| FR-3.1 | The system shall list the pharmacy's **expired** batches that still have stock, with medicine, batch code, expiry date and qty. |
| FR-3.2 | The system shall list **near-expiry** batches: expiry within N days, where N is set in `node.conf` (`near_expiry_days`, default 60). **[R]** (where N lives) |
| FR-3.3 | The system shall list **low-stock** medicines: those with r > 0 and D < L + k (the same rule as NEEDY in F5). **[R]** (report does not define low-stock; see Q3) |
| FR-3.4 | Every alert line shall show its reason, e.g. `LOW: 2.5 days of cover < lead time 5 + safety 2`, `NEAR EXPIRY: AMX-0925 expires in 45 days`. |
| FR-3.5 | The system shall show the number of alerts of each kind when the node starts. **[R]** |

**AC-F3 (W5 single-node demo):** Using the dev seed data: AMX-0925 (45 days) appears as near-expiry with N = 60 and does not with N = 30;
a batch with yesterday's date appears as expired; Pharmacy B's Amoxicillin appears as LOW once sales history gives r = 8.

### F4 – Days of cover and seasonal demand

| ID | Requirement |
|---|---|
| FR-4.1 | The system shall compute the base daily rate of a medicine at a pharmacy as (total `SALE` qty in the last 30 calendar days) ÷ 30. **[R]** (always divide by 30) |
| FR-4.2 | The system shall compute the seasonal index of month M as (average sales in month M over past years) ÷ (average monthly sales over all months). If less than 12 months of history exist, the index is 1. |
| FR-4.3 | The system shall compute r = base rate × seasonal index of the coming month (the next calendar month). (see Q4) |
| FR-4.4 | The system shall compute D = S ÷ r, shown with one decimal. If r = 0 it shall show "no recent sales" and never divide by zero. |
| FR-4.5 | The system shall show the top N medicines by season (by sales qty). (see Q5 for what a "season" is) |
| FR-4.6 | The system shall show a month-by-month demand table: for each medicine, sales qty and seasonal index for each of the 12 months. |

**AC-F4:** (a) **UC2:** history gives paracetamol an August index of 1.8; on 20 July, base rate 30/day, S = 400 →
plain cover 13.3 days, adjusted rate 54/day, adjusted cover **7.4 days**. (b) With only 6 months of history, every index = 1.
(c) A medicine with no sales in 30 days shows "no recent sales". (d) W6: cover for 3 sample pharmacies matches a hand calculation in a spreadsheet.

### F5 – Surplus and shortage detection

Rules from §9.3, for medicine m at pharmacy p.

| ID | Requirement |
|---|---|
| FR-5.1 | The system shall mark pharmacy p NEEDY for medicine m when r > 0 and D < L + k. |
| FR-5.2 | For a NEEDY pharmacy, the system shall compute need = ceil(r × C) − S, with C = 30. |
| FR-5.3 | The system shall walk p's usable batches of m in FEFO order and compute for each batch b: sellable_b = max(0, r × t_b − stock in earlier-expiring batches), and surplus_b = max(0, qty_b − floor(sellable_b)). **[R]** (outer max(0, …) and the floor are added so surplus is never negative and is a whole number) |
| FR-5.4 | If r = 0, the pharmacy shall never be NEEDY for m, and its batches can be SURPLUS (sellable = 0). |
| FR-5.5 | Expired batches shall never count as SURPLUS (they are waste, shown in F3/F8). |
| FR-5.6 | The user shall be able to run an "exchange scan" from the menu; it lists all NEEDY (pharmacy, medicine, D, need) and SURPLUS (pharmacy, batch, surplus qty) results with the numbers used. |

**AC-F5 (UC1 steps 1–2, W11 check "UC1 numbers reproduced"):** A: 300 strips of AMX-0925, t_b = 45, r = 2 →
sellable 90, **surplus 210**. B: S = 20, r = 8, L = 5, k = 2 → D = 2.5 < 7 → **NEEDY**, need = 240 − 20 = **220**.
A pharmacy with r = 0 is never listed as NEEDY.

### F6 – Inter-pharmacy exchange

| ID | Requirement |
|---|---|
| FR-6.1 | For a NEEDY pharmacy p and a SURPLUS batch b at another pharmacy, the system shall compute q = min(need_p, surplus_b, floor(r_p × (t_b − transit − 7))). Transit = 1 day, set in `node.conf`. **[R]** (UC1 uses 1; the schema has no field for it) |
| FR-6.2 | The system shall never suggest a batch with t_b < 30 days, and never suggest q ≤ 0. |
| FR-6.3 | Pairing order: SURPLUS batches with the earliest expiry first; for each, NEEDY pharmacies with the lowest D first. Each pairing lowers the remaining surplus and need. **[R]** (report says "greedy" without the order) |
| FR-6.4 | The system shall save each suggestion as a `transfer_request` with status SUGGESTED, and shall not create a second open request for the same batch and receiver. **[R]** |
| FR-6.5 | Both the sender's and the receiver's terminals shall show suggestions that involve them. |
| FR-6.6 | The receiver shall be able to accept (→ ACCEPTED) or decline (→ DECLINED) a SUGGESTED request. |
| FR-6.7 | The sender shall be able to confirm or decline an ACCEPTED request. |
| FR-6.8 | On confirm, the system shall in **one** server transaction: lock the sender's batch row (`SELECT … FOR UPDATE`); check it still has ≥ q and is not expired; subtract q; add q to the receiver's batch with the **same batch code and expiry date** (create it if missing); write `TRANSFER_OUT` and `TRANSFER_IN` movements linked by `transfer_id`; set status COMPLETED; append to `change_log`; commit. |
| FR-6.9 | If the check in FR-6.8 fails, the system shall roll back everything and show e.g. `Only 0 strips left in AMX-0925 - request not completed`. (see Q7 for the request's status after this) |
| FR-6.10 | Accept, decline and confirm need the node to be online. While offline, a new transfer request is saved locally as PENDING and sent to the server on reconnect. (§13.1 step 4) |

**AC-F6:** (a) **UC1 steps 3–4:** q = min(220, 210, 8 × (45 − 1 − 7) = 296) = **210**; B accepts, A confirms → A's AMX-0925 = 90,
B's AMX-0925 = 210 with the same expiry, B's cover ≈ 29 days, two movements with the same transfer_id.
(b) **UC3 / S2:** two transfers of the last 50 strips of one batch are confirmed at the same time from two terminals →
exactly one completes; the other shows the "Only 0 strips left" message; batch qty never < 0.
(c) A batch with 25 days left is never suggested. (d) Running the scan twice does not duplicate suggestions.

### F7 – Live sync and offline mode

| ID | Requirement |
|---|---|
| FR-7.1 | Every online write shall run as one transaction: BEGIN → insert op_id into `applied_ops` → lock affected batch rows → check qty and version → update (version + 1) → append `change_log` → COMMIT → `NOTIFY stock_changed` with the change id. |
| FR-7.2 | Each node shall run a background listener thread with its own server connection that LISTENs on `stock_changed` and puts notices in a thread-safe queue. |
| FR-7.3 | Before every menu prompt, the system shall print waiting notices, e.g. `[SYNC] Pharmacy B: Napa 500 mg -20 (now 80)`. |
| FR-7.4 | The system shall have a "watch" screen that refreshes stock automatically when notices arrive. |
| FR-7.5 | A failed query or bad connection status shall switch the node to OFFLINE and show `OFFLINE - data as of HH:MM, N operation(s) waiting`. |
| FR-7.6 | Offline, reads shall come from the SQLite cache. |
| FR-7.7 | Offline, sales and receipts of the node's **own** stock shall be applied to the cache and added to the outbox, each with a new op_id. Catalogue changes are blocked offline. **[R]** (see Q8) |
| FR-7.8 | A background thread shall retry the server connection every 5 seconds while offline. |
| FR-7.9 | On reconnect, the system shall replay the outbox **in order** through the normal online path (FR-7.1). An op_id already in `applied_ops` shall be skipped. |
| FR-7.10 | An operation that fails validation during replay (e.g. not enough stock) shall not be applied; it shall be kept as a **conflict** and shown to the user for review. |
| FR-7.11 | After replay, the system shall pull every `change_log` row newer than the last seen id, refresh the cache, and print `Synced N operation(s), M conflict(s)`. |
| FR-7.12 | The outbox and cache shall survive closing the program. If the server is unreachable at start-up and a cache exists, the node shall start in OFFLINE mode. **[R]** |

**AC-F7:** (a) **S1:** B sells 20 Napa → A prints the `[SYNC]` line within about 1 s. (b) **UC4 / S3–S4:** unplug B, B sells 5 →
B shows OFFLINE banner with "1 operation waiting", A unchanged; plug back in → within 5 s B prints `Synced 1 operation, 0 conflicts`,
A prints the notice, both show the same stock (W9 "unplug / replug test"). (c) **S5:** an offline sale that no longer fits the server
stock is shown as a conflict, not applied (see Q6). (d) **S6:** replaying the same outbox twice changes nothing the second time.

### F8 – Reports and CSV export

| ID | Requirement |
|---|---|
| FR-8.1 | **Stock summary:** per medicine at the pharmacy: usable qty, near-expiry qty, expired qty, days of cover, status (OK / LOW / SURPLUS). Shown in the terminal and exportable as CSV. |
| FR-8.2 | **Wastage rescued:** list of COMPLETED transfers (date, medicine, batch, from, to, qty) and total units rescued. Units rescued = qty of COMPLETED transfers. |
| FR-8.3 | **Seasonal demand report for companies:** CSV of sales qty and seasonal index by medicine × month (and zone, see Q10), summed over pharmacies, with **no pharmacy names** (anonymised). |
| FR-8.4 | **Expired unsold:** qty per medicine still sitting in expired batches ("which products expire unsold", §4). |
| FR-8.5 | CSV files shall be UTF-8, comma-separated, with a header row, written to a local folder (`exports/`, configurable). **[R]** |

**AC-F8 (W13 check):** every CSV opens correctly in LibreOffice Calc / Excel; totals match the terminal view;
the company report contains no pharmacy name; after UC1, the rescued report shows 210 units.

### Supporting tools (not features, but in the timeline)

| ID | Requirement |
|---|---|
| ST-1 | A connection-test tool shall connect from Computer 2 to the server on Computer 1 and print success or the exact error (W2). *(already in the scaffold: `medflow_conn_test`)* |
| ST-2 | A sample-data generator shall create 12 months of sales for 3 pharmacies with seasonal patterns (e.g. paracetamol peak in August) (W6). |
| ST-3 | SQL scripts shall create the schema (`sql/01_schema.sql`) and load dev data (`sql/02_seed_dev.sql`). Pharmacies are created by these scripts, not from the menu. **[R]** |

---

## 4. Non-functional requirements

| ID | Category | Requirement | How we check |
|---|---|---|---|
| NFR-1 | Performance | A `[SYNC]` notice appears on other nodes within ~1 s of a commit on the LAN. | S1 on 2 PCs |
| NFR-2 | Performance | Reconnect is detected within 5 s of the network coming back. | UC4 / S4 |
| NFR-3 | Performance | Menu actions and the exchange scan finish in under 2 s with the sample data (3 pharmacies, 12 months). **[R]** (number is ours) | Time it in W14 |
| NFR-4 | Concurrency | Stock never goes negative and no unit is counted twice, even with two terminals writing at once (row locks + `CHECK qty >= 0`). | W10 stress test, UC3 |
| NFR-5 | Reliability | Every write is all-or-nothing (one transaction). A crash mid-operation leaves no half-done change. | Rollback unit tests |
| NFR-6 | Reliability | Replaying an operation twice has no effect (op_id in `applied_ops`). | S6 |
| NFR-7 | Availability | Sales and receipts keep working when the server is unreachable. | UC4 |
| NFR-8 | Traceability | Every receipt, sale and transfer is logged with batch code, expiry, qty, time and op_id. | Check `stock_movement` after tests |
| NFR-9 | Portability | Builds and runs on Ubuntu (g++) and Windows (MSYS2 UCRT64 g++) with the same CMake files, C++17, warnings on (`-Wall -Wextra`), no warnings. | Build on both before W5 and W12 |
| NFR-10 | Usability | Numbered menus; every bad input gives a clear message and asks again; the program never crashes on bad input. | Manual test list in W14 |
| NFR-11 | Usability | Always visible online/offline state (banner) and "data as of" time when offline. | UC4 |
| NFR-12 | Security | Server accepts connections only from the LAN subnet with password auth; credentials only in the git-ignored `node.conf`. | `pg_hba.conf` check, `git grep` for passwords |
| NFR-13 | Privacy | No patient identity or prescription data is stored; company reports are aggregated with no pharmacy names. | Schema review, FR-8.3 test |
| NFR-14 | Maintainability | Three layers (TerminalUI → services → repositories). Services use only the abstract `IRepository`, so the same code runs on `PgRepository` and `SqliteRepository`. | Code review |
| NFR-15 | Resources | Runs on an old/low-cost PC: no GUI framework, no cloud service. | Demo PCs |
| NFR-16 | Testability | Core rules (FEFO, cover, seasonal index, surplus, transfer qty) have automated tests run by `ctest`. | CI-free `ctest` run |

---

## 5. Assumptions

1. One node per pharmacy (or more, if Q1 is accepted). A pharmacy's stock rows are changed only by its own node(s), except during a transfer (online only).
2. The server PC is on during the demo and is the single source of truth.
3. The computers' clocks are set correctly by hand (no internet time). Offline sale times and expiry checks use the local clock.
4. Quantities are whole units (strips, bottles) as set by `medicine.unit`; no half strips.
5. Lead time L and safety days k are stored per pharmacy (`lead_time_days`, `safety_days`), not per medicine.
6. Demo uses 2 PCs. Scenarios needing 3 pharmacies (UC3) run two nodes on one PC with two config files.
7. Staff make the final decision; every suggestion is advice (§7.2).

## 6. Out of scope (from §7.2 and §7.3)

- GUI, web or mobile app; cloud hosting; anything over the internet.
- Delivery, pricing or payment between pharmacies; cold-chain or quality checks.
- Regulatory (DGDA) compliance.
- Real pharmacy data, patient data, prescriptions.
- Predicting outbreaks or supply shocks; forecasting beyond averages × seasonal index.
- Many servers / conflict-free replication; testing with hundreds of nodes.
- Customer behaviour tracking; integration with company systems or eLMIS.
- User accounts and roles (unless Q9 says otherwise).

---

## 7. Traceability

| Feature | Requirements | Use case / demo | Built in week | Checked in week |
|---|---|---|---|---|
| F1 Inventory | FR-1.1 – 1.9 | UC1 (data) | W3 (catalogue), W4 (receipt) | W3 "catalogue saved and reloaded" |
| F2 FEFO sales | FR-2.1 – 2.6 | UC4 (the sale) | W4 | W4 "FEFO unit tests pass" |
| F3 Alerts | FR-3.1 – 3.5 | UC2 (alert) | W5 | W5 ★ single-node demo |
| F4 Cover + season | FR-4.1 – 4.6 | UC1, UC2 | W6, W7 | W6 "cover matches hand calc", W7 "seasonal report output" |
| F5 Detection | FR-5.1 – 5.6 | UC1 steps 1–2 | W11 | W11 "UC1 numbers reproduced" |
| F6 Exchange | FR-6.1 – 6.10 | UC1 steps 3–4, UC3, S2 | W11, W12 | W12 ★ integrated build |
| F7 Sync + offline | FR-7.1 – 7.12 | UC3, UC4, S1, S3–S6 | W8, W9, W10 | W8 ★ live sync, W9 unplug test, W10 stress test |
| F8 Reports | FR-8.1 – 8.5 | UC1 (rescued), UC2 (season report) | W7, W13 | W13 "reports open in a spreadsheet" |
| Tools | ST-1 – ST-3 | – | W2, W6 | W2 ★ two-PC connection |
| All | NFR-1 – 16 | UC1–UC4, S1–S6 | – | W14 system test log |

---

## 8. Open questions (gaps or contradictions found in the report)

Each has a **suggested answer**. Until the team decides, the requirements above follow the suggestion.

| # | Problem | Suggested answer |
|---|---|---|
| Q1 | **S5 can't happen as written.** S5 says B's batch is "transferred away online" while B is offline. But a transfer needs the sender (B) to confirm, and confirming needs B online (§13.1). | Allow **two counters (nodes) for one pharmacy**: `node.conf` already has separate `node_id` and `pharmacy_id`. S5 becomes: counter B1 is offline and sells 5 strips; counter B2 (online) sells the last strips of the same batch; on reconnect B1's sale fails validation → conflict. Realistic (big pharmacies have 2 counters) and no rule broken. Assumption 1 then reads "one *or more* nodes per pharmacy". |
| Q2 | **UC1 says "7 safety"** in step 3, but safety k = 2 in step 2. The 7 in the transfer formula is a separate fixed "sell-by margin", not k. | Keep both, name them differently: `safety_days` (k = 2) and `SELL_BY_MARGIN_DAYS = 7`. Fix the wording in the final report. |
| Q3 | **"Low-stock" (F3) is never defined.** | Low-stock = the NEEDY rule (D < L + k). One rule, less confusion. |
| Q4 | **UC2 doesn't actually trigger an alert with UC1's numbers.** Adjusted cover 7.4 days is *not* < L + k = 5 + 2 = 7. | Give the UC2 pharmacy L = 7 (so 7.4 < 9), or show UC2 as "cover dropped from 13.3 to 7.4" without claiming an alert. Also confirm "coming month" = next calendar month. |
| Q5 | **"Season" is not defined** for "top medicines by season". | Use calendar months for the table, plus 3 named seasons in a config file: Summer (Mar–May), Monsoon (Jun–Sep), Winter (Nov–Feb). Oct goes with Monsoon or is left alone (team decides). |
| Q6 | **What is a conflict, exactly?** The report checks "quantity and version". For an offline sale of your own stock, a version mismatch alone (e.g. a transfer *in* added stock) is not a real problem. | Replay of a sale/receipt is a conflict only if the batch is gone, expired at the time of sale, or has too little qty. Version is used only for online edits. The user can then *discard* the conflicted op or *re-enter* it against another batch. |
| Q7 | After a failed confirm (UC3), what happens to the losing request? | Set it to DECLINED automatically with the reason, so it doesn't sit forever as ACCEPTED. |
| Q8 | Can the catalogue (new medicines) be changed offline? The report only mentions sales and receipts. | No: block it offline. The catalogue is shared, and offline inserts would clash on ids. |
| Q9 | **No login at all.** Anyone at a node's PC can act as that pharmacy. Teachers may ask about it. | Keep no login for SPL-1 (it's in out-of-scope), but say it clearly in the report. Optional later: one PIN per node. |
| Q10 | The company report should show "which areas need more stock" (UC2), but if each zone has only one pharmacy, a zone *is* a pharmacy, so it is not really anonymous. | Report by zone only when a zone has ≥ 2 pharmacies; otherwise merge into "Other". Or drop zone from the report. |
| Q11 | Is the seasonal index per (medicine, pharmacy) or per medicine over all pharmacies? | Per medicine over all pharmacies: more data, more stable; the base rate is still per pharmacy. |
| Q12 | **CSV import** is allowed by the teachers but is not in the report. Do we want it (e.g. load the catalogue or a supplier delivery from a CSV)? | Not now. Add only if there is time after W13. Keeps scope fixed. |
| Q13 | Transit days (UC1 uses 1) has no place in the schema. | A constant in `node.conf` (`transit_days = 1`). Not per pharmacy pair. |

---

## 9. Change log

| Version | Date | Change |
|---|---|---|
| 0.9 | 3 Dec 2026 | First draft from the proposal report; open questions Q1–Q13. |
| 1.0 | – | After the team answers §8. |
