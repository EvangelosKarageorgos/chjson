/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#ifndef CHJSON_COMMON_H
#define CHJSON_COMMON_H
#ifdef __cplusplus
extern "C" {
#endif
#include "stddef.h"

/* ----- Array input buffer ----- */

/*
    function that can fill a byte buffer

    the first argument represents the data source object
    the second argument represents a pre-allocated byte buffer to write the data to
    the third argument represents the number of bytes to be written
    the return value is the number of bytes actually written to the buffer
*/
typedef size_t (*Input_Buffer_Fill_Func) (void*, unsigned char*, size_t);

/*
    function that probes if the data source is out of data

    the argument represents the data source object
    the return value is non-zero if the data source is empty; zero otherwise
*/
typedef int (*Input_Buffer_Eof_Func) (void*);


/* ----- FILE input buffer ----- */

/* Input_Buffer_Fill_Func implementation */
size_t Input_Buffer_Fill_File(void* fp, unsigned char * buffer, size_t n_bytes);

/* Input_Buffer_Eof_Func implementation */
int Input_Buffer_Eof_File(void* fp);


/* ----- byte array buffer ----- */

typedef struct ArrayBuffer{
    unsigned char * buffer;
    size_t buffer_size;
    size_t seek;
}ArrayBuffer;

/* Input_Buffer_Fill_Func implementation */
size_t Input_Buffer_Fill_Array(void* array_buffer_ptr, unsigned char * buffer, size_t n_bytes);


/* Input_Buffer_Eof_Func implementation */
int Input_Buffer_Eof_Array(void* array_buffer_ptr);

#ifdef __cplusplus
}
#endif

#endif
