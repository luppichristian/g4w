#include <sqlite3.h>

int main(void)
{
    sqlite3 *database = 0;
    if (sqlite3_libversion_number() != 3050001 ||
        sqlite3_open(":memory:", &database) != SQLITE_OK) {
        if (database != 0) {
            sqlite3_close(database);
        }
        return 1;
    }
    return sqlite3_close(database) == SQLITE_OK ? 0 : 1;
}
