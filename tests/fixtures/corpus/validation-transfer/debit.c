#include "account.h"
int debit(account *from, int amount)
{
    if (amount < 0 || from->balance < amount) return 0;
    from->balance -= amount;
    return 1;
}
