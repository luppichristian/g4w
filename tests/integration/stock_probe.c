#include "stock.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

int wmain(int argc, wchar_t **argv)
{
    static const char expected_prompt[] =
        "<|im_start|>system\nYou are a precise coding assistant.<|im_end|>\n"
        "<|im_start|>user\nReturn the sum of 19 and 23.<|im_end|>\n"
        "<|im_start|>assistant\n";
    static const int32_t expected_tokens[] = {
        151644, 8948, 198, 2610, 525, 264, 23560, 10822, 17847, 13,
        151645, 198, 151644, 872, 198, 5598, 279, 2629, 315, 220, 16,
        24, 323, 220, 17, 18, 13, 151645, 198, 151644, 77091, 198
    };
    g4w_stock_model *model = NULL;
    g4w_stock_model *second = NULL;
    char prompt[512], output[512];
    int32_t tokens[128];
    size_t prompt_length = 0, token_count = 0, output_length = 0;
    CHECK(argc == 2);
    CHECK(g4w_stock_open(L"Z:\\g4w-does-not-exist.gguf", &model) == G4W_STOCK_VERIFY_FAILED && model == NULL);
    CHECK(g4w_stock_open(argv[1], &model) == G4W_STOCK_OK);
    CHECK(g4w_stock_open(argv[1], &second) == G4W_STOCK_BUSY && second == NULL);
    CHECK(g4w_stock_tokenize(model, "</s>", 4, tokens, 128, &token_count) == G4W_STOCK_OK);
    CHECK(token_count == 3 && tokens[0] == 522 && tokens[1] == 82 && tokens[2] == 29);
    CHECK(g4w_stock_render(model, "You are a precise coding assistant.", "Return the sum of 19 and 23.",
                           prompt, sizeof(prompt), &prompt_length) == G4W_STOCK_OK);
    CHECK(prompt_length == sizeof(expected_prompt) - 1 && memcmp(prompt, expected_prompt, prompt_length) == 0);
    CHECK(g4w_stock_tokenize(model, prompt, prompt_length, tokens, 128, &token_count) == G4W_STOCK_OK);
    CHECK(token_count == sizeof(expected_tokens) / sizeof(expected_tokens[0]) &&
          memcmp(tokens, expected_tokens, sizeof(expected_tokens)) == 0);
    output_length = 777;
    CHECK(g4w_stock_generate(model, tokens, token_count, output, 1, &output_length) == G4W_STOCK_CAPACITY && output_length == 777);
    CHECK(g4w_stock_generate(model, tokens, token_count, output, sizeof(output), &output_length) == G4W_STOCK_OK);
    CHECK(output_length == strlen("The sum of 19 and 23 is 42.") &&
          memcmp(output, "The sum of 19 and 23 is 42.", output_length) == 0);
    g4w_stock_close(model);
    puts("patched backend plain prompt, token IDs and greedy output match reference");
    return 0;
}
