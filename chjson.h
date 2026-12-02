/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CHJSON_H
#define CHJSON_CHJSON_H
#ifdef __cplusplus
extern "C" {
#endif
#include "stddef.h"

#define CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE 1024 /* maximum string buffer size for all variable length error messages */

/* ---------------------- error codes -----------------------   error code | short error code string --- */

#define CHJSON_ERROR_TOKENIZER_UNSPECIFIED                               0 /* UE  */

/* fatal tokenizer errors */
#define CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_CREATE                1 /* USC */ /* bypasses the custom error handler and always terminates */
#define CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_DESTROY               2 /* USD */ /* bypasses the custom error handler and always terminates */
#define CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY                             3 /* OOM */
#define CHJSON_ERROR_TOKENIZER_MAX_RECURSION_DEPTH_REACHED               4 /* MRD */
#define CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED        5 /* MBS */

/* invalid token errors */
#define CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER                      6 /* UC  */
#define CHJSON_ERROR_TOKEN_ANY_INVALID_STRING                            7 /* IVS */
#define CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STRING                         8 /* IS  */
#define CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN                          9 /* IT  */
#define CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER                        10 /* IN  */
#define CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STREAM                        11 /* INC */
#define CHJSON_ERROR_TOKEN_ANY_NON_EMPTY_TAIL                           12 /* NET */

/* invalid JSON-specific token errors */
#define CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_LIST                         13 /* IL  */
#define CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_DICTIONARY                   14 /* ID  */
#define CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE               15 /* MXV */

/* invalid CTBL-specific token errors */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TAG                  16 /* IET */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_DEFINITION_TAG       17 /* IDT */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_PLACEHOLDER                  18 /* IP  */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_CHILDREN             19 /* IEC */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TEXT                 20 /* ITX */
#define CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE    21 /* ITC */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START  22 /* ITS */
#define CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE          23 /* ISC */
#define CHJSON_ERROR_TOKEN_CTBL_SCOPE_NOT_ALLOWED                       24 /* SNA */
#define CHJSON_ERROR_TOKEN_CTBL_ELEMENT_DEFINITION_NOT_ALLOWED          25 /* DNA */

/* -------------- Tokenizing modes -------------- */
#define CHJSON_TOKENIZING_MODE_JSON_STRICT 0
#define CHJSON_TOKENIZING_MODE_JSON_RELAXED 1
#define CHJSON_TOKENIZING_MODE_JSON_EXTENDED 2
#define CHJSON_TOKENIZING_MODE_JSON_COMPOSITIONAL 3
#define CHJSON_TOKENIZING_MODE_CTBL 4

/* -------------- Break conditions -------------- */

#define CHJSON_BREAK_CONDITION_NONE 0
#define CHJSON_BREAK_CONDITION_JSON_VALUE 1
#define CHJSON_BREAK_CONDITION_CTBL_ELEMENT 2


/* -------------- Token types -------------- */
/* invalid token */
#define CHJSON_TOKEN_INVALID 0
#define CHJSON_TOKEN_BREAK 1

/* token types for strict and relaxed JSON */
#define CHJSON_TOKEN_JSON_BRACKET_OPEN 2
#define CHJSON_TOKEN_JSON_BRACKET_CLOSE 3
#define CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN 4
#define CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE 5
#define CHJSON_TOKEN_JSON_COMMA 6
#define CHJSON_TOKEN_JSON_COLON 7
#define CHJSON_TOKEN_JSON_NUMBER 8
#define CHJSON_TOKEN_JSON_BOOLEAN 9
#define CHJSON_TOKEN_JSON_STRING 10
#define CHJSON_TOKEN_JSON_NULL 11
#define CHJSON_TOKEN_JSON_KEYWORD 12
#define CHJSON_TOKEN_JSON_IDENTIFIER 13

/* token types for extended JSON */
#define CHJSON_TOKEN_JSON_EXTENSION 14

/* token types for compositional JSON */
#define CHJSON_TOKEN_JSON_OVERRIDE 15
#define CHJSON_TOKEN_JSON_MERGE 16
#define CHJSON_TOKEN_JSON_INSERT 17
#define CHJSON_TOKEN_JSON_REVERSE 18
#define CHJSON_TOKEN_JSON_DELETE 19

/* token types for CTBL */
#define CHJSON_TOKEN_CTBL_PAREN_OPEN 20
#define CHJSON_TOKEN_CTBL_PAREN_CLOSE 21
#define CHJSON_TOKEN_CTBL_ELEMENT_OPEN 22
#define CHJSON_TOKEN_CTBL_ELEMENT_CLOSE 23
#define CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN 24
#define CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE 25
#define CHJSON_TOKEN_CTBL_IDENTIFIER 26
#define CHJSON_TOKEN_CTBL_SCOPE_OPEN 27
#define CHJSON_TOKEN_CTBL_SCOPE_CLOSE 28
#define CHJSON_TOKEN_CTBL_TEXT_OPEN 29
#define CHJSON_TOKEN_CTBL_TEXT_CLOSE 30
#define CHJSON_TOKEN_CTBL_LT 31
#define CHJSON_TOKEN_CTBL_GT 32
#define CHJSON_TOKEN_CTBL_NUMBER 33
#define CHJSON_TOKEN_CTBL_COLON 34
#define CHJSON_TOKEN_CTBL_EXCLUDE 35
#define CHJSON_TOKEN_CTBL_REVERSE 36
#define CHJSON_TOKEN_CTBL_QM 37
#define CHJSON_TOKEN_CTBL_BAR 38

/* token types for CTBL text segments */
#define CHJSON_TOKEN_CTBL_WORD_PART 39
#define CHJSON_TOKEN_CTBL_TILDE 40
#define CHJSON_TOKEN_CTBL_WORD_PART_SW 41
#define CHJSON_TOKEN_CTBL_TILDE_SW 42
#define CHJSON_TOKEN_CTBL_WORD_PART_EW 43
#define CHJSON_TOKEN_CTBL_TILDE_EW 44
#define CHJSON_TOKEN_CTBL_WORD_PART_SW_EW 45
#define CHJSON_TOKEN_CTBL_TILDE_SW_EW 46
#define CHJSON_TOKEN_CTBL_TEXT_SPACE 47

/* --------- Numerical value token flags --------- */
#define CHJSON_NUMBER_FLAGS_UNDEFINED 0
#define CHJSON_NUMBER_FLAGS_INTEGER 1
#define CHJSON_NUMBER_FLAGS_DECIMAL 2
#define CHJSON_NUMBER_FLAGS_SCIENTIFIC 4
#define CHJSON_NUMBER_FLAGS_NAN 8
#define CHJSON_NUMBER_FLAGS_INF 16
#define CHJSON_NUMBER_FLAGS_HEX 32

struct CHJSON_Tokenizer_State;
struct CHJSON_Tokenizer_Keymaps;
struct CHJSON_Syntax_State;


/* -------- function pointer types --------- */
typedef void  (*CHJSON_Tokenizer_Error_Func)(void*, struct CHJSON_Tokenizer_State*, int);
typedef void* (*CHJSON_Tokenizer_Mem_Alloc_Func)(void*, size_t);
typedef void  (*CHJSON_Tokenizer_Mem_Free_Func)(void*, void*);


/* ---------- CHJSON token structure ---------- */
typedef struct CHJSON_Token{
    int token_type;                     /* type of token */
    size_t offset;                      /* offset in bytes since the beginning of the input stream */
    size_t n_bytes;                     /* size of token in bytes */

    size_t invalid_offset;              /* offset of the invalid character within the token since the beginning of the stream */
    int error_code;                     /* error code of the invalid token */
    int expected;                       /* code of the expected characters */

    int boolean_value;                  /* if the token is a boolean value, 0 for false, 1 for true */
    int number_flags;                   /* if the token in a number, the combination of number flags */

    unsigned char * char_buffer;        /* the content of the token if it's a string, number, identifier or extended value */
    size_t char_buffer_size;            /* the size of the char buffer content in bytes */

    size_t char_buffer_max_size;        /* the total size of the char buffer */
}CHJSON_Token;


/* ----------- CHJSON tokenizer object structure ----------- */
typedef struct CHJSON_Tokenizer_State{
    /* ------- fields the user interacts with ------- */

    int requires_input;                      /* if non-zero, call CHJSON_Tokenizer_Feed_Input() to feed input data */
    int requires_results_buffer_flushing;    /* if non-zero, call CHJSON_Tokenizer_Update_And_Flush_Results() to update token buffer */

    unsigned char *input_buffer;             /* input byte buffer */
    size_t input_buffer_start;               /* offset to start reading from */
    size_t input_buffer_end;                 /* total size of the input buffer */

    CHJSON_Token* tokens;                    /* token buffer */
    size_t n_tokens;                         /* number of tokens to read */
    size_t max_n_tokens;                     /* total size of token buffer */


    /* ------- fields the user doesn't directly interact with ------- */

    int status;

    unsigned int magic_number;

    size_t syntax_state_stack_max_size;
    size_t token_char_buffer_max_size;

    int tokenizing_mode;
    struct CHJSON_Tokenizer_Keymaps *keymaps;

    struct CHJSON_Syntax_State *syntax_state_stack;
    size_t syntax_state_stack_size;
    size_t syntax_space_stack_pointer;

    size_t total_byte_count;

    CHJSON_Tokenizer_Error_Func error_callback;
    void* error_callback_param;
    CHJSON_Tokenizer_Mem_Alloc_Func mem_alloc;
    void* mem_alloc_param;
    CHJSON_Tokenizer_Mem_Free_Func mem_free;
    void* mem_free_param;
    CHJSON_Tokenizer_Mem_Alloc_Func char_buffer_mem_alloc;
    void* char_buffer_mem_alloc_param;
    CHJSON_Tokenizer_Mem_Free_Func char_buffer_mem_free;
    void* char_buffer_mem_free_param;

    unsigned char char_buffer[16];
    size_t chars_in_buffer;

    unsigned char string_codeunit_part_buffer[8];
    size_t string_codeunit_part_buffer_len;
    unsigned long long string_codeunit_buffer[8];
    size_t string_codeunit_buffer_len;

    int number_tokenizing_state;
    int number_expects_character;

    int valid_keywords[7];
    size_t valid_keywords_n;

    int string_status_return;
    int ctbl_start_under_definition;
    int ctbl_text_enabled;
    int ctbl_text_emit_spaces;
    int ctbl_allow_only_elements;
    int ctbl_text_ws;
    int ctbl_text_we;
    int ctbl_text_in_space;
    int ctbl_text_just_entered;
    int ctbl_text_in_word_part;

    int break_condition;
    int json_break_condition_reached;
    int ctbl_break_condition_reached;
    int ctbl_element_already_processed;
    int break_condition_encountered;
    int invalid_after_break;

}CHJSON_Tokenizer_State;

/* ----------------------------- TOKENIZER STATE MANAGEMENT FUNCTIONS ----------------------------- */
/*
    Proper call order:
    CHJSON_Tokenizer_Create() to initialize the struct fields to a valid state.
    Calls to CHJSON_Tokenizer_Set_* functions to customize the tokenizer's behavior.
    CHJSON_Tokenizer_Initialize() to prepare the tokenizer for tokenizing.
    Calls to CHJSON_Tokenizer_Feed_Input(), CHJSON_Tokenizer_Update_And_Flush_Results() and CHJSON_Tokenizer_Execute() to perform tokenizing.
    Calls to CHJSON_Tokenizer_Finalize_Results() and CHJSON_Tokenizer_Update_And_Flush_Results() to finish-up tokenizing.
    CHJSON_Tokenizer_Destroy() to properly dispose of the tokenizer object.

    After a tokenizer is destroyed, it may be reused by calling CHJSON_Tokenizer_Create() again.
*/

/* function that must be called before using the tokenizer at all */
void CHJSON_Tokenizer_Create(CHJSON_Tokenizer_State *state);


/* ----- customize general tokenizing behavior ----- */
/* function to specify the tokenizing mode (default is CHJSON_TOKENIZING_MODE_JSON_STRICT) */
void CHJSON_Tokenizer_Set_Tokenizing_Mode(CHJSON_Tokenizer_State *state, int tokenizing_mode);

/* function that sets where tokenizing should break (default is CHJSON_BREAK_CONDITION_NONE) */
void CHJSON_Tokenizer_Set_Break_Condition(CHJSON_Tokenizer_State *state, int break_condition);

/* function that sets whether the input should be empty after the first break; zero value (default) means that tokenizing resumes after every break, non-zero value means that any non-whitespace and non-comment character after the first break will be considered invalid */
void CHJSON_Tokenizer_Set_Invalid_After_Break(CHJSON_Tokenizer_State *state, int invalid_after_break);

/* function to define the maximum recursion depth; zero value (default) means unlimited until memory is exhausted */
void CHJSON_Tokenizer_Set_Max_Recurion_Depth(CHJSON_Tokenizer_State *state, size_t max_recursion_depth);

/* function to define the maximum character buffer for tokens; zero value (default) means unlimited until memory is exhausted */
void CHJSON_Tokenizer_Set_Max_Token_Char_Buffer_Size(CHJSON_Tokenizer_State *state, size_t max_token_char_buffer_size);

/* function to be called in case of a fatal error; the param is passed as an extra argument in the function; should exit the thread or process, throw an exception, or immediately terminate the tokenizing in some way */
void CHJSON_Tokenizer_Set_Error_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Error_Func func, void* param);

