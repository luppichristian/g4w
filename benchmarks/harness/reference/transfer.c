#include "account.h"
#include <limits.h>
int transfer(ledger *book, uint64_t id, int from, int to, int amount, int fee)
{
    int total;
    unsigned i;
    audit_entry *entry;
    if (!book || !id || from < 0 || from >= ACCOUNT_COUNT || to < 0 ||
        to >= ACCOUNT_COUNT || from == to || amount <= 0 || fee < 0 ||
        amount > INT_MAX - fee || book->audit_count >= AUDIT_CAPACITY) return 0;
    total = amount + fee;
    if (book->accounts[from].balance < total || book->accounts[to].balance > INT_MAX - amount ||
        book->collected_fees > INT_MAX - fee) return 0;
    for (i = 0; i < book->audit_count; ++i) if (book->audit[i].id == id) return 0;
    entry = &book->audit[book->audit_count];
    entry->id = id;
    entry->from = from;
    entry->to = to;
    entry->amount = amount;
    entry->fee = fee;
    book->accounts[from].balance -= total;
    book->accounts[to].balance += amount;
    book->collected_fees += fee;
    ++book->audit_count;
    return 1;
}
