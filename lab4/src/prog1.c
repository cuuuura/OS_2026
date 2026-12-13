#include <stdlib.h>
#include <string.h>
#include "utils.h"

/* N1: линковка с libimpl1 на этапе компиляции (-limpl1).
   Вызов gcd/sort как обычных функций; переключение невозможно. */
int main(void) {
    char *line;
    while (read_line(&line) >= 0) {
        char *tok = strtok(line, " \t\n");
        int cmd;
        if (tok && parse_int(tok, &cmd) == 0) {
            if (cmd == 1) do_gcd(gcd);
            else if (cmd == 2) do_sort(sort);
            else if (cmd == 0) print_str("switching not available (link-time)\n");
            else print_err("error: unknown command\n");
        }
        free(line);
    }
    return 0;
}