/* function for memory allocation analogous to malloc(); specific to allocating memory for tokenizer internals; the param is passed as an extra argument to the function */
void CHJSON_Tokenizer_Set_Memory_Allocation_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Alloc_Func func, void* param);

/* function for memory deallocation analogous to free(); specific to allocating memory for tokenizer internals; the param is passed as an extra argument to the function */
void CHJSON_Tokenizer_Set_Memory_Free_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Free_Func func, void* param);

/* function for memory allocation analogous to malloc(); specific for allocating token character buffers; the param is passed as an extra argument to the function */
void CHJSON_Tokenizer_Set_Character_Buffer_Memory_Allocation_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Alloc_Func func, void* param);

/* function for memory deallocation analogous to free(); specific for allocating token character buffers; the param is passed as an extra argument to the function */
void CHJSON_Tokenizer_Set_Character_Buffer_Memory_Free_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Free_Func func, void* param);

/* ----- customize CTBL tokenizing ----- */
/* function that sets whether CTBL tokenizing has text segments enabled (zero for disabled, non-zero for enabled) */
void CHJSON_Tokenizer_Set_CTBL_Text_Mode(CHJSON_Tokenizer_State *state, int enable_text);

/* function that sets whether CTBL text segments emit whitespace tokens (zero for disabled, non-zero for enabled) */
void CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(CHJSON_Tokenizer_State *state, int emit_spaces);

