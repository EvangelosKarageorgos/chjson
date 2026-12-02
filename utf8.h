/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#ifndef CHJSON_UTF8_H
#define CHJSON_UTF8_H
#ifdef __cplusplus
extern "C" {
#endif
#include "stddef.h"

#define UTF8_DECODER_ERROR_NO_ERROR 0
#define UTF8_DECODER_ERROR_INVALID_CHARACTER_0xFF 1
#define UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED 2
#define UTF8_DECODER_ERROR_INVALID_CODEPOINT 4
#define UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED 8
#define UTF8_DECODER_ERROR_5_BYTE_CODEPOINT 16
#define UTF8_DECODER_ERROR_UTF16_SURROGATE_PAIR_VALUES 32
#define UTF8_DECODER_ERROR_MISALIGNED_CHARACTER 64
#define UTF8_DECODER_ERROR_ABRUPT_END 128

typedef struct UTF8_Decoder_State_Result{
    unsigned long long codepoint;
    size_t n_bytes;
    int errors;
}UTF8_Decoder_State_Result;

typedef struct UTF8_Decoder_State{
    /* ------- fields the user interacts with ------- */

    int requires_input;                      /* if non-zero, call UTF8_Decoder_Feed_Input() to feed input data */
    int requires_results_buffer_flushing;    /* if non-zero, call CHJSON_Tokenizer_Update_And_Flush_Results() to update results buffer */

    unsigned char *input_buffer;             /* input byte buffer */
    size_t input_buffer_start;               /* offset to start reading from */
    size_t input_buffer_end;                 /* total size of the input buffer */

    UTF8_Decoder_State_Result* results;      /* results buffer */
    size_t n_results;                        /* number of results to read */
    size_t max_n_results;                    /* total size of results buffer */


    /* ------- fields the user doesn't directly interact with ------- */

    int status;

    size_t bytes_to_read;
    int next_error;

}UTF8_Decoder_State;


/* -----  Core UTF8 Decoder functions ----- */

void UTF8_Decoder_Initialize(UTF8_Decoder_State *state);

void UTF8_Decoder_Feed_Input(UTF8_Decoder_State *state, unsigned char* buffer, int buffer_size);

void UTF8_Decoder_Update_And_Flush_Results(UTF8_Decoder_State *state, UTF8_Decoder_State_Result* buffer, size_t buffer_size);

void UTF8_Decoder_Execute(UTF8_Decoder_State* state);

void UTF8_Decoder_Finalize_Results(UTF8_Decoder_State* state);


/* -----  Auxiliary UTF8 Decoder functions ----- */

/*
    function that can fill a byte buffer

    the first argument represents the data source object
    the second argument represents a pre-allocated byte buffer to write the data to
    the third argument represents the number of bytes to be written
    the return value is the number of bytes actually written to the buffer
*/
typedef size_t (*UTF8_Input_Buffer_Fill_Func) (void*, unsigned char*, size_t);

/*
    function that probes if the data source is out of data

    the argument represents the data source object
    the return value is non-zero if the data source is empty; zero otherwise
*/
typedef int (*UTF8_Input_Buffer_Eof_Func) (void*);

/*
    function that consumes unicode codepoints

    the first argument is a general-purpose parameter
    the second argument is a pre-allocated buffer of codepoint results
    the third argument is the number of results available.

    the assumption is that you must consume ALL result values, as they are temporary

    returns zero to stop tokenizing, non-zero to continue
*/
typedef int (*UTF8_Decoder_Consume_Func) (void*, UTF8_Decoder_State_Result*, size_t);

/*
    function that automatically consumes a utf-8 input stream and repeatedly calls a custom function that processes the character codepoints

    Arguments:
        input_buffer_fill: a function that fills an input buffer from the input stream
        input_buffer_eof: a function that determines when the input stream ends
        input_buffer_obj: an object that represents the input stream
        consumer: the custom function that consumes the results
        consumer_param: custom parameter to the consumer function
        input_buffer_size: the size of the input buffer
        results_buffer_size: the size of the results buffer

    Returns 0 if decoding stopped abruptly, non-zero if decoded the whole input
*/
int UTF8_Decoder_Consume(UTF8_Input_Buffer_Fill_Func input_buffer_fill, UTF8_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, UTF8_Decoder_Consume_Func consumer, void* consumer_param, size_t input_buffer_size, size_t results_buffer_size);


/* ----- Core UTF8 Encoder functions ----- */

void UTF8_Encoder_Encode_N_Bytes(unsigned long long codepoint, size_t n_bytes, unsigned char* buffer);

size_t UTF8_Encoder_Get_Number_Of_Bytes(unsigned long long codepoint);

size_t UTF8_Encoder_Encode_Single(unsigned long long codepoint, unsigned char * buffer);

#ifdef __cplusplus
}
#endif
#endif
