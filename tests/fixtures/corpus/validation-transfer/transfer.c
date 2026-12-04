#include "account.h"
#include <limits.h>
int debit(account *from, int amount);
int audit_append(ledger *book, uint64_t id, int from, int to, int amount, int fee);
int transfer(ledger *book, uint64_t id, int from, int to, int amount, int fee)
{
    if (from < 0 || from >= ACCOUNT_COUNT || to < 0 || to >= ACCOUNT_COUNT || fee < 0) return 0;
    if (!debit(&book->accounts[from], amount)) return 0;
    if (book->accounts[to].balance > INT_MAX - amount) return 0;
    book->accounts[to].balance += amount;
    return audit_append(book, id, from, to, amount, fee);
}