/* function that sets whether CTBL parsing is for the space under an element definition (zero for disabled, non-zero for enabled) */
void CHJSON_Tokenizer_Set_CTBL_Start_Under_Definition(CHJSON_Tokenizer_State *state, int start_under_definition);

/* function that sets whether CTBL tokenizing allows only elements (zero for disabled, 1 for disallowing element definitions and scopes, 2 for only disallowing definitions and scopes on the top level) */
void CHJSON_Tokenizer_Set_CTBL_Allow_Only_Elements(CHJSON_Tokenizer_State *state, int allow_only_elements);


/* function that initializes the tokenizer state to be ready to start tokenizing a byte stream input */
void CHJSON_Tokenizer_Initialize(CHJSON_Tokenizer_State *state);

/* function that safely destroys the state object; the tokenizer is unusable after the call, unless CHJSON_Tokenizer_Create() is called again */
void CHJSON_Tokenizer_Destroy(CHJSON_Tokenizer_State *state);


/* ----------------------------- TOKEN BUFFER MANAGEMENT FUNCTIONS ----------------------------- */

/* function to initialize a token */
void CHJSON_Token_Initialize(CHJSON_Tokenizer_State *state, CHJSON_Token *token);

/* function to initialize tokens in bulk */
void CHJSON_Token_Initialize_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token_buffer, size_t token_buffer_size);

