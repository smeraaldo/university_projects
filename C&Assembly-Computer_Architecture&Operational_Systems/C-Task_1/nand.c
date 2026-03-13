#include "nand.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/types.h>

typedef struct nand {
    bool output; // wyjście bramki.
    bool visited; // flaga, czy bramka już była odwiedzona.
    bool **inputs; // tablica wejść bramki.

    unsigned num_inputs; // liczba wejść bramki.
    unsigned fan_out_size; // rozmiar tablicy fan_out.

    struct nand **gate_inputs; // tablica dla bramek podłączonych do wejść.
    struct nand **fan_out; // tablica dla bramek podłączonych do wyjścia.
} nand_t;

nand_t *nand_new(unsigned n) {
    nand_t *gate = (nand_t *)malloc(sizeof(struct nand));
    if (gate == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    gate->num_inputs = n;
    gate->inputs = (bool **)calloc(n, sizeof(bool *));
    if (gate->inputs == NULL) {
        free(gate);
        errno = ENOMEM;
        return NULL;
    }

    gate->gate_inputs = calloc(n, sizeof(struct nand *));
    if (gate->gate_inputs == NULL) {
        free(gate->inputs);
        free(gate);
        errno = ENOMEM;
        return NULL;
    }

    gate->output = false;
    gate->visited = false;
    gate->fan_out = NULL;
    gate->fan_out_size = 0;

    return gate;
}

void nand_delete(nand_t *gate) {
    if (gate == NULL)
        return;

    for (unsigned i = 0; i < gate->fan_out_size; ++i) { // Odłączenie sygnału z bramek.
        for (unsigned j = 0; j < (gate->fan_out[i])->num_inputs; ++j) {
            if ((gate->fan_out[i])->gate_inputs[j] == gate) {
                (gate->fan_out[i])->gate_inputs[j] = NULL;
                (gate->fan_out[i])->inputs[j] = NULL;
            }
        }
    }

    for (unsigned i = 0; i < gate->num_inputs; ++i) { // Czyścimy fan_out bramek, które były podłączone.
        if (gate->gate_inputs[i] != NULL) {
            for (unsigned j = 0; j < (gate->gate_inputs[i])->fan_out_size; ++j) {
                if ((gate->gate_inputs[i])->fan_out[j] == gate) {
                    (gate->gate_inputs[i])->fan_out[j] = (gate->gate_inputs[i])->fan_out[(gate->gate_inputs[i])->fan_out_size - 1];
                    (gate->gate_inputs[i])->fan_out_size--;
                    (gate->gate_inputs[i])->fan_out = realloc((gate->gate_inputs[i])->fan_out, (gate->gate_inputs[i])->fan_out_size * sizeof(nand_t *));
                    break;
                }
            }
            if ((gate->gate_inputs[i])->fan_out_size == 0) {
                free((gate->gate_inputs[i])->fan_out);
                (gate->gate_inputs[i])->fan_out = NULL;
            }
        }
    }

    free(gate->fan_out);
    free(gate->inputs);
    free(gate->gate_inputs);
    free(gate);
}

int nand_connect_nand(nand_t *g_out, nand_t *g_in, unsigned k) {
    if (g_out == NULL || g_in == NULL || k >= g_in->num_inputs) {
        errno = EINVAL;
        return -1;
    }

    unsigned outs = g_out->fan_out_size;
    // Inicjalizujemy nową tablicę, żeby w przypadku błędu nie stracić pamięć.
    nand_t **nf = realloc(g_out->fan_out, (outs + 1) * sizeof(struct nand *));
    if (nf == NULL) {
        errno = ENOMEM;
        return -1;
    }

    // Obsługujemy g_out.
    g_out->fan_out = nf;
    ++(g_out->fan_out_size);
    g_out->fan_out[outs] = g_in;

    // Obsługujemy g_in.
    // Sprawdzamy, czy jakaś bramka była podłączona do g_in.
    if (g_in->gate_inputs[k]) {
        unsigned ins = (g_in->gate_inputs[k])->fan_out_size;

        // Jeżeli rozmiar tablicy jest 1, możemy po prostu wyczyść pamięć.
        if (ins == 1) {
            free((g_in->gate_inputs[k])->fan_out);
            (g_in->gate_inputs[k])->fan_out = NULL;
        } else {
            // Szukamy g_in w tablicy fan_out bramki podłączonej do g_in.
            for (unsigned i = 0; i < ins; ++i) {
                if ((g_in->gate_inputs[k])->fan_out[i] == g_in) {
                    // Zamiast g_in wstawiamy ostatni element tablicy fan_out.
                    (g_in->gate_inputs[k])->fan_out[i] = (g_in->gate_inputs[k])->fan_out[ins - 1];

                    break;
                }
            }
            // Zmniejszamy pamięć tablicy fan_out bramki podłączonej do g_in.
            (g_in->gate_inputs[k])->fan_out = realloc((g_in->gate_inputs[k])->fan_out, (ins - 1) * sizeof(struct nand *));
        }

        --((g_in->gate_inputs[k])->fan_out_size);
    }

    g_in->gate_inputs[k] = g_out;
    g_in->inputs[k] = &(g_out->output);

    return 0;
}

int nand_connect_signal(bool const *s, nand_t *g, unsigned k) {
    if (s == NULL || g == NULL || k >= g->num_inputs) {
        errno = EINVAL;
        return -1;
    }

    g->inputs[k] = (bool *)s;

    // Sprawdzamy, czy jakaś bramka była podłączona do g.
    if (g->gate_inputs[k] != NULL) {
        unsigned gs = (g->gate_inputs[k])->fan_out_size;

        // Jeżeli rozmiar tablicy jest 1, możemy po prostu wyczyść pamięć.
        if (gs == 1) {
            free((g->gate_inputs[k])->fan_out);
            (g->gate_inputs[k])->fan_out = NULL;
        } else {
            // Szukamy g_in w tablicy fan_out bramki podłączonej do g.
            for (unsigned i = 0; i < gs; ++i) {
                if ((g->gate_inputs[k])->fan_out[i] == g) {
                    // Zamiast g wstawiamy ostatni element tablicy fan_out.
                    (g->gate_inputs[k])->fan_out[i] = (g->gate_inputs[k])->fan_out[gs - 1];

                    break;
                }
            }

            // Zmniejszamy pamięć tablicy fan_out bramki podłączonej do g.
            (g->gate_inputs[k])->fan_out = realloc((g->gate_inputs[k])->fan_out, (gs - 1) * sizeof(struct nand *));
        }
        --((g->gate_inputs[k])->fan_out_size);

        // Już nic nie jest podłączono do g w wejściu k.
        g->gate_inputs[k] = NULL;
    }

    return 0;
}

// Użycie int, bo w przypadku błędu trzeba zwrócić -1.
static int calculate_output(nand_t *g) {
    g->output = false;
    int temp_output = -1;

    // Sprawdzenie czy wszystkie wejścia g[i] są podłączone.
    for (unsigned i = 0; i < (g)->num_inputs; ++i) {
        if (!((g)->inputs[i]) && !((g)->gate_inputs[i])) {
            // Ustawianie errno na ECANCELED będzie w nand_evaluate.
            return -1;
        }
    }

    if (g->num_inputs > 1) {
        // Przechodzimy przez wszystkie wejścia bramki g i, jeśli natrafimy na
        // podłączoną bramkę, uruchamiamy dla niej tę samą funkcję.
        for (unsigned j = 0; j < g->num_inputs; ++j) {
            if ((g->gate_inputs[j])) {
                temp_output = calculate_output(g->gate_inputs[j]);

                // Jeżeli w obliczaniu był błąd.
                if (temp_output == -1) {
                    return -1;
                }

                // Jeśli jakąś wejście g jest false, output powinien być true.
                if ((g->gate_inputs[j])->output == false) {
                    g->output = true;
                    break;
                }
            // Nie ma podłączonych bramek do g.
            } else {
                // Jeśli jakąś wejście g jest false, output powinien być true.
                if (*(g->inputs[j]) == false) {
                    g->output = true;
                    break;
                }
            }
        }
    // Bramka g ma 1 wejście.
    } else if (g->num_inputs == 1) {
        // Trzeba sprawdzić, czy jakąś bramka podłączona do jednego wejścia.
        if ((g->gate_inputs[0])) {
            temp_output = calculate_output(g->gate_inputs[0]);

            // Jeżeli w obliczaniu był błąd.
            if (temp_output == -1) {
                return -1;
            }
        }

        // Jeżeli bramka ma jedno wejście, jej output jest negacją.
        if (*(g->inputs[0]) == true) {
            g->output = false;
            return 0;
        }

        g->output = true;
        return 1;
    // Bramka g nie ma wejść.
    } else {
        g->output = false;
    }

    if (g->output == true) {
        return 1;
    }

    return 0;
}

static ssize_t calculate_cpath(nand_t *g) {
    ssize_t max_cpath_len = -1;
    ssize_t temp_cpath_len = -1;
    // Zmienna aby wiedzić, czy w ogóle śą inne bramki podłączone do g.
    bool found = false;

    // Sprawdzenie, czy bramka jest bez wejść.
    if (g->num_inputs == 0) {
        return 0;
    }

    // Przechodzimy przez wszystkie wejścia bramki g i, jeśli natrafimy na
    // podłączoną bramkę, uruchamiamy dla niej tę samą funkcję.
    // A potem trzeba zobaczyć, czy scieżka jest większa od poprzedniej.
    for (unsigned i = 0; i < g->num_inputs; ++i) {
        if (g->gate_inputs[i]) {
            found = true;

            temp_cpath_len = calculate_cpath(g->gate_inputs[i]);
            if (temp_cpath_len > max_cpath_len) {
                max_cpath_len = temp_cpath_len;
            }
        }
    }

    if (found) {
        return max_cpath_len + 1;
    }

    // Jeśli bramka ma wejścia, ale nie ma podłączonych bramek (found = false),
    // jej ścieżka jest równa po prostu 1.
    return 1;
}

static bool has_cycle(nand_t *g) {
    // Przechodzimy przez wszystkie wejścia bramki g i, jeśli natrafimy na
    // podłączoną bramkę, ustawiamy ją na visited i uruchamiamy dla niej tę
    // samą funkcję. Jeśli jest cykl, to kiedyś spotkamy bramkę z visited.
    for (unsigned j = 0; j < g->num_inputs; ++j) {
        if ((g->gate_inputs[j])) {
            // Gdy jest true, to trafiliśmy w cykl.
            if ((g->gate_inputs[j])->visited == true) {
                return true;
            }

            (g->gate_inputs[j])->visited = true;

            // Jeżeli gdzieś był cykl, musimy przekazać to.
            if (has_cycle(g->gate_inputs[j])) {
                (g->gate_inputs[j])->visited = false;
                return true;
            }

            // Zadbamy o to, żeby wszystkie bramki już nie były visited
            (g->gate_inputs[j])->visited = false;
        }
    }

    return false;
}

ssize_t nand_evaluate(nand_t **g, bool *s, size_t m) {
    if (g == NULL || s == NULL || *g == NULL || m == 0) {
        errno = EINVAL;
        return -1;
    }

    for (unsigned i = 0; i < m; ++i) {  // Sprawdzenie, czy wszystkie elementy g są inicjowane.
        if (g[i] == NULL) {
            errno = EINVAL; 
            return -1;
        }
    }

    ssize_t max_cpath_len = -1;
    int temp_output = -1;

    for (unsigned i = 0; i < m; ++i) {
        // Sprawdzenie czy g[i] ma cykl.
        if (has_cycle(g[i])) {
            errno = ECANCELED;
            return -1;
        }

        // Wyznaczamy wartości sygnałów na wyjściach.
        temp_output = calculate_output(g[i]);
        if (temp_output == 1) {
            s[i] = true;
        } else if (temp_output == 0) {
            s[i] = false;
        } else {
            // Trafiliśmy tutaj, bo nie wszystkie wejścia g[i] są podłączone.
            errno = ECANCELED;
            return -1;
        }

        // Obliczenie ścieżki krytycznej.
        ssize_t temp_cpath_len = calculate_cpath(g[i]);
        if (temp_cpath_len > max_cpath_len) {
            max_cpath_len = temp_cpath_len;
        }
    }

    return max_cpath_len;
}

ssize_t nand_fan_out(nand_t const *g) {
    if (g == NULL) {
        errno = EINVAL;
        return -1;
    }

    return g->fan_out_size;
}

void* nand_input(nand_t const *g, unsigned k) {
    if (g == NULL || k >= g->num_inputs) {
        errno = EINVAL;
        return NULL;
    }

    if (g->gate_inputs[k]) {
        return (void*)(g->gate_inputs[k]);
    } else if (g->inputs[k]) {
        return (void*)(g->inputs[k]);
    }

    errno = 0;
    return NULL;
}

nand_t* nand_output(nand_t const *g, ssize_t k) {
    return g->fan_out[k];
}