/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CPPHJSON_H
#define CHJSON_CPPHJSON_H

#include "chjson.h"

namespace cpphjson{

    /*
        Input Buffer Object:

        In order to wrap the CHJSON functions, you must have have a type that represents an input stream.
        The type must have at least these member functions:
            size_t read(unsigned char *buffer, size_t n_bytes) - reads the input stream and tries to fill the buffer with n_bytes bytes; returns the number of bytes actually wrote
            bool eof() - returns true if the stream is out of data, false otherwise

        Such an object is represented by the I template parameter.
    */


    /*
        Basic tokenizing loop. If you don't want to use this function you must copy its general structure.
    */
    template<typename I, typename F>
    bool CPPHJSON_Tokenizer_Consume(CHJSON_Tokenizer_State &state, I&& input, F&& consumer, unsigned char *input_buffer, size_t input_buffer_size, CHJSON_Token *token_buffer, size_t token_buffer_size){

        /* initialize the token buffer */
        CHJSON_Token_Initialize_Buffer(&state, token_buffer, token_buffer_size);

        /* scope guard to always destroy the token buffer */
        struct ScopeGuard{
            ScopeGuard(CHJSON_Tokenizer_State *state, CHJSON_Token *token_buffer, size_t token_buffer_size) : state(state), token_buffer(token_buffer), token_buffer_size(token_buffer_size) {};
            ~ScopeGuard(){
                CHJSON_Token_Destroy_Buffer(state, token_buffer, token_buffer_size);
            }
            CHJSON_Tokenizer_State *state;
            CHJSON_Token *token_buffer;
            size_t token_buffer_size;
        }scope_guard(&state, token_buffer, token_buffer_size);

        /* main tokenizing loop */
        while(true){
            /* if the token buffer is full, consume its contents, and flush it */
            if(state.requires_results_buffer_flushing != 0){
                /* if there are tokens available, consume them */
                if(state.n_tokens > 0){
                    if(!consumer(state.tokens, state.n_tokens)){
                        return false; /* tokenizing abruptly stopped */
                    }
                }

                /* flush the token buffer */
                CHJSON_Tokenizer_Update_And_Flush_Results(&state, token_buffer, token_buffer_size);
            }

            /* if the input buffer is empty, read more data */
            if(state.requires_input != 0){
                if(!input.eof()){
                    size_t n = input.read(input_buffer, input_buffer_size);
                    CHJSON_Tokenizer_Feed_Input(&state, input_buffer, n);
                } else {
                    /* if there is no more data to read, exit the loop */
                    break;
                }
            }

            /* run CHJSON tokenizing */
            CHJSON_Tokenizer_Execute(&state);
        }

        /* residual tokenizing after input was exhausted */
        while(true){
            /* finalize token buffer */
            int is_finished = CHJSON_Tokenizer_Finalize_Results(&state);

            /* if there are tokens available, consume them */
            if(state.n_tokens > 0){
                if(!consumer(state.tokens, state.n_tokens)){
                    return false; /* tokenizing abruptly stopped */
                }
            }

            /* if the token buffer is full, flush it */
            if(state.requires_results_buffer_flushing != 0){
                /* flush the token buffer */
                CHJSON_Tokenizer_Update_And_Flush_Results(&state, token_buffer, token_buffer_size);
            }

            if(is_finished!=0){
                break;
            }
        }

        return true; /* tokenizing ran to completion */
    }


