/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include <stdio.h>
#include <stdlib.h>

#include "utf8.h"
#include "common.h"

/* ----- file buffer ----- */



/* UTF8_Decoder_Consume_Func implementation */
int UTF8_TEST_consume_detailed_print(void* param, UTF8_Decoder_State_Result* results, size_t n_results){
    size_t i;
    if(n_results > 0){
        for(i=0; i<n_results; i++){
            printf("(e:%i,l:%u|%u) ", results[i].errors, results[i].n_bytes, (unsigned int)results[i].codepoint);
        }
        printf("\n");
    }
    return 1;
}

typedef struct compare_sequences_state{
    unsigned long long * buffer;
    size_t buffer_size;
    size_t seek;
    size_t correct;

    int check_errors;
    int * errors_buffer;
    size_t correct_errors;
}compare_sequences_state;


/* UTF8_Decoder_Consume_Func implementation */
int UTF8_TEST_consume_compare_sequences(void* param, UTF8_Decoder_State_Result* results, size_t n_results){
    size_t i;
    unsigned long long t, b;
    int e;
    compare_sequences_state* baseline = param;


    for(i=0; i<n_results; i++){
        if(baseline->seek >= baseline->buffer_size){
            printf("More results than baseline\n");
            return 1;
        }
        b = baseline->buffer[baseline->seek++];
        t = results[i].codepoint;
        e = results[i].errors;
        if(b == t){
            baseline->correct++;
        } else {
            printf("Difference in value: %u != %u\n", (unsigned int)b, (unsigned int)t);
        }
        if(baseline->check_errors != 0){
            if(baseline->errors_buffer[baseline->seek-1] == e){
                baseline->correct_errors++;
            } else {
                printf("Difference in error for value %u: %i != %i\n", (unsigned int)b, baseline->errors_buffer[baseline->seek-1], e);
            }
        }
    }
    return 1;
}

void UTF8_TEST_sequence_compare_decode_test(unsigned char * source_buffer, size_t source_buffer_len, unsigned long long * baseline_buffer, size_t baseline_buffer_len, size_t input_buffer_size, size_t results_buffer_size){
    ArrayBuffer input;
    input.buffer = source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    compare_sequences_state baseline;
    baseline.buffer = baseline_buffer;
    baseline.buffer_size = baseline_buffer_len;
    baseline.seek = 0;
    baseline.correct = 0;
    baseline.check_errors = 0;

    UTF8_Decoder_Consume(&Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &UTF8_TEST_consume_compare_sequences, &baseline, input_buffer_size, results_buffer_size);
    if(baseline.seek < baseline.buffer_size){
         printf("Less results than baseline\n");
    }
    if(baseline.correct == baseline_buffer_len){
        printf("Test successful (%u/%u)\n", baseline.correct, baseline_buffer_len);
    } else {
        printf("Test UNSUCCESSFUL (%u/%u)\n", baseline.correct, baseline_buffer_len);
    }
}

void UTF8_TEST_sequence_compare_errors_decode_test(unsigned char * source_buffer, size_t source_buffer_len, unsigned long long * baseline_buffer, size_t baseline_buffer_len, size_t input_buffer_size, size_t results_buffer_size){
    size_t i;
    ArrayBuffer input;
    input.buffer = source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    unsigned long long *baseline_codepoints_buffer = malloc(sizeof(unsigned long long) * baseline_buffer_len);
    int *baseline_errors_buffer = malloc(sizeof(int) * baseline_buffer_len);

    for(i=0; i<baseline_buffer_len; i++){
        baseline_codepoints_buffer[i] = baseline_buffer[i*3+0];
        baseline_errors_buffer[i] = (int)baseline_buffer[i*3+1];
    }

    compare_sequences_state baseline;
    baseline.buffer = baseline_codepoints_buffer;
    baseline.buffer_size = baseline_buffer_len;
    baseline.seek = 0;
    baseline.correct = 0;
    baseline.check_errors = 1;
    baseline.errors_buffer = baseline_errors_buffer;
    baseline.correct_errors = 0;

    UTF8_Decoder_Consume(&Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &UTF8_TEST_consume_compare_sequences, &baseline, input_buffer_size, results_buffer_size);
    if(baseline.seek < baseline.buffer_size){
         printf("Less results than baseline\n");
    }
    if(baseline.correct == baseline_buffer_len){
        printf("Test successful (%u/%u)\n", baseline.correct, baseline_buffer_len);
    } else {
        printf("Test UNSUCCESSFUL (%u/%u)\n", baseline.correct, baseline_buffer_len);
    }
    if(baseline.correct_errors == baseline_buffer_len){
        printf("Test errors successful (%u/%u)\n", baseline.correct_errors, baseline_buffer_len);
    } else {
        printf("Test errors UNSUCCESSFUL (%u/%u)\n", baseline.correct_errors, baseline_buffer_len);
    }

    free(baseline_codepoints_buffer);
    free(baseline_errors_buffer);
}


