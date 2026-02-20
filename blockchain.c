#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "blockchain.h"
#include "sha256_impl.h"

static int s_mining_difficulty = -1;

int get_mining_difficulty(void) {
    if (s_mining_difficulty < 0) {
        char *e = getenv("MINING_DIFFICULTY");
        int d = (e && atoi(e) > 0) ? atoi(e) : DEFAULT_DIFFICULTY;
        s_mining_difficulty = (d > 0 && d <= 6) ? d : DEFAULT_DIFFICULTY;
    }
    return s_mining_difficulty;
}

void set_mining_difficulty(int d) {
    s_mining_difficulty = (d > 0 && d <= 6) ? d : DEFAULT_DIFFICULTY;
}

/**
 * Calculates the SHA-256 hash by serializing block content (incl. payment_reference).
 */
void calculate_hash(Block *block, char *output_hash) {
    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "%d%ld%s%s%.2f%d%s%d%s",
             block->block_id, (long)block->timestamp, block->data.student_id,
             block->data.invoice_id, block->data.amount, block->data.type,
             block->prev_hash, block->nonce, block->data.payment_reference);
    generate_sha256(buffer, output_hash);
}

/**
 * Returns the number of blocks in the chain.
 */
int chain_length(Block *head) {
    int n = 0;
    while (head) { n++; head = head->next; }
    return n;
}

/**
 * Allocates and initializes a new block (hash not yet computed).
 */
Block* create_new_block(Transaction data, char *prev_hash, int block_id) {
    Block *b = (Block *)malloc(sizeof(Block));
    if (!b) return NULL;
    b->block_id = block_id;
    b->timestamp = time(NULL);
    b->data = data;
    strncpy(b->prev_hash, prev_hash, HASH_SIZE - 1);
    b->prev_hash[HASH_SIZE - 1] = '\0';
    b->hash[0] = '\0';
    b->nonce = 0;
    b->next = NULL;
    return b;
}

static const char* tx_type_str(TransactionType t) {
    static const char *names[] = { "INVOICE_CREATE", "PAYMENT_MADE", "PAYMENT_CONFIRM", "INVOICE_SETTLEMENT" };
    return (t >= 0 && t <= 3) ? names[t] : "UNKNOWN";
}

/* Mask sensitive payment reference: show last 4 chars, rest as asterisks. */
static void mask_ref(char *out, size_t out_sz, const char *ref) {
    size_t len = ref ? strnlen(ref, 32) : 0;
    if (len == 0) { out[0] = '\0'; return; }
    if (out_sz < 8) { out[0] = '\0'; return; }
    size_t show = (len <= 4) ? len : 4;
    size_t i = 0;
    for (; i + show < len && i < out_sz - 1; i++) out[i] = '*';
    for (size_t j = len - show; j < len && i < out_sz - 1; j++, i++) out[i] = ref[j];
    out[i] = '\0';
}

/**
 * Prints the chain for auditing (block ID, student, invoice, amount, type, hash).
 * Payment references are masked (last 4 chars visible) when present.
 */
void display_chain(Block *head) {
    char masked[32];
    for (Block *c = head; c; c = c->next) {
        printf("\nBlock #%d | Student: %s | Invoice: %s | Amount: %.2f | Type: %s\n",
               c->block_id, c->data.student_id, c->data.invoice_id, c->data.amount,
               tx_type_str(c->data.type));
        if (c->data.type == PAYMENT_CONFIRM && c->data.payment_reference[0]) {
            mask_ref(masked, sizeof(masked), c->data.payment_reference);
            printf("  Payment ref (masked): %s\n", masked);
        }
        printf("  Hash: %s\n", c->hash);
    }
}

/**
 * Compute total invoiced and total paid for a given student+invoice from the chain.
 */
void invoice_status(Block *head, const char *student_id, const char *invoice_id,
                    double *out_total_invoiced, double *out_total_paid) {
    double inv = 0.0, paid = 0.0;
    for (Block *c = head; c; c = c->next) {
        if (strcmp(c->data.student_id, student_id) != 0 || strcmp(c->data.invoice_id, invoice_id) != 0)
            continue;
        switch (c->data.type) {
            case INVOICE_CREATE: inv += c->data.amount; break;
            case PAYMENT_MADE:
            case PAYMENT_CONFIRM: paid += c->data.amount; break;
            case INVOICE_SETTLEMENT: break; /* balance cleared */
            default: break;
        }
    }
    *out_total_invoiced = inv;
    *out_total_paid = paid;
}

/**
 * Proof of Work: Finds a nonce such that block hash has N leading zeros (N = get_mining_difficulty()).
 */
void mine_block(Block *block) {
    int diff = get_mining_difficulty();
    char target[8];
    int i;
    for (i = 0; i < diff && i < (int)(sizeof(target)-1); i++) target[i] = '0';
    target[i] = '\0';

    block->nonce = 0;
    do {
        block->nonce++;
        calculate_hash(block, block->hash);
    } while (strncmp(block->hash, target, diff) != 0);
}

/**
 * Saves the linked list to a binary .dat file.
 */
void save_chain(Block *head) {
    FILE *file = fopen(DB_FILE, "wb");
    if (!file) return;

    Block *current = head;
    while (current) {
        fwrite(current, sizeof(Block), 1, file);
        current = current->next;
    }
    fclose(file);
}

/**
 * Loads blocks from .dat file and rebuilds the linked list in memory.
 */
Block* load_chain() {
    FILE *file = fopen(DB_FILE, "rb");
    if (!file) return NULL;

    Block *head = NULL, *tail = NULL, temp;
    while (fread(&temp, sizeof(Block), 1, file) == 1) {
        Block *newNode = malloc(sizeof(Block));
        memcpy(newNode, &temp, sizeof(Block));
        newNode->next = NULL;
        if (!head) head = newNode; else tail->next = newNode;
        tail = newNode;
    }
    fclose(file);
    return head;
}

/**
 * Validates every hash and link in the chain.
 */
int verify_chain_integrity(Block *head) {
    Block *curr = head;
    char check_hash[HASH_SIZE];
    while (curr) {
        calculate_hash(curr, check_hash);
        if (strcmp(check_hash, curr->hash) != 0) return 0; // Data tampered
        if (curr->next && strcmp(curr->hash, curr->next->prev_hash) != 0) return 0; // Link broken
        curr = curr->next;
    }
    return 1;
}