#include "account.h"
#include <limits.h>
#include <string.h>
int main(void)
{
    ledger book = {0}, saved;
    book.accounts[0].balance = 12;
    book.accounts[1].balance = INT_MAX;
    saved = book;
    if (transfer(&book, 1, 0, 1, 1, 0) != 0 || memcmp(&book, &saved, sizeof book)) return 1;
    book.accounts[1].balance = 3;
    if (transfer(&book, 1, 0, 1, 4, 2) != 1) return 2;
    if (book.accounts[0].balance != 6 || book.accounts[1].balance != 7 ||
        book.collected_fees != 2 || book.audit_count != 1 || book.audit[0].id != 1 ||
        book.audit[0].amount != 4 || book.audit[0].fee != 2) return 3;
    saved = book;
    if (transfer(&book, 1, 0, 1, 1, 0) != 0 || memcmp(&book, &saved, sizeof book)) return 4;
    if (transfer(&book, 2, 0, 0, 1, 0) != 0 || memcmp(&book, &saved, sizeof book)) return 5;
    book.audit_count = AUDIT_CAPACITY;
    saved = book;
    if (transfer(&book, 3, 0, 1, 1, 0) != 0 || memcmp(&book, &saved, sizeof book)) return 6;
    return 0;
}
