#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "utils.h"

/* N2: загрузка в рантайме по относительным путям, "0" переключает реализацию. */
int main(void) {
    void *h1 = dlopen("./build/libimpl1.so", RTLD_NOW | RTLD_LOCAL);
    void *h2 = dlopen("./build/libimpl2.so", RTLD_NOW | RTLD_LOCAL);
    if (!h1 || !h2) { print_err("error: dlopen\n"); return 1; }

    gcd_func g[2]; sort_func s[2];
    g[0] = (gcd_func)dlsym(h1, "gcd");  s[0] = (sort_func)dlsym(h1, "sort");
    g[1] = (gcd_func)dlsym(h2, "gcd");  s[1] = (sort_func)dlsym(h2, "sort");
    if (!g[0] || !s[0] || !g[1] || !s[1]) { print_err("error: dlsym\n"); return 1; }

    int cur = 0;
    char *line;
    print_str("Using implementation 1\n");
    while (read_line(&line) >= 0) {
        char *tok = strtok(line, " \t\n");
        int cmd;
        if (tok && parse_int(tok, &cmd) == 0) {
            if (cmd == 0) { cur = 1 - cur; print_str("Using implementation "); print_int(cur + 1); print_str("\n"); }
            else if (cmd == 1) do_gcd(g[cur]);
            else if (cmd == 2) do_sort(s[cur]);
            else print_err("error: unknown command\n");
        }
        free(line);
    }
    dlclose(h1); dlclose(h2);
    return 0;
}