#pragma once
#include <stdint.h>
#define ACCOUNT_COUNT 3
#define AUDIT_CAPACITY 4
typedef struct account { int balance; } account;
typedef struct audit_entry { uint64_t id; int from; int to; int amount; int fee; } audit_entry;
typedef struct ledger {
    account accounts[ACCOUNT_COUNT];
    audit_entry audit[AUDIT_CAPACITY];
    unsigned audit_count;
    int collected_fees;
} ledger;
/* Success commits accounts, fee and audit exactly once; failure changes none. */
int transfer(ledger *book, uint64_t id, int from, int to, int amount, int fee);
