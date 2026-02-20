#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <stdio.h>
#include <time.h>
#include <stdint.h>

#define DEFAULT_DIFFICULTY 4
#define HASH_SIZE 65
#define DB_FILE "blockchain.dat"

/* Configurable PoW: number of leading zeros required in block hash. */
int get_mining_difficulty(void);
void set_mining_difficulty(int d);

// School fees event types (blockchain transactions)
typedef enum {
    INVOICE_CREATE,   // Generate and record a school fees invoice
    PAYMENT_MADE,     // Record a student fee payment (partial or full)
    PAYMENT_CONFIRM,  // Confirm or validate a payment record
    INVOICE_SETTLEMENT // Mark invoice as fully paid when balance cleared
} TransactionType;

/**
 * STRUCTURE: Transaction (fees payload)
 * One event per block. Serialized into block for hashing.
 */
typedef struct {
    char student_id[20];
    char invoice_id[20];
    double amount;
    TransactionType type;
    char payment_reference[32];  // For payment confirmation; optional masking
} Transaction;

/**
 * STRUCTURE: Block
 * Chained via hash pointers (prev_hash) for immutability.
 */
typedef struct Block {
    int block_id;
    time_t timestamp;
    Transaction data;           /* fees payload */
    char prev_hash[HASH_SIZE];
    char hash[HASH_SIZE];
    int nonce;
    struct Block *next;
} Block;

void calculate_hash(Block *block, char *output_hash);
void mine_block(Block *block);  /* Uses current mining difficulty */
int chain_length(Block *head);
Block* create_new_block(Transaction data, char *prev_hash, int block_id);
int verify_chain_integrity(Block *head);
void save_chain(Block *head);
Block* load_chain();
void display_chain(Block *head);

/* Invoice status from chain: total invoiced, total paid, balance for an invoice */
void invoice_status(Block *head, const char *student_id, const char *invoice_id,
                    double *out_total_invoiced, double *out_total_paid);

#endif
