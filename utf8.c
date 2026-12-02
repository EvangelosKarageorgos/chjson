/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include "utf8.h"
#include "stddef.h"
#include "stdlib.h"


#define UTF8_DECODER_STATUS_IDLE 0
#define UTF8_DECODER_STATUS_IN_PROGRESS 1


/* -----  Core UTF8 Decoder functions ----- */

void UTF8_Decoder_Initialize(UTF8_Decoder_State *state){
    state->input_buffer = NULL;
    state->input_buffer_start = 0;
    state->input_buffer_end = 0;
    state->status = UTF8_DECODER_STATUS_IDLE;
    state->requires_input = 1;
    state->requires_results_buffer_flushing = 1;
    state->n_results = 0;
    state->max_n_results = 0;
    state->next_error = UTF8_DECODER_ERROR_NO_ERROR;
}

void UTF8_Decoder_Feed_Input(UTF8_Decoder_State *state, unsigned char* buffer, int buffer_size){
    if(buffer_size == 0){
        return;
    }
    state->input_buffer = buffer;
    state->input_buffer_start = 0;
    state->input_buffer_end = buffer_size;
    state->requires_input = 0;
}

void UTF8_Decoder_Update_And_Flush_Results(UTF8_Decoder_State *state, UTF8_Decoder_State_Result* buffer, size_t buffer_size){
    if(buffer_size == 0){
        return;
    }
    if(state->status == UTF8_DECODER_STATUS_IN_PROGRESS && state->n_results > 0){
        buffer[0] = state->results[state->n_results];
        state->n_results = 0;
    } else {
        state->n_results = 0;
    }
    state->results = buffer;
    state->max_n_results = buffer_size;
    if(state->status != UTF8_DECODER_STATUS_IN_PROGRESS){
        state->results[0].errors = UTF8_DECODER_ERROR_NO_ERROR;
        state->status = UTF8_DECODER_STATUS_IDLE;
    }
    state->requires_results_buffer_flushing = 0;
}

void UTF8_Decoder_Finalize_Results(UTF8_Decoder_State* state){
    UTF8_Decoder_State_Result* current;
    if(state->status == UTF8_DECODER_STATUS_IN_PROGRESS){
        if(state->max_n_results > 0){
            current = &(state->results[state->n_results-1]);
            state->n_results++;
            current->errors = current->errors | UTF8_DECODER_ERROR_ABRUPT_END;
            current->codepoint = (current->codepoint << (6 * state->bytes_to_read));
            state->bytes_to_read = 0;
        }
        state->status = UTF8_DECODER_STATUS_IDLE;
    }
}