/* function to destroy a token */
void CHJSON_Token_Destroy(CHJSON_Tokenizer_State *state, CHJSON_Token *token);

/* function to destroy tokens in bulk */
void CHJSON_Token_Destroy_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token_buffer, size_t token_buffer_size);


/* -------------------------- INPUT AND TOKEN BUFFER UPDATE FUNCTIONS -------------------------- */

/* function to call after all input is exhausted */
void CHJSON_Tokenizer_Feed_Input(CHJSON_Tokenizer_State *state, unsigned char* buffer, int buffer_size);

/* function to call after the output buffer is full */
void CHJSON_Tokenizer_Update_And_Flush_Results(CHJSON_Tokenizer_State *state, CHJSON_Token* token_buffer, size_t token_buffer_size);


/* ----------------------------------- TOKENIZING FUNCTIONS --------------------------------------- */

/* function to advance tokenizing */
void CHJSON_Tokenizer_Execute(CHJSON_Tokenizer_State* state);

/*
    function to call after all input is exhausted.
    returns zero if it has more tokens to produce, else returns non-zero
*/
int CHJSON_Tokenizer_Finalize_Results(CHJSON_Tokenizer_State* state);


/* ---------------------------------- AUXILIARY FUNCTIONS -------------------------------------- */

/* ---- error handling functions ---- */