    /*
        Basic tokenizing loop wrapper that uses the tokenizer state's memory allocator. If you don't want to use this function you must copy its general structure.
    */
    template<typename I, typename F>
    bool CPPHJSON_Tokenizer_Consume_Dynamic(CHJSON_Tokenizer_State &state, I&& input, F&& consumer, size_t input_buffer_size, size_t token_buffer_size){
        unsigned char * input_buffer; /* input buffer */
        CHJSON_Token * token_buffer; /* token buffer */

        /* allocate both buffers */
        input_buffer = state.mem_alloc(state.mem_alloc_param, sizeof(unsigned char) * (input_buffer_size + 1));
        if(input_buffer == NULL){
            state.error_callback(state.error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }
        token_buffer = state.mem_alloc(state.mem_alloc_param, sizeof(CHJSON_Token) * (token_buffer_size));
        if(token_buffer == NULL){
            state.error_callback(state.error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }

        bool ret_value = CPPHJSON_Tokenizer_Consume(state, std::forward<I>(input), std::forward<F>(consumer), input_buffer, input_buffer_size, token_buffer, token_buffer_size);

        /* deallocate both buffers */
        state.mem_free(state.mem_free_param, input_buffer);
        state.mem_free(state.mem_free_param, token_buffer);

        return ret_value;
    }


    /*
        Basic tokenizing loop wrapper that allocates the buffers on the stack. If you don't want to use this function you must copy its general structure.
    */
    template<int input_buffer_size=256, int token_buffer_size=64, typename I, typename F>
    bool CPPHJSON_Tokenizer_Consume_Static(CHJSON_Tokenizer_State &state, I&& input, F&& consumer){
        unsigned char input_buffer[input_buffer_size+1];
        CHJSON_Token token_buffer[token_buffer_size];
        return CPPHJSON_Tokenizer_Consume(state, std::forward<I>(input), std::forward<F>(consumer), input_buffer, input_buffer_size, token_buffer, token_buffer_size);
    }

    enum class CPPHJSON_Tokenizing_Mode{
        JSON_Strict = CHJSON_TOKENIZING_MODE_JSON_STRICT,
        JSON_Relaxed = CHJSON_TOKENIZING_MODE_JSON_RELAXED,
        JSON_Extended = CHJSON_TOKENIZING_MODE_JSON_EXTENDED,
        JSON_Compositional = CHJSON_TOKENIZING_MODE_JSON_COMPOSITIONAL,
        CTBL = CHJSON_TOKENIZING_MODE_CTBL
    };

    enum class CPPHJSON_JSON_Tokenizing_Mode{
        JSON_Strict = CHJSON_TOKENIZING_MODE_JSON_STRICT,
        JSON_Relaxed = CHJSON_TOKENIZING_MODE_JSON_RELAXED,
        JSON_Extended = CHJSON_TOKENIZING_MODE_JSON_EXTENDED,
        JSON_Compositional = CHJSON_TOKENIZING_MODE_JSON_COMPOSITIONAL
    };

    template<int input_buffer_len=256, int token_buffer_len=64>
    class CPPHJSON_Tokenizer{
    public:
        CPPHJSON_Tokenizer(CPPHJSON_Tokenizing_Mode tokenizing_mode=CPPHJSON_Tokenizing_Mode::JSON_Strict) : tokenizing_mode(tokenizing_mode){
            CHJSON_Tokenizer_Create(&tokenizer_state);
        }
        virtual ~CPPHJSON_Tokenizer(){
            CHJSON_Tokenizer_Destroy(&tokenizer_state);
        }
        virtual void apply_tokenizer_settings(CHJSON_Tokenizer_State* state){
            /* calls to CHJSON_Tokenizer_Set_* functions to customize the tokenizer's behavior */
        }
        CPPHJSON_Tokenizing_Mode tokenizing_mode;

        template<typename I, typename F>
        bool tokenize(I&& input, F&& consumer){
            CHJSON_Tokenizer_Set_Tokenizing_Mode(&tokenizer_state, static_cast<int>(tokenizing_mode));
            apply_tokenizer_settings(&tokenizer_state);
            CHJSON_Tokenizer_Initialize(&tokenizer_state);
            return CPPHJSON_Tokenizer_Consume_Static<input_buffer_len, token_buffer_len>(tokenizer_state, std::forward<I>(input), std::forward<F>(consumer));
        }
        CHJSON_Tokenizer_State tokenizer_state;
    };
}
#endif
