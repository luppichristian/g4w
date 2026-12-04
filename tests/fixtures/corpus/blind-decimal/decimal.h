#pragma once
/* Return 1 and store the parsed non-negative int; failure preserves *out. */
int decimal_parse(const char *text, int *out);
