# School Fees Blockchain (C)

A CLI blockchain for school fees: invoicing, payments, confirmations, and settlements as immutable on-chain events. Uses SHA-256 (OpenSSL), configurable Proof of Work, and full input validation.

## Requirements

- C compiler (e.g. `cc`/`clang`)
- **OpenSSL** (libcrypto) for SHA-256:
  - macOS: `brew install openssl` (or Xcode)
  - Linux: `apt install libssl-dev` / `yum install openssl-devel`

## Build

```bash
make
```

Produces `school_fees_bc`. Clean with `make clean`.

## Run

```bash
./school_fees_bc
```

Optional: set mining difficulty (leading zeros) via environment:

```bash
MINING_DIFFICULTY=5 ./school_fees_bc
```

### CLI menu

| Key | Operation |
|-----|-----------|
| 1 | **invoice create** — Queue an invoice (student, invoice ID, amount). |
| 2 | **payment record** — Queue a payment. |
| 3 | **payment confirm** — Queue a payment confirmation (with reference). |
| 4 | **invoice settlement** — Queue invoice as fully paid. |
| 5 | **invoice status** — Show total invoiced, paid, and balance for a student+invoice. |
| 6 | **mine** — Mine one block from the next pending event and add to chain. |
| 7 | **chain view** — Display full blockchain. |
| 8 | **chain verify** — Validate integrity and PoW. |
| 9 | **set difficulty** — Set mining difficulty (1–6). |
| 0 | **Exit** |

Events are queued until you run **mine**; one event becomes one block. Data is stored in `blockchain.dat`.

## Documentation

See **TECHNICAL_REPORT.md** for data structures, design choices (single event per block), PoW, security (SHA-256, validation, masking of payment references), and acceptance criteria.