void UTF8_TEST_file_decode_test(char* filename, size_t input_buffer_size, size_t results_buffer_size){
    FILE *fp = fopen(filename, "rb");
    UTF8_Decoder_Consume(&Input_Buffer_Fill_File, &Input_Buffer_Eof_File, fp, &UTF8_TEST_consume_detailed_print, NULL, input_buffer_size, results_buffer_size);
    fclose(fp);
}

void UTF8_TEST_simple_codepoints_test(unsigned char * utf8_input, size_t utf8_input_len, unsigned long long * codepoints_input, size_t codepoints_input_len){
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 1000, 1000);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 13, 1000);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 1000, 13);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 7, 5);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 5, 7);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 1, 5);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 7, 1);
    UTF8_TEST_sequence_compare_decode_test(utf8_input, utf8_input_len, codepoints_input, codepoints_input_len, 1, 1);
}

void UTF8_TEST_test_buffer_sizes(){
    unsigned long long codepoints_1[] = {100, 101, 102, 103, 104, 105, 106, 1000, 1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1011, 1012, 10000, 10001, 10002, 10003, 10004, 10005, 10006, 10007, 60000, 60001, 60002, 60003, 60004, 60005, 1000000, 1000001, 1000002, 1000003, 1000004, 1000005, 1000006, 1000007};
    unsigned char utf8_input_1[] = {100, 101, 102, 103, 104, 105, 106, 207, 168, 207, 169, 207, 170, 207, 171, 207, 172, 207, 173, 207, 174, 207, 175, 207, 176, 207, 177, 207, 178, 207, 179, 207, 180, 226, 156, 144, 226, 156, 145, 226, 156, 146, 226, 156, 147, 226, 156, 148, 226, 156, 149, 226, 156, 150, 226, 156, 151, 238, 169, 160, 238, 169, 161, 238, 169, 162, 238, 169, 163, 238, 169, 164, 238, 169, 165, 243, 180, 137, 128, 243, 180, 137, 129, 243, 180, 137, 130, 243, 180, 137, 131, 243, 180, 137, 132, 243, 180, 137, 133, 243, 180, 137, 134, 243, 180, 137, 135};

    UTF8_TEST_simple_codepoints_test(utf8_input_1, sizeof(utf8_input_1), codepoints_1, sizeof(codepoints_1) / sizeof(codepoints_1[0]));

    unsigned long long codepoints_2[] = {100, 1000, 101, 1001, 102, 1002, 103, 1003, 104, 1004, 105, 1005, 106, 1006, 1007, 10000, 1008, 10001, 1009, 10002, 1010, 10003, 1011, 10004, 1012, 10005, 10006, 10007, 60000, 1000000, 60001, 1000001, 60002, 1000002, 60003, 1000003, 60004, 1000004, 60005, 1000005, 1000006, 1000007};
    unsigned char utf8_input_2[] = {100, 207, 168, 101, 207, 169, 102, 207, 170, 103, 207, 171, 104, 207, 172, 105, 207, 173, 106, 207, 174, 207, 175, 226, 156, 144, 207, 176, 226, 156, 145, 207, 177, 226, 156, 146, 207, 178, 226, 156, 147, 207, 179, 226, 156, 148, 207, 180, 226, 156, 149, 226, 156, 150, 226, 156, 151, 238, 169, 160, 243, 180, 137, 128, 238, 169, 161, 243, 180, 137, 129, 238, 169, 162, 243, 180, 137, 130, 238, 169, 163, 243, 180, 137, 131, 238, 169, 164, 243, 180, 137, 132, 238, 169, 165, 243, 180, 137, 133, 243, 180, 137, 134, 243, 180, 137, 135};

    UTF8_TEST_simple_codepoints_test(utf8_input_2, sizeof(utf8_input_2), codepoints_2, sizeof(codepoints_2) / sizeof(codepoints_2[0]));

    unsigned long long codepoints_3[] = {100, 1000, 10000, 60000, 1000000, 101, 1001, 10001, 60001, 1000001, 102, 1002, 10002, 60002, 1000002, 103, 1003, 10003, 60003, 1000003, 104, 1004, 10004, 60004, 1000004, 105, 1005, 10005, 60005, 1000005, 106, 1006, 10006, 1000006, 1007, 10007, 1000007, 1008, 1009, 1010, 1011, 1012};
    unsigned char utf8_input_3[] = {100, 207, 168, 226, 156, 144, 238, 169, 160, 243, 180, 137, 128, 101, 207, 169, 226, 156, 145, 238, 169, 161, 243, 180, 137, 129, 102, 207, 170, 226, 156, 146, 238, 169, 162, 243, 180, 137, 130, 103, 207, 171, 226, 156, 147, 238, 169, 163, 243, 180, 137, 131, 104, 207, 172, 226, 156, 148, 238, 169, 164, 243, 180, 137, 132, 105, 207, 173, 226, 156, 149, 238, 169, 165, 243, 180, 137, 133, 106, 207, 174, 226, 156, 150, 243, 180, 137, 134, 207, 175, 226, 156, 151, 243, 180, 137, 135, 207, 176, 207, 177, 207, 178, 207, 179, 207, 180};

    UTF8_TEST_simple_codepoints_test(utf8_input_3, sizeof(utf8_input_3), codepoints_3, sizeof(codepoints_3) / sizeof(codepoints_3[0]));
}

