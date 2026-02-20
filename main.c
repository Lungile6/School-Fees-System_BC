/*
 * CLI: invoice create, payment record, payment confirm, invoice status,
 * mine, chain view, chain verify, set difficulty, exit.
 * Pending events are queued; "mine" adds one block per mined event (single event per block).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "blockchain.h"
#include "validation.h"

#define INPUT_BUF  64
#define MAX_PENDING 256

typedef struct PendingNode {
    Transaction tx;
    struct PendingNode *next;
} PendingNode;

static PendingNode *pending_head = NULL;
static PendingNode *pending_tail = NULL;
static int pending_count = 0;

static void push_pending(Transaction *tx) {
    if (pending_count >= MAX_PENDING) return;
    PendingNode *n = (PendingNode *)malloc(sizeof(PendingNode));
    if (!n) return;
    memcpy(&n->tx, tx, sizeof(Transaction));
    n->next = NULL;
    if (!pending_head) pending_head = pending_tail = n;
    else { pending_tail->next = n; pending_tail = n; }
    pending_count++;
}

static int pop_pending(Transaction *out) {
    if (!pending_head || !out) return 0;
    PendingNode *n = pending_head;
    pending_head = n->next;
    if (!pending_head) pending_tail = NULL;
    memcpy(out, &n->tx, sizeof(Transaction));
    free(n);
    pending_count--;
    return 1;
}

static void append_block(Block **head, Block *nb) {
    if (!*head) { *head = nb; return; }
    Block *tail = *head;
    while (tail->next) tail = tail->next;
    tail->next = nb;
}

static int read_line(char *buf, size_t cap) {
    if (!fgets(buf, (int)cap, stdin)) return 0;
    buf[cap - 1] = '\0';
    trim_input(buf, cap);
    return 1;
}

static void do_invoice_create(void) {
    Transaction tx;
    memset(&tx, 0, sizeof(tx));
    tx.type = INVOICE_CREATE;
    char buf[INPUT_BUF];
    printf("Student ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_student_id(buf, sizeof(buf))) { printf("Invalid student ID.\n"); return; }
    strncpy(tx.student_id, buf, sizeof(tx.student_id) - 1); tx.student_id[sizeof(tx.student_id)-1] = '\0';
    printf("Invoice ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_invoice_id(buf, sizeof(buf))) { printf("Invalid invoice ID.\n"); return; }
    strncpy(tx.invoice_id, buf, sizeof(tx.invoice_id) - 1); tx.invoice_id[sizeof(tx.invoice_id)-1] = '\0';
    printf("Amount: ");
    if (scanf("%lf", &tx.amount) != 1) { do {} while (getchar() != '\n'); return; }
    while (getchar() != '\n');
    if (!validate_amount(tx.amount)) { printf("Invalid amount (must be positive and finite).\n"); return; }
    push_pending(&tx);
    printf("Invoice event queued. Run 'mine' to add block.\n");
}

static void do_payment_record(void) {
    Transaction tx;
    memset(&tx, 0, sizeof(tx));
    tx.type = PAYMENT_MADE;
    char buf[INPUT_BUF];
    printf("Student ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_student_id(buf, sizeof(buf))) { printf("Invalid student ID.\n"); return; }
    strncpy(tx.student_id, buf, sizeof(tx.student_id) - 1); tx.student_id[sizeof(tx.student_id)-1] = '\0';
    printf("Invoice ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_invoice_id(buf, sizeof(buf))) { printf("Invalid invoice ID.\n"); return; }
    strncpy(tx.invoice_id, buf, sizeof(tx.invoice_id) - 1); tx.invoice_id[sizeof(tx.invoice_id)-1] = '\0';
    printf("Amount: ");
    if (scanf("%lf", &tx.amount) != 1) { do {} while (getchar() != '\n'); return; }
    while (getchar() != '\n');
    if (!validate_amount(tx.amount)) { printf("Invalid amount.\n"); return; }
    push_pending(&tx);
    printf("Payment event queued. Run 'mine' to add block.\n");
}

static void do_payment_confirm(void) {
    Transaction tx;
    memset(&tx, 0, sizeof(tx));
    tx.type = PAYMENT_CONFIRM;
    char buf[INPUT_BUF];
    printf("Student ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_student_id(buf, sizeof(buf))) { printf("Invalid student ID.\n"); return; }
    strncpy(tx.student_id, buf, sizeof(tx.student_id) - 1); tx.student_id[sizeof(tx.student_id)-1] = '\0';
    printf("Invoice ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_invoice_id(buf, sizeof(buf))) { printf("Invalid invoice ID.\n"); return; }
    strncpy(tx.invoice_id, buf, sizeof(tx.invoice_id) - 1); tx.invoice_id[sizeof(tx.invoice_id)-1] = '\0';
    printf("Amount: ");
    if (scanf("%lf", &tx.amount) != 1) { do {} while (getchar() != '\n'); return; }
    while (getchar() != '\n');
    if (!validate_amount(tx.amount)) { printf("Invalid amount.\n"); return; }
    printf("Payment reference: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_payment_reference(buf, sizeof(buf))) { printf("Invalid reference.\n"); return; }
    strncpy(tx.payment_reference, buf, sizeof(tx.payment_reference) - 1); tx.payment_reference[sizeof(tx.payment_reference)-1] = '\0';
    push_pending(&tx);
    printf("Payment confirmation queued. Run 'mine' to add block.\n");
}

static void do_invoice_settlement(void) {
    Transaction tx;
    memset(&tx, 0, sizeof(tx));
    tx.type = INVOICE_SETTLEMENT;
    char buf[INPUT_BUF];
    printf("Student ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_student_id(buf, sizeof(buf))) { printf("Invalid student ID.\n"); return; }
    strncpy(tx.student_id, buf, sizeof(tx.student_id) - 1); tx.student_id[sizeof(tx.student_id)-1] = '\0';
    printf("Invoice ID: "); if (!read_line(buf, sizeof(buf))) return;
    if (!validate_invoice_id(buf, sizeof(buf))) { printf("Invalid invoice ID.\n"); return; }
    strncpy(tx.invoice_id, buf, sizeof(tx.invoice_id) - 1); tx.invoice_id[sizeof(tx.invoice_id)-1] = '\0';
    tx.amount = 0.0;
    push_pending(&tx);
    printf("Invoice settlement queued. Run 'mine' to add block.\n");
}

static void do_invoice_status(Block *chain) {
    char student[INPUT_BUF], invoice[INPUT_BUF];
    printf("Student ID: "); if (!read_line(student, sizeof(student))) return;
    if (!validate_student_id(student, sizeof(student))) { printf("Invalid student ID.\n"); return; }
    printf("Invoice ID: "); if (!read_line(invoice, sizeof(invoice))) return;
    if (!validate_invoice_id(invoice, sizeof(invoice))) { printf("Invalid invoice ID.\n"); return; }
    double inv, paid;
    invoice_status(chain, student, invoice, &inv, &paid);
    double balance = inv - paid;
    printf("\n--- Invoice status ---\nStudent: %s | Invoice: %s\nTotal invoiced: %.2f\nTotal paid: %.2f\nOutstanding balance: %.2f\n", student, invoice, inv, paid, balance);
}

static int do_mine(Block **chain, char *last_hash) {
    Transaction tx;
    if (!pop_pending(&tx)) {
        printf("No pending events. Create invoice or record payment first.\n");
        return 0;
    }
    int next_id = chain_length(*chain) + 1;
    Block *nb = create_new_block(tx, last_hash, next_id);
    if (!nb) { printf("Failed to create block.\n"); return 0; }
    mine_block(nb);
    append_block(chain, nb);
    strcpy(last_hash, nb->hash);
    save_chain(*chain);
    printf("Block #%d mined and added to chain.\n", nb->block_id);
    return 1;
}

int main(void) {
    Block *blockchain = load_chain();
    char last_hash[HASH_SIZE] = "0000000000000000000000000000000000000000000000000000000000000000";

    if (blockchain) {
        Block *tmp = blockchain;
        while (tmp->next) tmp = tmp->next;
        strcpy(last_hash, tmp->hash);
    }

    for (;;) {
        printf("\n1. invoice create    2. payment record    3. payment confirm    4. invoice settlement\n");
        printf("5. invoice status    6. mine    7. chain view    8. chain verify    9. set difficulty    0. Exit\nChoice: ");
        int choice;
        if (scanf("%d", &choice) != 1) break;
        while (getchar() != '\n');

        if (choice == 0) break;
        if (choice == 1) do_invoice_create();
        else if (choice == 2) do_payment_record();
        else if (choice == 3) do_payment_confirm();
        else if (choice == 4) do_invoice_settlement();
        else if (choice == 5) do_invoice_status(blockchain);
        else if (choice == 6) do_mine(&blockchain, last_hash);
        else if (choice == 7) display_chain(blockchain);
        else if (choice == 8) {
            if (verify_chain_integrity(blockchain)) printf("\n[SAFE] Chain is valid.\n");
            else printf("\n[DANGER] Tampering detected!\n");
        } else if (choice == 9) {
            printf("Mining difficulty (1-6 leading zeros): ");
            int d;
            if (scanf("%d", &d) == 1) { set_mining_difficulty(d); printf("Difficulty set to %d.\n", get_mining_difficulty()); }
            while (getchar() != '\n');
        } else printf("Invalid choice.\n");
    }
    return 0;
}
