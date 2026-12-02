/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include <stdio.h>
#include <stdlib.h>

#include "utf8.h"
#include "string.h"
#include "chjson.h"

void UTF8_TEST_test_buffer_sizes();
void UTF8_TEST_test_error_cases();
void UTF8_TEST_test_entire_range();
void UTF8_TEST_file_decode_test(char* filename, size_t input_buffer_size, size_t results_buffer_size);

void CHJSON_TEST_Tokenizer_Cases();
void CHJSON_TEST_Tokenizer_Errors();

int main()
{
    /* UTF8_TEST_test_buffer_sizes(); */
    /* UTF8_TEST_test_error_cases(); */
    /* UTF8_TEST_test_entire_range(); */
    /* UTF8_TEST_file_decode_test("test.txt", 3, 2); */
    CHJSON_TEST_Tokenizer_Cases();
    CHJSON_TEST_Tokenizer_Errors();
    return 0;
}
