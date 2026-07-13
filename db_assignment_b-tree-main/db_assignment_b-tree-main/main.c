#include "bpt.h"
#include "bpt.c"

int main() {
    char cmd[16];
    int64_t key;
    char value[VALUE_SIZE];
    int opened = 0;

    printf("=== B+ Tree ===\n");
    printf("o <file>  : open\n");
    printf("i <k> <v> : insert\n");
    printf("f <k>     : find\n");
    printf("d <k>     : delete\n");
    printf("p         : print tree\n");
    printf("q         : quit\n\n");

    while (1) {
        printf("> ");
        if (scanf("%s", cmd) == EOF) break;

        switch (cmd[0]) {
        case 'o': {
            char path[256];
            scanf("%s", path);
            if (open_table(path) == 0) {
                printf("Opened: %s\n", path);
                opened = 1;
            } else {
                printf("Failed to open\n");
            }
            break;
        }
        case 'i':
            scanf("%lld %s", (long long*)&key, value);
            if (!opened) { printf("Open a file first\n"); break; }
            if (db_insert(key, value) == 0)
                printf("Inserted: %lld\n", (long long)key);
            else
                printf("FAIL: duplicate key %lld\n", (long long)key);
            break;
        case 'f':
            scanf("%lld", (long long*)&key);
            if (!opened) { printf("Open a file first\n"); break; }
            {
                char *ret = db_find(key);
                if (ret) {
                    printf("Found: key=%lld, value=%s\n", (long long)key, ret);
                    free(ret);
                } else {
                    printf("Not found: %lld\n", (long long)key);
                }
            }
            break;
        case 'd':
            scanf("%lld", (long long*)&key);
            if (!opened) { printf("Open a file first\n"); break; }
            if (db_delete(key) == 0)
                printf("Deleted: %lld\n", (long long)key);
            else
                printf("FAIL: key %lld not found\n", (long long)key);
            break;
        case 'p':
            if (!opened) { printf("Open a file first\n"); break; }
            print_tree();
            break;
        case 'q':
            return 0;
        default:
            printf("Unknown command\n");
        }
    }
    return 0;
}