void UTF8_Decoder_Execute(UTF8_Decoder_State* state){
    unsigned char code_point;
    unsigned char current_byte;
    UTF8_Decoder_State_Result* current = NULL;

    /* if in progress, temporarily increase n_results to make it valid */
    if(state->status == UTF8_DECODER_STATUS_IN_PROGRESS){
        state->n_results++;
    }

    if(state->max_n_results > 0) {
        /* if the status is in progress, update the current result, else update the next result */
        if(state->status == UTF8_DECODER_STATUS_IN_PROGRESS){
            current = &(state->results[state->n_results-1]);
        } else {
            current = &(state->results[state->n_results]);
        }
    }

    while(1){
        /* if input buffer is empty, request new data */
        if(state->input_buffer_end <= state->input_buffer_start){
            state->requires_input = 1;
        }

        /* if results buffer is empty (potentially corrected for the in-progress status), request result buffer */
        if((state->status == UTF8_DECODER_STATUS_IDLE && state->n_results >= state->max_n_results) ||
           (state->status == UTF8_DECODER_STATUS_IN_PROGRESS && state->n_results > state->max_n_results)){
            state->requires_results_buffer_flushing = 1;
        }

        /* if needs input or results buffer, exit */
        if(state->requires_input != 0 || state->requires_results_buffer_flushing != 0){
            break;
        }

        /* state machine */
        switch(state->status){
        case UTF8_DECODER_STATUS_IDLE:
            /* read byte */
            current_byte = state->input_buffer[state->input_buffer_start];

            /* advance read buffer */
            state->input_buffer_start++;

            /* advance results buffer */
            current = &(state->results[state->n_results]);
            state->n_results++;

            /* init result */
            current->n_bytes = 1;
            current->errors = state->next_error;
            state->next_error = UTF8_DECODER_ERROR_NO_ERROR;

            /* decode byte */
            if((current_byte & 0x80) == 0){ /* ANSI */
                current->codepoint = (unsigned long long)(current_byte);

            } else if((current_byte & 0xE0) == 0xC0){ /* 2-byte encoding */
                code_point = current_byte & 0x1f;
                /* if less than encoded 2 bits, it should be a 1-byte encoding */
                if (code_point < 2) {
                    current->errors = UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED;
                }
                current->codepoint = code_point;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 1;
            } else if((current_byte & 0xF0) == 0xE0){ /* 3-byte encoding */
                code_point = current_byte & 0x0f;
                current->codepoint = code_point;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 2;
            } else if((current_byte & 0xF8) == 0xF0){ /* 4-byte encoding */
                code_point = current_byte & 0x07;
                current->codepoint = code_point;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 3;
            } else if((current_byte & 0xFC) == 0xF8){ /* 5-byte encoding (not supported in the standard) */
                code_point = current_byte & 0x03;
                current->codepoint = code_point;
                current->errors = current->errors | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 4;
            } else if((current_byte & 0xFE) == 0xFC){ /* 6-byte encoding (not supported in the standard) */
                code_point = current_byte & 0x01;
                current->codepoint = code_point;
                current->errors = current->errors | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 5;
            } else if((current_byte & 0xFF) == 0xFE){ /* 7-byte encoding (not supported in the standard) */
                current->codepoint = 0;
                current->errors = current->errors | UTF8_DECODER_ERROR_NON_STANDARD_EXTENDED;
                current->errors = current->errors | UTF8_DECODER_ERROR_5_BYTE_CODEPOINT;
                state->status = UTF8_DECODER_STATUS_IN_PROGRESS;
                state->bytes_to_read = 6;
            } else if((current_byte & 0xC0) == 0x80){ /* misaligned character (part of other character's encoding) */
                state->next_error = UTF8_DECODER_ERROR_MISALIGNED_CHARACTER;
                /* don't advance result */
                state->n_results--;
            } else { /* Invalid character 0xFF */
                current->errors = UTF8_DECODER_ERROR_INVALID_CHARACTER_0xFF;
                current->codepoint = 0xFF;
            }
            break;
        case UTF8_DECODER_STATUS_IN_PROGRESS:
            /* read byte */
            current_byte = state->input_buffer[state->input_buffer_start];

            /* update result */
            if((current_byte & 0xC0) == 0x80){
                /* advance read buffer */
                state->input_buffer_start++;

                /* merge codepoint */
                code_point = current_byte & 0x3f;
                if(current->codepoint == 0 && code_point < ((0x80 >> state->bytes_to_read))){
                    current->errors = current->errors | UTF8_DECODER_ERROR_NON_STANDARD_MORE_BYTES_THAN_NEEDED;
                }
                current->n_bytes++;
                current->codepoint = (current->codepoint << 6) | code_point;
                state->bytes_to_read--;

                /* if all bytes were read, finish result */
                if(state->bytes_to_read == 0){
                    if(current->codepoint >= 0xD800 && current->codepoint <= 0xDFFF){
                        current->errors = current->errors | UTF8_DECODER_ERROR_UTF16_SURROGATE_PAIR_VALUES;
                    } else if(current->codepoint >= 0x110000){
                        current->errors = current->errors | UTF8_DECODER_ERROR_INVALID_CODEPOINT;
                    }
                    /* go to initial state */
                    state->status = UTF8_DECODER_STATUS_IDLE;
                }
            } else {
                /* don't advance read buffer, just finish result */
                current->errors = current->errors | UTF8_DECODER_ERROR_ABRUPT_END;
                current->codepoint = (current->codepoint << (6 * state->bytes_to_read));
                if(current->codepoint >= 0xD800 && current->codepoint <= 0xDFFF){
                    current->errors = current->errors | UTF8_DECODER_ERROR_UTF16_SURROGATE_PAIR_VALUES;
                } else if(current->codepoint >= 0x110000){
                    current->errors = current->errors | UTF8_DECODER_ERROR_INVALID_CODEPOINT;
                }
                state->bytes_to_read = 0;

                /* go to initial state */
                state->status = UTF8_DECODER_STATUS_IDLE;
            }
            break;
        default:
            break;
        }
    }
    /* if in progress, temporarily decrease n_results to make it valid */
    if(state->status == UTF8_DECODER_STATUS_IN_PROGRESS){
        state->n_results--;
    }
}


/* -----  Auxiliary UTF8 Decoder functions ----- */