void UTF8_TEST_print_decode_test(unsigned char * source_buffer, size_t source_buffer_len, size_t input_buffer_size, size_t results_buffer_size){
    ArrayBuffer input;
    input.buffer = source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    UTF8_Decoder_Consume(&Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &UTF8_TEST_consume_detailed_print, NULL, input_buffer_size, results_buffer_size);
}

void UTF8_TEST_codepoints_and_errors_test(unsigned long long * codepoints_errors_bytes, size_t codepoints_errors_bytes_len){
    unsigned char * utf8_buffer = malloc(sizeof(unsigned char) * codepoints_errors_bytes_len * 8);
    size_t utf8_buffer_len = 0;
    size_t i;
    size_t n;
    unsigned char* buf = utf8_buffer;
    for(i=0; i<codepoints_errors_bytes_len; i++){
        if(codepoints_errors_bytes[i*3+2] == 0){
            n = UTF8_Encoder_Encode_Single(codepoints_errors_bytes[i*3+0], buf);
        } else {
            n = codepoints_errors_bytes[i*3+2];
            UTF8_Encoder_Encode_N_Bytes(codepoints_errors_bytes[i*3+0], n, buf);
        }
        utf8_buffer_len += n;
        buf = &(buf[n]);
    }

    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 1000, 1000);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 13, 1000);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 1000, 13);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 7, 5);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 5, 7);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 1, 5);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 7, 1);
    UTF8_TEST_sequence_compare_errors_decode_test(utf8_buffer, utf8_buffer_len, codepoints_errors_bytes, codepoints_errors_bytes_len, 1, 1);

    free(utf8_buffer);
}

