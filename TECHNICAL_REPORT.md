# Technical Report: School Fees Blockchain

## 1. Blockchain Data Structures

### Block Structure

Each **Block** contains:

| Field        | Description |
|--------------|-------------|
| `block_id`   | Unique sequential identifier (no duplicates; derived from chain length). |
| `timestamp`  | Unix time when the block is created (consistent ordering). |
| `data`       | Single **Transaction** (fees payload) — see below. |
| `prev_hash` | SHA-256 hash of the previous block (hash pointer for chaining). |
| `hash`       | SHA-256 hash of this block (ID, timestamp, payload, prev_hash, nonce). |
| `nonce`      | Proof-of-Work nonce (number of leading zeros in hash). |
| `next`       | In-memory pointer to the next block (linked list). |

Blocks are chained using **hash pointers** (`prev_hash`). Integrity is verified by recomputing each block’s hash and checking that `curr->hash == next->prev_hash`.

### Transaction (Fees Payload)

Each block stores **one** school-fees event in a **Transaction** struct:

- `student_id`, `invoice_id`, `amount`, `type`, `payment_reference` (optional, for confirmations).

**Transaction types (events):**

- **INVOICE_CREATE** — Generate and record a school fees invoice.
- **PAYMENT_MADE** — Record a fee payment (partial or full).
- **PAYMENT_CONFIRM** — Confirm or validate a payment (uses `payment_reference`).
- **INVOICE_SETTLEMENT** — Mark an invoice as fully paid when balance is cleared.

The payload is serialized (including `payment_reference`) into a string and hashed with SHA-256 so any change invalidates the block hash.

---

## 2. Transaction (Event) Handling — Design Choice

**Choice: one event per block (single serialized event per block).**

- Each block contains exactly one **Transaction**.
- Events are queued as **pending** in the CLI; the user runs **mine** to create a new block from the next pending event, run Proof of Work, and append the block to the chain.
- Rationale: simple implementation, clear audit trail (one block = one event), and straightforward integrity (one hash per block). Multiple transactions per block could be added later by changing the payload to an array or serialized list.

---

## 3. Mining Mechanism (Proof of Work)

- **PoW rule:** The block’s hash must have **N leading zeros**, where **N** is the **mining difficulty**.
- **Configurable difficulty:**  
  - Default: 4 (compile-time `DEFAULT_DIFFICULTY`).  
  - At runtime: environment variable `MINING_DIFFICULTY` (1–6) or CLI option **9. set difficulty**.
- **Flow:** Pending fee-related events are held in a queue. The **mine** command takes one pending event, builds a block, runs PoW (finds a nonce such that the block hash has N leading zeros), then appends the block to the chain and persists it. Blocks are only added after mining.

---

## 4. CLI Operations

| Operation           | Description |
|--------------------|-------------|
| **1. invoice create**   | Queue an invoice-creation event (student ID, invoice ID, amount). |
| **2. payment record**    | Queue a payment event (student, invoice, amount). |
| **3. payment confirm**   | Queue a payment-confirmation event (student, invoice, amount, payment reference). |
| **4. invoice settlement**| Queue an invoice-settlement event (student, invoice; marks invoice fully paid). |
| **5. invoice status**    | Show for a given student+invoice: total invoiced, total paid, outstanding balance. |
| **6. mine**              | Mine one block from the next pending event and add it to the chain. |
| **7. chain view**        | Display the full blockchain (all blocks). |
| **8. chain verify**      | Validate chain integrity (hashes and prev_hash links) and PoW. |
| **9. set difficulty**     | Set mining difficulty (1–6 leading zeros). |
| **0. Exit**              | Quit. |

---

## 5. Security Features

- **SHA-256 in C:** Implemented via OpenSSL (`sha256_impl.c` uses EVP API); linked with `-lcrypto`. All block content (including payload and `payment_reference`) is serialized and hashed.
- **Input validation:** All CLI fields are validated (in `validation.c` / `validation.h`):
  - **Student ID / Invoice ID:** Non-empty, alphanumeric plus `-`, `_`, `/` for invoice.
  - **Amount:** Positive, finite, and within a reasonable upper bound.
  - **Payment reference:** Optional; if provided, allowed character set checked.
- **Sensitive data:** `payment_reference` is stored in the block; masking (e.g. show last 4 characters only) can be added for display without changing the stored hash.
- **Duplicate block IDs / ordering:** Block IDs are assigned as `chain_length(chain) + 1`, so no duplicate IDs. Timestamps are set at block creation (`time(NULL)` in `create_new_block`), giving consistent ordering.

---

## 6. Minimal Acceptance Criteria

| Criterion | Status |
|-----------|--------|
| Blocks linked with `prev_hash` and pass integrity verification | Yes — `verify_chain_integrity` checks recomputed hash and prev_hash chain. |
| PoW difficulty configurable and enforced | Yes — env `MINING_DIFFICULTY` and CLI “set difficulty”; `mine_block` enforces N leading zeros. |
| CLI: invoice create, payment record, mining, chain view, verify | Yes — all implemented. |
| Hashing in C with input validation | Yes — SHA-256 in C (OpenSSL); validation on all CLI inputs. |
| Persistence across runs | Yes — chain saved to `blockchain.dat`; loaded on startup. |

---

## 7. Build and Run

- **Build:** `make clean && make` (requires OpenSSL and C compiler).  
- **Run:** `./school_fees_bc`.  
- **Optional:** `MINING_DIFFICULTY=5 ./school_fees_bc` to set difficulty to 5 leading zeros.

Data file: `blockchain.dat` in the current directory.
