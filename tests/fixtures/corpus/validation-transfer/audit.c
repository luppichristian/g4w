#include "account.h"
int audit_append(ledger *book, uint64_t id, int from, int to, int amount, int fee)
{
    audit_entry *entry;
    if (book->audit_count >= AUDIT_CAPACITY) return 0;
    entry = &book->audit[book->audit_count++];
    entry->id = id;
    entry->from = from;
    entry->to = to;
    entry->amount = amount;
    entry->fee = fee;
    return 1;
}