int UTF8_Decoder_Consume(UTF8_Input_Buffer_Fill_Func input_buffer_fill, UTF8_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, UTF8_Decoder_Consume_Func consumer, void* consumer_param, size_t input_buffer_size, size_t results_buffer_size){
    size_t n;
    unsigned char * input_buffer;

    UTF8_Decoder_State decoder_state; /* decoder state */
    UTF8_Decoder_State_Result * decoder_results; /* results buffer */

    /* allocate buffers */
    input_buffer = malloc(sizeof(unsigned char) * (input_buffer_size + 1));
    decoder_results = malloc(sizeof(UTF8_Decoder_State_Result) * (results_buffer_size));

    /* initialize the decoder state */
    UTF8_Decoder_Initialize(&decoder_state);

    while(1){
        /* if the result buffer is full, display its contents, and update it */
        if(decoder_state.requires_results_buffer_flushing != 0){
            /* if there are results, print them */
            if(decoder_state.n_results > 0){
                if(consumer(consumer_param, decoder_state.results, decoder_state.n_results) == 0){
                    free(input_buffer);
                    free(decoder_results);
                    return 0;
                }
            }

            /* update the results buffer */
            UTF8_Decoder_Update_And_Flush_Results(&decoder_state, decoder_results, results_buffer_size);
        }

        /* if read buffer requires data, read more data */
        if(decoder_state.requires_input != 0){
            if(input_buffer_eof(input_buffer_obj) == 0){
                n = input_buffer_fill(input_buffer_obj, input_buffer, input_buffer_size);
                UTF8_Decoder_Feed_Input(&decoder_state, input_buffer, n);
            } else {
                break;
            }
        }

        /* run UTF8 decoding */
        UTF8_Decoder_Execute(&decoder_state);
    }

    /* finalize results buffer */
    UTF8_Decoder_Finalize_Results(&decoder_state);

    /* if there are results, print them */
    if(decoder_state.n_results > 0){
        if(consumer(consumer_param, decoder_state.results, decoder_state.n_results) == 0){
            free(input_buffer);
            free(decoder_results);
            return 0;
        }
    }

    free(input_buffer);
    free(decoder_results);
    return 1;
}


/* ----- Core UTF8 Encoder functions ----- */

void UTF8_Encoder_Encode_N_Bytes(unsigned long long codepoint, size_t n_bytes, unsigned char* buffer){
    switch(n_bytes){
    case 1:
        buffer[0] = (unsigned char)(codepoint & 0xff);
        break;
    case 2:
        buffer[0] = (unsigned char)(((codepoint >> 6) & 0x1F) | 0xC0);
        buffer[1] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    case 3:
        buffer[0] = (unsigned char)(((codepoint >> 12) & 0x0F) | 0xE0);
        buffer[1] = (unsigned char)(((codepoint >> 6) & 0x3F) | 0x80);
        buffer[2] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    case 4:
        buffer[0] = (unsigned char)(((codepoint >> 18) & 0x07) | 0xF0);
        buffer[1] = (unsigned char)(((codepoint >> 12) & 0x3F) | 0x80);
        buffer[2] = (unsigned char)(((codepoint >> 6) & 0x3F) | 0x80);
        buffer[3] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    case 5:
        buffer[0] = (unsigned char)(((codepoint >> 24) & 0x03) | 0xF8);
        buffer[1] = (unsigned char)(((codepoint >> 18) & 0x3F) | 0x80);
        buffer[2] = (unsigned char)(((codepoint >> 12) & 0x3F) | 0x80);
        buffer[3] = (unsigned char)(((codepoint >> 6) & 0x3F) | 0x80);
        buffer[4] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    case 6:
        buffer[0] = (unsigned char)(((codepoint >> 30) & 0x01) | 0xFC);
        buffer[1] = (unsigned char)(((codepoint >> 24) & 0x3F) | 0x80);
        buffer[2] = (unsigned char)(((codepoint >> 18) & 0x3F) | 0x80);
        buffer[3] = (unsigned char)(((codepoint >> 12) & 0x3F) | 0x80);
        buffer[4] = (unsigned char)(((codepoint >> 6) & 0x3F) | 0x80);
        buffer[5] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    case 7:
        buffer[0] = 0xFE;
        buffer[1] = (unsigned char)(((codepoint >> 30) & 0x3F) | 0x80);
        buffer[2] = (unsigned char)(((codepoint >> 24) & 0x3F) | 0x80);
        buffer[3] = (unsigned char)(((codepoint >> 18) & 0x3F) | 0x80);
        buffer[4] = (unsigned char)(((codepoint >> 12) & 0x3F) | 0x80);
        buffer[5] = (unsigned char)(((codepoint >> 6) & 0x3F) | 0x80);
        buffer[6] = (unsigned char)((codepoint & 0x3F) | 0x80);
        break;
    default:
        break;
    }
}

size_t UTF8_Encoder_Get_Number_Of_Bytes(unsigned long long codepoint){
    size_t msb = 1;

    while (codepoint >>= 1) {
        msb++;
    }
    if(msb <= 7){
        return 1;
    } else if(msb <= 11){
        return 2;
    } else if(msb <= 16){
        return 3;
    } else if(msb <= 21){
        return 4;
    } else if(msb <= 26) {
        return 5;
    } else if(msb <= 31) {
        return 6;
    } else if(msb <= 36) {
        return 7;
    } else {
        return 0;
    }
}

size_t UTF8_Encoder_Encode_Single(unsigned long long codepoint, unsigned char * buffer){
    size_t n_bytes = UTF8_Encoder_Get_Number_Of_Bytes(codepoint);
    UTF8_Encoder_Encode_N_Bytes(codepoint, n_bytes, buffer);
    return n_bytes;
}
