/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include "common.h"
#include "string.h"
#include "Stdio.h"

/* UTF8_Input_Buffer_Fill_Func implementation */
size_t Input_Buffer_Fill_File(void* fp, unsigned char * buffer, size_t n_bytes){
    return fread(buffer, 1, n_bytes, fp);
}

/* UTF8_Input_Buffer_Eof_Func implementation */
int Input_Buffer_Eof_File(void* fp){
    return feof((FILE*)(fp));
}


/* UTF8_Input_Buffer_Fill_Func implementation */
size_t Input_Buffer_Fill_Array(void* array_buffer_ptr, unsigned char * buffer, size_t n_bytes){
    ArrayBuffer* array_buffer = array_buffer_ptr;
    if(array_buffer->seek + n_bytes >= array_buffer->buffer_size){
        n_bytes = array_buffer->buffer_size - array_buffer->seek;
    }
    if(n_bytes > 0){
        memcpy(buffer, &(array_buffer->buffer[array_buffer->seek]), n_bytes);
        array_buffer->seek += n_bytes;
    }
    return n_bytes;
}

/* UTF8_Input_Buffer_Eof_Func implementation */
int Input_Buffer_Eof_Array(void* array_buffer_ptr){
    ArrayBuffer* array_buffer = array_buffer_ptr;
    if(array_buffer->seek >= array_buffer->buffer_size){
        return 1;
    } else {
        return 0;
    }
}