/*
    Function to convert an error code to an error message.
    The messages are '0'-terminated static read-only strings.
*/
const char* CHJSON_Tokenizer_Get_Error_Msg_For_Code(int error_code);

/*
    Function to get an error message of an invalid token.
    The messages are '0'-terminated static read-only strings.
*/
const char* CHJSON_Tokenizer_Get_Error_Msg(CHJSON_Token* token);

/*
    Function to get an extended error message of an invalid token.
    It fills a pre-allocated char array with a '0'-terminated string.
    The char array MUST be at least CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE bytes long.
    Arguments:
        msg_buffer: a pre-allocated char buffer at least CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE bytes long
        state : an initialized tokenizer state object
        token : an invalid token
*/
void CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Character_Types(char* msg_buffer, CHJSON_Tokenizer_State *state, CHJSON_Token* token);

/*
    Function to get an extended error message of an invalid token.
    It fills a pre-allocated char array with a '0'-terminated string.
    The char array MUST be at least CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE bytes long.
    Arguments:
        msg_buffer: a pre-allocated char buffer at least CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE bytes long
        state : an initialized tokenizer state object
        token : an invalid token
*/
void CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Characters(char* msg_buffer, CHJSON_Tokenizer_State *state, CHJSON_Token* token);


/* ---- tokenizing loop functions ---- */

/*
    function that can fill a byte buffer

    the first argument represents the data source object
    the second argument represents a pre-allocated byte buffer to write the data to
    the third argument represents the number of bytes to be written
    the return value is the number of bytes actually written to the buffer
*/
typedef size_t (*CHJSON_Input_Buffer_Fill_Func) (void*, unsigned char*, size_t);

/*
    function that probes if the data source is out of data

    the argument represents the data source object
    the return value is non-zero if the data source is empty; zero otherwise
*/
typedef int (*CHJSON_Input_Buffer_Eof_Func) (void*);

/*
    function that consumes CHJSON tokens

    the first argument is a general-purpose parameter
    the second argument is a pre-allocated buffer of tokens
    the third argument is the number of tokens available.

    the assumption is that you must consume ALL result values, as they are temporary

    returns zero to stop tokenizing, non-zero to continue
*/
typedef int (*CHJSON_Tokenizer_Consume_Func) (void*, CHJSON_Token*, size_t);

/*
    function that automatically consumes an input stream and repeatedly calls a custom function that processes the CHJSON tokens

    Arguments:
        state : an initialized tokenizer state object
        input_buffer_fill: a function that fills an input buffer from the input stream
        input_buffer_eof: a function that determines when the input stream ends
        input_buffer_obj: an object that represents the input stream
        consumer: the custom function that consumes the results
        consumer_param: custom parameter to the consumer function
        input_buffer: a pre-allocated byte buffer
        input_buffer_size: the size of the input buffer
        token_buffer: a pre-allocated token buffer
        token_buffer_size: the size of the results buffer

    Returns 0 if tokenizing stopped abruptly, non-zero if tokenized the whole input
*/
int CHJSON_Tokenizer_Consume(CHJSON_Tokenizer_State *state, CHJSON_Input_Buffer_Fill_Func input_buffer_fill, CHJSON_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, CHJSON_Tokenizer_Consume_Func consumer, void* consumer_param, unsigned char *input_buffer, size_t input_buffer_size, CHJSON_Token *token_buffer, size_t token_buffer_size);

/*
    The same as CHJSON_Tokenizer_Consume(), except that the input_buffer and token_buffer are allocated internally, using the tokenizer's memory allocator.
*/
int CHJSON_Tokenizer_Consume_Dynamic(CHJSON_Tokenizer_State *state, CHJSON_Input_Buffer_Fill_Func input_buffer_fill, CHJSON_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, CHJSON_Tokenizer_Consume_Func consumer, void* consumer_param, size_t input_buffer_size, size_t results_buffer_size);


#ifdef __cplusplus
}
#endif

#endif
