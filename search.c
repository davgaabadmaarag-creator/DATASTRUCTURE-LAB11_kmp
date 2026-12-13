#include "search.h"
#include <stdlib.h>

/* DFA хүснэгт байгуулах: dfa[c*m+j] = j төлөвт c ирэхэд очих төлөв */
void kmp_build_dfa(const unsigned char *pattern, size_t m, size_t *dfa,
                   size_t *restart)
{
    size_t c, j;
    size_t x = 0;

    /* 0-р төлөв: эхний тэмдэгт таарвал 1 рүү, үгүй бол 0-дээ үлдэнэ */
    for (c = 0; c < KMP_ALPHABET; c++)
        dfa[c * m] = 0;
    dfa[pattern[0] * m] = 1;

    for (j = 1; j < m; j++) {
        /* таараагүй үед x төлөвтэй адилхан шилжинэ */
        for (c = 0; c < KMP_ALPHABET; c++)
            dfa[c * m + j] = dfa[c * m + x];

        /* таарсан үед дараагийн төлөв рүү */
        dfa[pattern[j] * m + j] = j + 1;

        x = dfa[pattern[j] * m + x];
    }

    *restart = x;
}

int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL || (n > 0 && text == NULL))
        return SEARCH_BAD_ARGUMENT;

    if (m > n)
        return SEARCH_OK;

    /* үржвэр халих эсэхийг шалгана */
    if (m > SIZE_MAX / (KMP_ALPHABET * sizeof(size_t)))
        return SEARCH_NO_MEMORY;

    size_t *dfa = malloc(KMP_ALPHABET * m * sizeof(size_t));
    if (dfa == NULL)
        return SEARCH_NO_MEMORY;

    size_t restart;
    kmp_build_dfa(pattern, m, dfa, &restart);

    size_t state = 0;
    for (size_t i = 0; i < n; i++) {
        state = dfa[text[i] * m + state];

        if (state == m) {
            if (emit(i + 1 - m, context) != 0) {
                free(dfa);
                return SEARCH_OUTPUT_ERROR;
            }
            state = restart;
        }
    }

    free(dfa);
    return SEARCH_OK;
}