void UTF8_TEST_test_error_cases(){
    unsigned long long codepoints_errors_bytes_1[] = {
        0xFF, UTF8_DECODER_ERROR_NO_ERROR, 0, /* 2-byte valid */
        0xD7FF, UTF8_DECODER_ERROR_NO_ERROR, 0, /* 3-byte valid */
        0xD800, UTF8_DECODER_ERROR_UTF16_SURROGATE_PAIR_VALUES, 0, /* 3-byte surrogate pair values */
        0xDFFF, UTF8_DECODER_ERROR_UTF16_SURROGATE_PAIR_VALUES, 0, /* 3-byte surrogate pair values */
        0xE000, UTF8_DECODER_ERROR_NO_ERROR, 0, /* 3-byte valid */

        0x10FFFF, UTF8_DECODER_ERROR_NO_ERROR, 0, /* 4-byte valid */
        0x110000, UTF8_DECODER_ERROR_INVALID_CODEPOINT, 0, /* 4-byte invalid range */
        0x1FFFFF, UTF8_DECODER_ERROR_INVALID_CODEPOINT, 0, /* 4-byte invalid range */
        0x200000, UTF8_DECODER_ERROR_INVALID_CODEPOINT | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED, 0, /* 5-byte extended range */

        0x3FFFFFF, UTF8_DECODER_ERROR_INVALID_CODEPOINT | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED, 0, /* 5-byte extended range */
        0x4000000, UTF8_DECODER_ERROR_INVALID_CODEPOINT | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED, 0, /* 6-byte extended range */
        0x7FFFFFFF, UTF8_DECODER_ERROR_INVALID_CODEPOINT | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED, 0, /* 6-byte extended range */
        0x80000000, UTF8_DECODER_ERROR_INVALID_CODEPOINT | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED | UTF8_DECODER_ERROR_5_BYTE_CODEPOINT, 0 /* 7 byte extended range */
    };

    UTF8_TEST_codepoints_and_errors_test(codepoints_errors_bytes_1, sizeof(codepoints_errors_bytes_1) / sizeof(codepoints_errors_bytes_1[0]) / 3);

    unsigned long long codepoints_errors_bytes_2[] = {
        0x2D, UTF8_DECODER_ERROR_NO_ERROR, 1, /* 1-byte */
        0x2D, UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED, 2, /* 1-byte no significant bit */
        0x5A, UTF8_DECODER_ERROR_NO_ERROR, 1, /* 1-byte */
        0x5A, UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED, 2, /* 1-byte has significant bit in first byte*/
        0xCCD, UTF8_DECODER_ERROR_NO_ERROR, 3, /* 3-byte, no significant bit */
        0x199A, UTF8_DECODER_ERROR_NO_ERROR, 3, /* 3-byte, significant bit valid */
        0x666, UTF8_DECODER_ERROR_NO_ERROR, 2, /* 2-byte, significant bit valid */
        0x666, UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED, 3, /* 2-byte, no significant bit */
        0x679F, UTF8_DECODER_ERROR_NO_ERROR, 3, /* 3-byte, significant bit valid */
        0x679F, UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED, 4, /* 3-byte no significant bit */
        0x19999, UTF8_DECODER_ERROR_NO_ERROR, 4, /* 4-byte no significant bit*/
        0xCCCCC, UTF8_DECODER_ERROR_NO_ERROR, 4, /* 4-byte, significant bit valid */
        0xCCCCC, UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED | UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED, 5 /* 4-byte */
    };

    UTF8_TEST_codepoints_and_errors_test(codepoints_errors_bytes_2, sizeof(codepoints_errors_bytes_2) / sizeof(codepoints_errors_bytes_2[0]) / 3);

}


typedef struct range_test_state{
    unsigned char buffer[100];

}range_test_state;


void UTF8_TEST_test_entire_range(){
    unsigned long long range_1[2] = {0x00000000, 0x0000007F};  /* 1 byte */
    unsigned long long range_2[2] = {0x00000080, 0x000007FF};  /* 2 bytes */
    unsigned long long range_3[2] = {0x0000D800, 0x0000DFFF};  /* 3 bytes invalid for surrogate pairs*/
    unsigned long long range_4[2] = {0x0000E000, 0x0000FFFF};  /* 3 bytes */
    unsigned long long range_5[2] = {0x00010000, 0x0010FFFF};  /* 4 bytes valid */
    unsigned long long range_6[2] = {0x00110000, 0x001FFFFF};  /* 4 bytes invalid range*/
    unsigned long long range_7[2] = {0x00200000, 0x03FFFFFF};  /* 5 bytes invalid range*/
    unsigned long long range_8[2] = {0x04000000, 0x7FFFFFFF};  /* 6 bytes invalid range*/
    unsigned long long range_9[2] = {0x80000000, 0xFFFFFFFFF}; /* 7 bytes invalid range, codepoints over 32 bit*/



}


