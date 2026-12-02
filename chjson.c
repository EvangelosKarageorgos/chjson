/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include "chjson.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define CHJSON_TOKENIZER_INITIAL_MAX_RECURSION_DEPTH 256
#define CHJSON_TOKENIZER_INITIAL_TOKEN_BUFFER_SIZE 32
#define CHJSON_TOKENIZER_MAGIC_NUMBER 0xABCD0102

#define CHJSON_TOKENIZER_STATUS_IDLE 0
#define CHJSON_TOKENIZER_STATUS_SINGLELINE_COMMENT 1
#define CHJSON_TOKENIZER_STATUS_MULTILINE_COMMENT 2
#define CHJSON_TOKENIZER_STATUS_DQUOTED_STRING 3
#define CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_UTF 4
#define CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_RECOVER 5
#define CHJSON_TOKENIZER_STATUS_SQUOTED_STRING 6
#define CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_UTF 7
#define CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_RECOVER 8
#define CHJSON_TOKENIZER_STATUS_NUMBER 9
#define CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER_SIGN 10
#define CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER 11
#define CHJSON_TOKENIZER_STATUS_KEYWORD 12
#define CHJSON_TOKENIZER_STATUS_IDENTIFIER 13

#define CHJSON_TOKENIZER_STATUS_EXTENSION_INITIAL 14
#define CHJSON_TOKENIZER_STATUS_EXTENSION_CONTENT 15
#define CHJSON_TOKENIZER_STATUS_EXTENSION_INVALID 16

#define CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_OPEN 17
#define CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_CLOSE 18
#define CHJSON_TOKENIZER_STATUS_CTBL_IDENTIFIER 19
#define CHJSON_TOKENIZER_STATUS_PAREN_OPEN 20
#define CHJSON_TOKENIZER_STATUS_SCOPE_BAR 21
#define CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START 22
#define CHJSON_TOKENIZER_STATUS_TEXT_IDLE 23
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD 24
#define CHJSON_TOKENIZER_STATUS_TEXT_TILDE 25
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE 26
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_END 27
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_TILDE 28
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER 29
#define CHJSON_TOKENIZER_STATUS_TEXT_TILDE_TILDE 30
#define CHJSON_TOKENIZER_STATUS_TEXT_TILDE_INIT 31
#define CHJSON_TOKENIZER_STATUS_TEXT_WHITESPACE 32
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE 33
#define CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER 34

#define CHJSON_SPACE_OUTSIDE 0
#define CHJSON_SPACE_JSON_LIST 1
#define CHJSON_SPACE_JSON_DICTIONARY 2
#define CHJSON_SPACE_CTBL_ELEMENT_TAG 3
#define CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG 4
#define CHJSON_SPACE_CTBL_PLACEHOLDER 5
#define CHJSON_SPACE_CTBL_ELEMENT_CHILDREN 6
#define CHJSON_SPACE_CTBL_SCOPE 7
#define CHJSON_SPACE_CTBL_TEXT 8

/* for strict, relaxed and extended JSON */
#define JSON_EXPECTS_IDLE 0
#define JSON_EXPECTS_VALUE 1
#define JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET 2
#define JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET 3
#define JSON_EXPECTS_KEY 4
#define JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE 5
#define JSON_EXPECTS_COLON 6
#define JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE 7

/* for compositional JSON */
#define JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE 8
#define JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET 9
#define JSON_EXPECTS_VALUE_OR_REVERSE 10
#define JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET 11
#define JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE 12

/* for CTBL */
#define CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE 13
#define CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN 14
#define CTBL_EXPECTS_LT_OR_ELEMENT 15
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE 16
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN 17
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT 18
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE 19
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN 20
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT 21

#define CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE 22
#define CTBL_EXPECTS_ELEMENT_OR_CHILDREN 23
#define CTBL_EXPECTS_ELEMENT 24
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE 25
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN 26
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT 27
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE 28
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN 29
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT 30


/* for CTBL with text */
#define CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 31
#define CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN 32
#define CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT 33
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 34
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN 35
#define CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT 36
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 37
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN 38
#define CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT 39

#define CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 40
#define CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN 41
#define CTBL_EXPECTS_ELEMENT_OR_TEXT 42
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 43
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN 44
#define CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT 45
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE 46
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN 47
#define CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT 48

/* it doesn't kave a keymap and isn't checked */
#define CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE 49

/* for all element type tags */
#define CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG 50
#define CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG 51
#define CTBL_EXPECTS_IDENTIFIER 52
#define CTBL_EXPECTS_INDEX_IDENTIFIER 53
#define CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG 54

/* for instance element type tags */
#define CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG 55 /* bar not actually there */
#define CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG 56

/* for element tags under element definitions */
#define CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG 57

/* for any type of element */
#define CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG 58 /* bar not actually there */

/* for placeholder */
#define CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT 59
#define CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT 60
#define CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT 61
#define CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT 62
#define CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER 63
#define CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT 64
#define CTBL_EXPECTS_ELEMENT_COLON_OR_GT 65
#define CTBL_EXPECTS_ELEMENT_COLON 66
#define CTBL_EXPECTS_ELEMENT_GT 67

/* for JSON numbers */
#define JSON_NUMBER_EXPECTS_NUM_AFTER_FIRST_ZERO 0
#define JSON_NUMBER_EXPECTS_NUM_AFTER_SIGN 1
#define JSON_NUMBER_EXPECTS_NUM_AFTER_INT 2
#define JSON_NUMBER_EXPECTS_NUM_AFTER_DP 3
#define JSON_NUMBER_EXPECTS_NUM_AFTER_DP_NUM 4
#define JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN 5
#define JSON_NUMBER_EXPECTS_NUM_E_AFTER_SIGN 6
#define JSON_NUMBER_EXPECTS_NUM_AFTER_X 7


#define CHJSON_TOKENIZER_KEYWORD_TYPE_TRUE 0
#define CHJSON_TOKENIZER_KEYWORD_TYPE_FALSE 1
#define CHJSON_TOKENIZER_KEYWORD_TYPE_NULL 2
#define CHJSON_TOKENIZER_KEYWORD_TYPE_NAN 3
#define CHJSON_TOKENIZER_KEYWORD_TYPE_INF 4

#define CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID 0
#define CHJSON_TOKENIZER_NEXT_CHARACTER_VALID 1
#define CHJSON_TOKENIZER_NEXT_CHARACTER_PART 2
#define CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE 3
#define CHJSON_TOKENIZER_NEXT_CHARACTER_MULTILINE_COMMENT 4
#define CHJSON_TOKENIZER_NEXT_CHARACTER_SINGLELINE_COMMENT 5
#define CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE 4

#define JSON_CHAR_INVALID 0
#define JSON_CHAR_SYM 1
#define JSON_CHAR_DQ 2
#define JSON_CHAR_SQ 3
#define JSON_CHAR_PO 4
#define JSON_CHAR_PC 5
#define JSON_CHAR_NUM 6
#define JSON_CHAR_COMMA 7
#define JSON_CHAR_COL 8
#define JSON_CHAR_KW 9
#define JSON_CHAR_BO 10
#define JSON_CHAR_BC 11
#define JSON_CHAR_CBO 12
#define JSON_CHAR_CBC 13
#define JSON_CHAR_ID 14

#define CTBL_CHAR_EO 15
#define CTBL_CHAR_EC 16
#define CTBL_CHAR_LT 17
#define CTBL_CHAR_GT 18
#define CTBL_CHAR_PO_TXT 19
#define CTBL_CHAR_COL 20
#define CTBL_CHAR_TILDE 21
#define CTBL_CHAR_QM 22
#define CTBL_CHAR_EXCL 23
#define CTBL_CHAR_NUM 24
#define CTBL_CHAR_ID 25
#define CTBL_CHAR_BAR 26

#define JSON_CHAR_DOL 27

/* Whitespace bytes
9		9		09
10		A		0A
11		B		0B
12		C		0C
13		D		0D
32		20		20
133		85		C2 85
160		A0		C2 A0
5760	1680	E1 9A 80
6158	180E	E1 A0 8E
8192	2000	E2 80 80
8193	2001	E2 80 81
8194	2002	E2 80 82
8195	2003	E2 80 83
8196	2004	E2 80 84
8197	2005	E2 80 85
8198	2006	E2 80 86
8199	2007	E2 80 87
8200	2008	E2 80 88
8201	2009	E2 80 89
8202	200A	E2 80 8A
8203	200B	E2 80 8B
8204	200C	E2 80 8C
8205	200D	E2 80 8D
8232	2028	E2 80 A8
8233	2029	E2 80 A9
8239	202F	E2 80 AF
8287	205F	E2 81 9F
8288	2060	E2 81 A0
12288	3000	E3 80 80
65279	FEFF	EF BB BF

*/

typedef struct CHJSON_Tokenizer_Keymaps {
    /* for strict, relaxed and extended JSON */
    int* character_types_table_JSON_EXPECTS_VALUE;
    int* character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET;
    int* character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
    int* character_types_table_JSON_EXPECTS_KEY;
    int* character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
    int* character_types_table_JSON_EXPECTS_COLON;
    int* character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;

    /* for JSON numbers */
    int* number_character_types_table_NUM_AFTER_FIRST_ZERO;
    int* number_character_types_table_NUM_AFTER_SIGN;
    int* number_character_types_table_NUM_AFTER_INT;
    int* number_character_types_table_NUM_AFTER_DP;
    int* number_character_types_table_NUM_AFTER_DP_NUM;
    int* number_character_types_table_E_BEFORE_SIGN;
    int* number_character_types_table_E_AFTER_SIGN;
    int* number_character_types_table_AFTER_X;

    /* for compositional JSON */
    int* character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE;
    int* character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET;
    int* character_types_table_JSON_EXPECTS_VALUE_OR_REVERSE;
    int* character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET;
    int* character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE;

    /* for CTBL */
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;

    int* character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_ELEMENT;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT;

    /* for CTBL with text */
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;

    int* character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
    int* character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;

    /* placeholder */
    int* character_types_table_CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_GT;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_COLON;
    int* character_types_table_CTBL_EXPECTS_ELEMENT_GT;

    /* for all element type tags */
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
    int* character_types_table_CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER;
    int* character_types_table_CTBL_EXPECTS_INDEX_IDENTIFIER;
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG;

    /* for instance element type tags */
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
    int* character_types_table_CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG;

    /* for element tags under element definitions*/
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;

    /* for any type of element */
    int* character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;

    unsigned char ** keywords;
    size_t * keyword_sizes;
    int * keyword_types;
    size_t n_keywords;

}CHJSON_Tokenizer_Keymaps;

typedef struct CHJSON_Syntax_State {
    int helper_state;
    int ctbl_instance;
    int expects;
    int space;
}CHJSON_Syntax_State;

void CHJSON_Tokenizer_Get_Valid_Keymaps(CHJSON_Tokenizer_Keymaps* keymaps, int level);

/* CHJSON_Tokenizer_Error_Func implementation */
void CHJSON_Tokenizer_Error_Func_Default(void* param, CHJSON_Tokenizer_State* state, int error_code){
    fprintf(stderr, "Tokenizer error: %s\n", CHJSON_Tokenizer_Get_Error_Msg_For_Code(error_code));
    exit(error_code);
}

/* CHJSON_Tokenizer_Mem_Alloc_Func implementation */
void* CHJSON_Tokenizer_Mem_Alloc_Func_Default(void* param, size_t n_bytes){
    return malloc(n_bytes);
}

/* CHJSON_Tokenizer_Mem_Free_Func implementation */
void CHJSON_Tokenizer_Mem_Free_Func_Default(void* param, void* buffer){
    free(buffer);
}

void CHJSON_Tokenizer_Create(CHJSON_Tokenizer_State *state){
    state->magic_number = CHJSON_TOKENIZER_MAGIC_NUMBER;
    state->tokenizing_mode = CHJSON_TOKENIZING_MODE_JSON_STRICT;
    state->keymaps = NULL;
    state->syntax_state_stack_size = CHJSON_TOKENIZER_INITIAL_MAX_RECURSION_DEPTH;
    state->syntax_state_stack_max_size = 0;
    state->token_char_buffer_max_size = 0;
    state->ctbl_start_under_definition = 0;
    state->ctbl_text_enabled = 0;
    state->ctbl_text_emit_spaces = 0;
    state->ctbl_allow_only_elements = 0;
    state->break_condition = CHJSON_BREAK_CONDITION_NONE;
    state->invalid_after_break = 0;
    state->syntax_state_stack = NULL;
    state->error_callback = &CHJSON_Tokenizer_Error_Func_Default;
    state->mem_alloc = &CHJSON_Tokenizer_Mem_Alloc_Func_Default;
    state->char_buffer_mem_alloc = &CHJSON_Tokenizer_Mem_Alloc_Func_Default;
    state->mem_free = &CHJSON_Tokenizer_Mem_Free_Func_Default;
    state->char_buffer_mem_free = &CHJSON_Tokenizer_Mem_Free_Func_Default;
}

void CHJSON_Tokenizer_Set_Tokenizing_Mode(CHJSON_Tokenizer_State *state, int tokenizing_mode){
    state->tokenizing_mode = tokenizing_mode;
}

void CHJSON_Tokenizer_Set_Break_Condition(CHJSON_Tokenizer_State *state, int break_condition){
    state->break_condition = break_condition;
}

void CHJSON_Tokenizer_Set_Invalid_After_Break(CHJSON_Tokenizer_State *state, int invalid_after_break){
    state->invalid_after_break = invalid_after_break;
}

void CHJSON_Tokenizer_Set_Max_Recurion_Depth(CHJSON_Tokenizer_State *state, size_t max_recursion_depth){
    state->syntax_state_stack_max_size = max_recursion_depth;
}

void CHJSON_Tokenizer_Set_Max_Token_Char_Buffer_Size(CHJSON_Tokenizer_State *state, size_t max_token_char_buffer_size){
    state->token_char_buffer_max_size = max_token_char_buffer_size;
}

void CHJSON_Tokenizer_Set_Error_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Error_Func func, void* param){
    state->error_callback = func;
    state->error_callback_param = param;
}

void CHJSON_Tokenizer_Set_Memory_Allocation_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Alloc_Func func, void* param){
    state->mem_alloc = func;
    state->mem_alloc_param = param;
}

void CHJSON_Tokenizer_Set_Memory_Free_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Free_Func func, void* param){
    state->mem_free = func;
    state->mem_free_param = param;
}

void CHJSON_Tokenizer_Set_Character_Buffer_Memory_Allocation_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Alloc_Func func, void* param){
    state->char_buffer_mem_alloc = func;
    state->char_buffer_mem_alloc_param = param;
}

void CHJSON_Tokenizer_Set_Character_Buffer_Memory_Free_Function(CHJSON_Tokenizer_State *state, CHJSON_Tokenizer_Mem_Free_Func func, void* param){
    state->char_buffer_mem_free = func;
    state->char_buffer_mem_free_param = param;
}

void CHJSON_Tokenizer_Set_CTBL_Start_Under_Definition(CHJSON_Tokenizer_State *state, int start_under_definition){
    state->ctbl_start_under_definition = start_under_definition;
}

void CHJSON_Tokenizer_Set_CTBL_Text_Mode(CHJSON_Tokenizer_State *state, int enable_text){
    state->ctbl_text_enabled = enable_text;
}

void CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(CHJSON_Tokenizer_State *state, int emit_spaces){
    state->ctbl_text_emit_spaces = emit_spaces;
}

void CHJSON_Tokenizer_Set_CTBL_Allow_Only_Elements(CHJSON_Tokenizer_State *state, int allow_only_elements){
    state->ctbl_allow_only_elements = allow_only_elements;
}

void CHJSON_Tokenizer_Initialize(CHJSON_Tokenizer_State *state){
    if(state->magic_number != CHJSON_TOKENIZER_MAGIC_NUMBER){
        CHJSON_Tokenizer_Error_Func_Default(NULL, state, CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_CREATE);
    }
    state->requires_input = 1;
    state->input_buffer = NULL;
    state->input_buffer_start = 0;
    state->input_buffer_end = 0;

    state->requires_results_buffer_flushing = 1;
    state->tokens = NULL;
    state->n_tokens = 0;
    state->max_n_tokens = 0;

    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
    state->string_status_return = CHJSON_TOKENIZER_STATUS_IDLE;

    state->chars_in_buffer = 0;
    state->string_codeunit_part_buffer_len = 0;
    state->string_codeunit_buffer_len = 0;
    state->total_byte_count = 0;

    state->json_break_condition_reached = 0;
    state->ctbl_break_condition_reached = 0;
    state->ctbl_element_already_processed = 0;
    state->break_condition_encountered = 0;

    if(state->syntax_state_stack == NULL){
        state->syntax_state_stack = state->mem_alloc(state->mem_alloc_param, sizeof(CHJSON_Syntax_State) * state->syntax_state_stack_size);
        if(state->syntax_state_stack == NULL){
            state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }
    }
    state->syntax_state_stack[0].space = CHJSON_SPACE_OUTSIDE;
    state->syntax_state_stack[0].expects = JSON_EXPECTS_VALUE;
    if(state->tokenizing_mode >= CHJSON_TOKENIZING_MODE_CTBL){
        if(state->ctbl_start_under_definition == 0){
            state->syntax_state_stack[0].ctbl_instance = 1;
            if(state->ctbl_text_enabled != 0){
                state->syntax_state_stack[0].expects = CTBL_EXPECTS_ELEMENT_OR_TEXT;
            } else {
                state->ctbl_text_enabled = 0;
                state->syntax_state_stack[0].expects = CTBL_EXPECTS_ELEMENT;
            }
        } else {
            state->syntax_state_stack[0].ctbl_instance = 0;
            if(state->ctbl_text_enabled != 0){
                state->syntax_state_stack[0].expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
            } else {
                state->ctbl_text_enabled = 0;
                state->syntax_state_stack[0].expects = CTBL_EXPECTS_LT_OR_ELEMENT;
            }
        }
    }
    state->syntax_space_stack_pointer = 1;
    if(state->keymaps == NULL){
        state->keymaps = (struct CHJSON_Tokenizer_Keymaps*)malloc(sizeof(CHJSON_Tokenizer_Keymaps));
        if(state->keymaps == NULL){
            state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }
    }
    CHJSON_Tokenizer_Get_Valid_Keymaps(state->keymaps, state->tokenizing_mode);
}

void CHJSON_Tokenizer_Destroy(CHJSON_Tokenizer_State *state){
    if(state->magic_number != CHJSON_TOKENIZER_MAGIC_NUMBER){
        CHJSON_Tokenizer_Error_Func_Default(NULL, state, CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_DESTROY);
    }
    state->magic_number = 0;

    if(state->keymaps!= NULL){
        state->mem_free(state->mem_free_param, state->keymaps);
        state->keymaps = NULL;
    }

    if(state->syntax_state_stack != NULL){
        state->mem_free(state->mem_free_param, state->syntax_state_stack);
        state->syntax_state_stack = NULL;
    }
}

void CHJSON_Token_Initialize(CHJSON_Tokenizer_State *state, CHJSON_Token * token){
    token->char_buffer = NULL;
    token->char_buffer_max_size = 0;
    token->char_buffer_size = 0;
}

void CHJSON_Token_Initialize_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token_buffer, size_t token_buffer_size){
    size_t i;
    for(i=0; i<token_buffer_size; i++){
        CHJSON_Token_Initialize(state, &(token_buffer[i]));
    }
}

void CHJSON_Token_Destroy(CHJSON_Tokenizer_State *state, CHJSON_Token * token){
    if(token->char_buffer != NULL){
        state->char_buffer_mem_free(state->mem_free_param, token->char_buffer);
    }
}

void CHJSON_Token_Destroy_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token_buffer, size_t token_buffer_size){
    size_t i;
    for(i=0; i<token_buffer_size; i++){
        CHJSON_Token_Destroy(state, &(token_buffer[i]));
    }
}

void CHJSON_Token_Reset(CHJSON_Token * token){
    token->char_buffer_size = 0;
}

void CHJSON_Token_Reset_With_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token){
    token->char_buffer_size = 0;
    if(token->char_buffer_max_size == 0){
        size_t new_buffer_size = CHJSON_TOKENIZER_INITIAL_TOKEN_BUFFER_SIZE;
        if(state->token_char_buffer_max_size > 0 && new_buffer_size > state->token_char_buffer_max_size){
            new_buffer_size = state->token_char_buffer_max_size;
            if(new_buffer_size < 1){
                state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED);
            }
        }
        token->char_buffer = state->char_buffer_mem_alloc(state->char_buffer_mem_alloc_param, sizeof(unsigned char) * (new_buffer_size + 1));
        if(token->char_buffer == NULL){
            state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }
        token->char_buffer_max_size = new_buffer_size;
    }
}

void CHJSON_Token_Expand_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * token, size_t extra_bytes){
    size_t new_buffer_size;
    if(token->char_buffer_max_size == 0){
        new_buffer_size = CHJSON_TOKENIZER_INITIAL_TOKEN_BUFFER_SIZE;
    } else {
        new_buffer_size = token->char_buffer_max_size;
        while(new_buffer_size < token->char_buffer_size + extra_bytes){
            new_buffer_size = new_buffer_size << 1;
        }
    }
    if(state->token_char_buffer_max_size > 0 && new_buffer_size > state->token_char_buffer_max_size){
        new_buffer_size = state->token_char_buffer_max_size;
    }
    if(token->char_buffer_size + extra_bytes > new_buffer_size){
        state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED);
    }
    unsigned char* new_buffer = state->char_buffer_mem_alloc(state->char_buffer_mem_alloc_param, sizeof(unsigned char) * (new_buffer_size + 1));
    if(new_buffer == NULL){
        state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
    }
    if(token->char_buffer_max_size > 0){
        if(token->char_buffer_size > 0){
            memcpy(new_buffer, token->char_buffer, token->char_buffer_size);
        }
        state->char_buffer_mem_free(state->char_buffer_mem_free_param, token->char_buffer);
        token->char_buffer = new_buffer;
    }
    token->char_buffer_max_size = new_buffer_size;
}

void CHJSON_Tokenizer_Feed_Input(CHJSON_Tokenizer_State *state, unsigned char* buffer, int buffer_size){
    if(buffer_size == 0){
        return;
    }
    state->input_buffer = buffer;
    state->input_buffer_start = 0;
    state->input_buffer_end = buffer_size;
    state->requires_input = 0;
}


void CHJSON_Tokenizer_Update_And_Flush_Results(CHJSON_Tokenizer_State *state, CHJSON_Token* token_buffer, size_t token_buffer_size){
    size_t i;
    if(token_buffer_size == 0){
        return;
    }
    if(state->status != CHJSON_TOKENIZER_STATUS_IDLE){
        unsigned char *char_buffer = token_buffer[0].char_buffer;
        size_t char_buffer_size = token_buffer[0].char_buffer_size;
        size_t char_buffer_max_size = token_buffer[0].char_buffer_max_size;

        token_buffer[0] = state->tokens[state->n_tokens-1];
        state->tokens[state->n_tokens-1].char_buffer = char_buffer;
        state->tokens[state->n_tokens-1].char_buffer_size = char_buffer_size;
        state->tokens[state->n_tokens-1].char_buffer_max_size = char_buffer_max_size;
        for(i=1; i<token_buffer_size; i++){
            CHJSON_Token_Reset(&(token_buffer[i]));
        }
    } else {
        for(i=0; i<token_buffer_size; i++){
            CHJSON_Token_Reset(&(token_buffer[i]));
        }
    }
    state->n_tokens = 0;
    state->tokens = token_buffer;
    state->max_n_tokens = token_buffer_size;
    state->requires_results_buffer_flushing = 0;
}


#define CHJSON_HANDLE_WHITESPACE_AND_COMMENTS(state, current_byte, characters_types_table, character_status, character_type, ignore_invalid_chars, EXIT_LABEL) \
    character_status = 0; \
    ignore_invalid_chars = 0; \
    switch(state->chars_in_buffer){ \
    case 0: \
        switch(current_byte){ \
        case 0x0: /* zero character */ \
        case 0x9: case 0xA: case 0xB: case 0xC: case 0xD: case 0x20: /* single byte whitespace */ \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
            goto EXIT_LABEL; \
        case 0xC2: case 0xE1: case 0xE2: case 0xE3: case 0xEF: /* first byte of multi-byte whitespace */ \
            if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
            } else { \
                state->char_buffer[0] = current_byte; \
                state->chars_in_buffer = 1; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
            } \
            goto EXIT_LABEL; \
        case '/': /* potential start of comment */ \
            if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
            } else { \
                state->char_buffer[0] = current_byte; \
                state->chars_in_buffer = 1; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
            } \
            goto EXIT_LABEL; \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_VALID; \
            goto EXIT_LABEL; \
        } \
    case 1: \
        switch(state->char_buffer[0]){ \
        case 0xC2: \
            switch(current_byte){ \
            case 0x85: case 0xA0: /* 2-byte whitespace */ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE1: \
           switch(current_byte){ \
            case 0x9A: case 0xA0: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE2: \
           switch(current_byte){ \
            case 0x80: case 0x81: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE3: \
           switch(current_byte){ \
            case 0x80: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xEF: \
           switch(current_byte){ \
            case 0xBB: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case '/': \
            switch(current_byte){ \
            case '*': /* start of multi-line comment */ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_MULTILINE_COMMENT; \
                goto EXIT_LABEL; \
            case '/': /* start of single-line comment */ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_SINGLELINE_COMMENT; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                ignore_invalid_chars = 1; \
                goto EXIT_LABEL; \
            } \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
            if((current_byte & 0xc0) != 0x80){ \
                ignore_invalid_chars = 1; \
            } \
            goto EXIT_LABEL; \
        } \
    case 2: \
        switch((((int)(state->char_buffer[0])) << 8) | ((int)(state->char_buffer[1]))){ \
        case 0xE19A: \
            switch(current_byte){ \
            case 0x80: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE1A0: \
            switch(current_byte){ \
            case 0x8E: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE280: \
            switch(current_byte){ \
            case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: case 0x86: case 0x87: case 0x88: case 0x89: case 0x8A: case 0x8B: case 0x8C: case 0x8D: case 0xA8: case 0xA9: case 0xAF: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE281: \
            switch(current_byte){ \
            case 0x9F: case 0xA0: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE380: \
            switch(current_byte){ \
            case 0x80: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xEFBB: \
            switch(current_byte){ \
            case 0xBF: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
                if((current_byte & 0xc0) != 0x80){ \
                    ignore_invalid_chars = 1; \
                } \
                goto EXIT_LABEL; \
            } \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
            if((current_byte & 0xc0) != 0x80){ \
                ignore_invalid_chars = 1; \
            } \
            goto EXIT_LABEL; \
        } \
    default: \
        /* this should NEVER happen */ \
        character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
        goto EXIT_LABEL; \
    } \
    EXIT_LABEL: \
    if(character_status != CHJSON_TOKENIZER_NEXT_CHARACTER_PART && character_status != CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID){ \
        state->chars_in_buffer = 0; \
    } \
    if(character_status == CHJSON_TOKENIZER_NEXT_CHARACTER_VALID) { \
        character_type = characters_types_table[(current_byte & 0x7F) - 33]; \
        if(character_type == JSON_CHAR_INVALID){ \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID; \
        } else { \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_VALID; \
        } \
    }


#define CHJSON_HANDLE_TEXT_WHITESPACE(state, current_byte, character_status, EXIT_LABEL) \
    character_status = 0; \
    /*ignore_invalid_chars = 0;*/ \
    switch(state->chars_in_buffer){ \
    case 0: \
        switch(current_byte){ \
        case 0x0: /* zero character */ \
        case 0x9: case 0xA: case 0xB: case 0xC: case 0xD: case 0x20: /* single byte whitespace */ \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
            goto EXIT_LABEL; \
        case 0xC2: case 0xE1: case 0xE2: case 0xE3: case 0xEF: /* first byte of multi-byte whitespace */ \
            state->char_buffer[0] = current_byte; \
            state->chars_in_buffer = 1; \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
            goto EXIT_LABEL; \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
            goto EXIT_LABEL; \
        } \
    case 1: \
        switch(state->char_buffer[0]){ \
        case 0xC2: \
            switch(current_byte){ \
            case 0x85: case 0xA0: /* 2-byte whitespace */ \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE1: \
           switch(current_byte){ \
            case 0x9A: case 0xA0: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE2: \
           switch(current_byte){ \
            case 0x80: case 0x81: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE3: \
           switch(current_byte){ \
            case 0x80: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xEF: \
           switch(current_byte){ \
            case 0xBB: /* second byte of multi-byte whitespace */ \
                state->char_buffer[1] = current_byte; \
                state->chars_in_buffer = 2; \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_PART; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
            if((current_byte & 0xc0) != 0x80){ \
                /*ignore_invalid_chars = 1;*/ \
            } \
            goto EXIT_LABEL; \
        } \
    case 2: \
        switch((((int)(state->char_buffer[0])) << 8) | ((int)(state->char_buffer[1]))){ \
        case 0xE19A: \
            switch(current_byte){ \
            case 0x80: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE1A0: \
            switch(current_byte){ \
            case 0x8E: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE280: \
            switch(current_byte){ \
            case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: case 0x86: case 0x87: case 0x88: case 0x89: case 0x8A: case 0x8B: case 0x8C: case 0x8D: case 0xA8: case 0xA9: case 0xAF: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE281: \
            switch(current_byte){ \
            case 0x9F: case 0xA0: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xE380: \
            switch(current_byte){ \
            case 0x80: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        case 0xEFBB: \
            switch(current_byte){ \
            case 0xBF: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE; \
                goto EXIT_LABEL; \
            default: \
                character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
                if((current_byte & 0xc0) != 0x80){ \
                    /*ignore_invalid_chars = 1;*/ \
                } \
                goto EXIT_LABEL; \
            } \
        default: \
            character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
            if((current_byte & 0xc0) != 0x80){ \
                /*ignore_invalid_chars = 1;*/ \
            } \
            goto EXIT_LABEL; \
        } \
    default: \
        /* this should NEVER happen */ \
        character_status = CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE; \
        goto EXIT_LABEL; \
    } \
    EXIT_LABEL:

#define DECORATE_TEXT_TOKEN(state, current) \
    switch(state->ctbl_text_ws | (state->ctbl_text_we << 1)){ \
    case 1: \
        current->token_type = CHJSON_TOKEN_CTBL_WORD_PART_SW; \
        break; \
    case 2: \
        current->token_type = CHJSON_TOKEN_CTBL_WORD_PART_EW; \
        break; \
    case 3: \
        current->token_type = CHJSON_TOKEN_CTBL_WORD_PART_SW_EW; \
        break; \
    default: \
        current->token_type = CHJSON_TOKEN_CTBL_WORD_PART; \
        break; \
    } \

#define DECORATE_TIDLE_TOKEN(state, current) \
    switch(state->ctbl_text_ws | (state->ctbl_text_we << 1)){ \
    case 1: \
        current->token_type = CHJSON_TOKEN_CTBL_TILDE_SW; \
        break; \
    case 2: \
        current->token_type = CHJSON_TOKEN_CTBL_TILDE_EW; \
        break; \
    case 3: \
        current->token_type = CHJSON_TOKEN_CTBL_TILDE_SW_EW; \
        break; \
    default: \
        current->token_type = CHJSON_TOKEN_CTBL_TILDE; \
        break; \
    } \


/* ----- Core UTF8 Encoder functions (copied from utf8.c) ----- */

void CHJSON_Tokenizer_UTF8_Encoder_Encode_N_Bytes(unsigned long long codepoint, size_t n_bytes, unsigned char* buffer);

size_t CHJSON_Tokenizer_UTF8_Encoder_Get_Number_Of_Bytes(unsigned long long codepoint);

size_t CHJSON_Tokenizer_UTF8_Encoder_Encode_Single(unsigned long long codepoint, unsigned char * buffer);

/* convert utf-16 codepoints to utf-8 stream, and embed it to the token buffer */
void CHJSON_Tokenizer_UTF16_Transcode(CHJSON_Tokenizer_State *state, CHJSON_Token *token, unsigned long long * codepoints, size_t n_codepoints){
    size_t enc_n_bytes, codepoint0_bytes, codepoint1_bytes;
    if(n_codepoints == 2 && codepoints[0] >= 0xD800 && codepoints[0] < 0xDC00 && codepoints[1] >= 0xDC00 && codepoints[1] < 0xE000) {
        /* low-hi surrogate pair */
        codepoints[0] = (((codepoints[0] & 0x3ff) << 10) | (codepoints[1] & 0x3ff)) | 0x10000;
        n_codepoints = 1;
    }
    if(n_codepoints == 2 && codepoints[1] >= 0xD800 && codepoints[1] < 0xDC00 && codepoints[0] >= 0xDC00 && codepoints[0] < 0xE000) {
        /* hi-low surrogate pair */
        codepoints[0] = (((codepoints[1] & 0x3ff) << 10) | (codepoints[0] & 0x3ff)) | 0x10000;
        n_codepoints = 1;
    }
    codepoint0_bytes = CHJSON_Tokenizer_UTF8_Encoder_Get_Number_Of_Bytes(codepoints[0]);
    enc_n_bytes = codepoint0_bytes;
    if(n_codepoints > 1){
        codepoint1_bytes = CHJSON_Tokenizer_UTF8_Encoder_Get_Number_Of_Bytes(codepoints[1]);
        enc_n_bytes += codepoint1_bytes;
    }
    if(token->char_buffer_size + enc_n_bytes >= token->char_buffer_max_size){
        CHJSON_Token_Expand_Buffer(state, token, enc_n_bytes);
    }
    CHJSON_Tokenizer_UTF8_Encoder_Encode_N_Bytes(codepoints[0], codepoint0_bytes, &(token->char_buffer[token->char_buffer_size]));
    token->char_buffer_size += codepoint0_bytes;
    if(n_codepoints > 1){
        CHJSON_Tokenizer_UTF8_Encoder_Encode_N_Bytes(codepoints[1], codepoint1_bytes, &(token->char_buffer[token->char_buffer_size]));
        token->char_buffer_size += codepoint1_bytes;
    }
}

void CHJSON_Tokenizer_Get_Valid_Keymaps(CHJSON_Tokenizer_Keymaps* keymaps, int level){
    static const int character_types_table_JSON_EXPECTS_VALUE[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  6, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_VALUE = (int*)character_types_table_JSON_EXPECTS_VALUE;
    static const int character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
        /*]*/ 11, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET;
    static const int character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  7, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/ 11, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
    static const int character_types_table_JSON_EXPECTS_KEY[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_KEY = (int*)character_types_table_JSON_EXPECTS_KEY;
    static const int character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/ 13, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE = (int*)character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
    static const int character_types_table_JSON_EXPECTS_COLON[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  8, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_COLON = (int*)character_types_table_JSON_EXPECTS_COLON;
    static const int character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  7, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/ 13, /*~*/  0, /*DEL*/ 0
    };
    keymaps->character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE = (int*)character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;


    /* for JSON numbers */
    static const int number_character_types_table_NUM_AFTER_FIRST_ZERO[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  1, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
        /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_NUM_AFTER_FIRST_ZERO = (int*)number_character_types_table_NUM_AFTER_FIRST_ZERO;
    static const int number_character_types_table_NUM_AFTER_SIGN[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_NUM_AFTER_SIGN = (int*)number_character_types_table_NUM_AFTER_SIGN;

    static const int number_character_types_table_NUM_AFTER_INT[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  1, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  9, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  9, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_NUM_AFTER_INT = (int*)number_character_types_table_NUM_AFTER_INT;
    static const int number_character_types_table_NUM_AFTER_DP[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_NUM_AFTER_DP = (int*)number_character_types_table_NUM_AFTER_DP;
    static const int number_character_types_table_NUM_AFTER_DP_NUM[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  9, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  9, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_NUM_AFTER_DP_NUM = (int*)number_character_types_table_NUM_AFTER_DP_NUM;
    static const int number_character_types_table_E_BEFORE_SIGN[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  1, /*,*/  0, /*-*/  1, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_E_BEFORE_SIGN = (int*)number_character_types_table_E_BEFORE_SIGN;
    static const int number_character_types_table_E_AFTER_SIGN[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_E_AFTER_SIGN = (int*)number_character_types_table_E_AFTER_SIGN;
    static const int number_character_types_table_AFTER_X[] = { /* (byte & 0x7F) - 33
         0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
         4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
         8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
        12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
        /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
        /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
        /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
        /*?*/  0, /*@*/  0, /*A*/  9, /*B*/  9, /*C*/  9, /*D*/  9, /*E*/  9, /*F*/  9, /*G*/  0, /*H*/  0,
        /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
        /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
        /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  9, /*b*/  9, /*c*/  9, /*d*/  9, /*e*/  9, /*f*/  9,
        /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
        /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
        /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
    };
    keymaps->number_character_types_table_AFTER_X = (int*)number_character_types_table_AFTER_X;

    static const char* keywords[] = {"true", "false", "null", "NaN", "nan", "Inf", "inf"};
    static const size_t keyword_sizes[] = {4, 5, 4, 3, 3, 3, 3};
    static const int keyword_types[] = {CHJSON_TOKENIZER_KEYWORD_TYPE_TRUE, CHJSON_TOKENIZER_KEYWORD_TYPE_FALSE, CHJSON_TOKENIZER_KEYWORD_TYPE_NULL, CHJSON_TOKENIZER_KEYWORD_TYPE_NAN, CHJSON_TOKENIZER_KEYWORD_TYPE_NAN, CHJSON_TOKENIZER_KEYWORD_TYPE_INF, CHJSON_TOKENIZER_KEYWORD_TYPE_INF};
    keymaps->keywords = (unsigned char **)keywords;
    keymaps->keyword_sizes = (size_t*)keyword_sizes;
    keymaps->keyword_types = (int*)keyword_types;
    keymaps->n_keywords = 3;

    if(level > CHJSON_TOKENIZING_MODE_JSON_STRICT){
        keymaps->n_keywords = 7;
        static const int character_types_table_JSON_EXPECTS_VALUE_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE = (int*)character_types_table_JSON_EXPECTS_VALUE_RELAXED;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/ 11, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET_RELAXED;
        static const int character_types_table_JSON_EXPECTS_KEY_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/ 14, /*B*/ 14, /*C*/ 14, /*D*/ 14, /*E*/ 14, /*F*/ 14, /*G*/ 14, /*H*/ 14,
            /*I*/ 14, /*J*/ 14, /*K*/ 14, /*L*/ 14, /*M*/ 14, /*N*/ 14, /*O*/ 14, /*P*/ 14, /*Q*/ 14, /*R*/ 14,
            /*S*/ 14, /*T*/ 14, /*U*/ 14, /*V*/ 14, /*W*/ 14, /*X*/ 14, /*Y*/ 14, /*Z*/ 14, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/ 14, /*`*/  0, /*a*/ 14, /*b*/ 14, /*c*/ 14, /*d*/ 14, /*e*/ 14, /*f*/ 14,
            /*g*/ 14, /*h*/ 14, /*i*/ 14, /*j*/ 14, /*k*/ 14, /*l*/ 14, /*m*/ 14, /*n*/ 14, /*o*/ 14, /*p*/ 14,
            /*q*/ 14, /*r*/ 14, /*s*/ 14, /*t*/ 14, /*u*/ 14, /*v*/ 14, /*w*/ 14, /*x*/ 14, /*y*/ 14, /*z*/ 14,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_KEY = (int*)character_types_table_JSON_EXPECTS_KEY_RELAXED;
        static const int character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/ 14, /*B*/ 14, /*C*/ 14, /*D*/ 14, /*E*/ 14, /*F*/ 14, /*G*/ 14, /*H*/ 14,
            /*I*/ 14, /*J*/ 14, /*K*/ 14, /*L*/ 14, /*M*/ 14, /*N*/ 14, /*O*/ 14, /*P*/ 14, /*Q*/ 14, /*R*/ 14,
            /*S*/ 14, /*T*/ 14, /*U*/ 14, /*V*/ 14, /*W*/ 14, /*X*/ 14, /*Y*/ 14, /*Z*/ 14, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/ 14, /*`*/  0, /*a*/ 14, /*b*/ 14, /*c*/ 14, /*d*/ 14, /*e*/ 14, /*f*/ 14,
            /*g*/ 14, /*h*/ 14, /*i*/ 14, /*j*/ 14, /*k*/ 14, /*l*/ 14, /*m*/ 14, /*n*/ 14, /*o*/ 14, /*p*/ 14,
            /*q*/ 14, /*r*/ 14, /*s*/ 14, /*t*/ 14, /*u*/ 14, /*v*/ 14, /*w*/ 14, /*x*/ 14, /*y*/ 14, /*z*/ 14,
            /*{*/  0, /*|*/  0, /*}*/ 13, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE = (int*)character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE_RELAXED;

        /* for JSON numbers */
        static const int number_character_types_table_NUM_AFTER_FIRST_ZERO_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  1, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  9, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  9, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  9, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  9, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->number_character_types_table_NUM_AFTER_FIRST_ZERO = (int*)number_character_types_table_NUM_AFTER_FIRST_ZERO_RELAXED;
        static const int number_character_types_table_NUM_AFTER_SIGN_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  1, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->number_character_types_table_NUM_AFTER_SIGN = (int*)number_character_types_table_NUM_AFTER_SIGN_RELAXED;

        static const int number_character_types_table_NUM_AFTER_DP_RELAXED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  9, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  9, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->number_character_types_table_NUM_AFTER_DP = (int*)number_character_types_table_NUM_AFTER_DP_RELAXED;
    }

    if(level > CHJSON_TOKENIZING_MODE_JSON_RELAXED){
        static const int character_types_table_JSON_EXPECTS_VALUE_EXTENDED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE = (int*)character_types_table_JSON_EXPECTS_VALUE_EXTENDED;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET_EXTENDED[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/ 11, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET_EXTENDED;
    }

    if(level > CHJSON_TOKENIZING_MODE_JSON_EXTENDED){
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_COMPOSITIONAL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  1, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  1, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  1, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/  0, /*^*/  1, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  1, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_COMPOSITIONAL;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET_COMPOSITIONAL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  1, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  1, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  1, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/ 11, /*^*/  1, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  1, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET_COMPOSITIONAL;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_REVERSE_COMPOSITIONAL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  0, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  0, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  1, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_REVERSE = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_REVERSE_COMPOSITIONAL;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET_COMPOSITIONAL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  1, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  7, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  1, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/ 11, /*^*/  1, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET_COMPOSITIONAL;
        static const int character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE_COMPOSITIONAL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
            /*!*/  0, /*"*/  2, /*#*/  0, /*$*/ 27, /*%*/  0, /*&*/  1, /*'*/  3, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  6, /*,*/  7, /*-*/  6, /*.*/  6, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
            /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  1, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 10, /*\*/  0,
            /*]*/  0, /*^*/  1, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  9,
            /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  9, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/ 13, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE = (int*)character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE_COMPOSITIONAL;
    }

    /* ------------------------ CTBL ------------------------- */
    if(level >= CHJSON_TOKENIZING_MODE_CTBL){
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_CTBL;

        static const int character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE_CTBL;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  4, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_CTBL;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_CTBL;

        /* for all element type tags */
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG_CTBL;
        static const int character_types_table_CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/ 20, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG_CTBL;
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_CTBL;
        static const int character_types_table_CTBL_EXPECTS_INDEX_IDENTIFIER_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_INDEX_IDENTIFIER = (int*)character_types_table_CTBL_EXPECTS_INDEX_IDENTIFIER_CTBL;
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG_CTBL;

        /* for instance element type tags */
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG_CTBL;
        static const int character_types_table_CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/ 20, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG_CTBL;

        /* for element tags under element definitions*/
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG_CTBL;

        /* for any type of element */
        static const int character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/ 25, /*B*/ 25, /*C*/ 25, /*D*/ 25, /*E*/ 25, /*F*/ 25, /*G*/ 25, /*H*/ 25,
            /*I*/ 25, /*J*/ 25, /*K*/ 25, /*L*/ 25, /*M*/ 25, /*N*/ 25, /*O*/ 25, /*P*/ 25, /*Q*/ 25, /*R*/ 25,
            /*S*/ 25, /*T*/ 25, /*U*/ 25, /*V*/ 25, /*W*/ 25, /*X*/ 25, /*Y*/ 25, /*Z*/ 25, /*[*/  0, /*\*/  0,
            /*]*/ 16, /*^*/  0, /*_*/ 25, /*`*/  0, /*a*/ 25, /*b*/ 25, /*c*/ 25, /*d*/ 25, /*e*/ 25, /*f*/ 25,
            /*g*/ 25, /*h*/ 25, /*i*/ 25, /*j*/ 25, /*k*/ 25, /*l*/ 25, /*m*/ 25, /*n*/ 25, /*o*/ 25, /*p*/ 25,
            /*q*/ 25, /*r*/ 25, /*s*/ 25, /*t*/ 25, /*u*/ 25, /*v*/ 25, /*w*/ 25, /*x*/ 25, /*y*/ 25, /*z*/ 25,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG = (int*)character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG_CTBL;

        /* ---------- for placeholder --------------*/
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/ 23, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/ 24, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/ 24, /*2*/ 24, /*3*/ 24, /*4*/ 24,
            /*5*/ 24, /*6*/ 24, /*7*/ 24, /*8*/ 24, /*9*/ 24, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/ 21, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/ 24, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/ 24, /*2*/ 24, /*3*/ 24, /*4*/ 24,
            /*5*/ 24, /*6*/ 24, /*7*/ 24, /*8*/ 24, /*9*/ 24, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/ 21, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/ 20, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/ 21, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/ 24, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/ 24, /*2*/ 24, /*3*/ 24, /*4*/ 24,
            /*5*/ 24, /*6*/ 24, /*7*/ 24, /*8*/ 24, /*9*/ 24, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/ 24, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/ 24, /*2*/ 24, /*3*/ 24, /*4*/ 24,
            /*5*/ 24, /*6*/ 24, /*7*/ 24, /*8*/ 24, /*9*/ 24, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/ 22, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/ 21, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/ 20, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_GT_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_COLON_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/ 20, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_COLON_CTBL;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_GT_CTBL[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/ 18,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_GT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_GT_CTBL;

        /* ------ for CTBL with text segments ------ */
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/ 17, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT;

        static const int character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  5, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/ 12, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_CTBL_TEXT;
        static const int character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT[] = { /* (byte & 0x7F) - 33
             0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
             4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
             8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
            12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
            15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
            19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
            23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
            /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/ 19, /*)*/  0, /***/  0,
            /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
            /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
            /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
            /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
            /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/ 15, /*\*/  0,
            /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
            /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
            /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
            /*{*/  0, /*|*/ 26, /*}*/  0, /*~*/  0, /*DEL*/ 0
        };
        keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT = (int*)character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_CTBL_TEXT;

    }


}

int* CHJSON_Tokenizer_Get_Expected_Keymap(CHJSON_Tokenizer_Keymaps *keymaps, int expects){
    int* character_types_table;
    switch(expects){
    case JSON_EXPECTS_VALUE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE;
        } break;
    case JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET;
        } break;
    case JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
        } break;
    case JSON_EXPECTS_KEY: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_KEY;
        } break;
    case JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
        } break;
    case JSON_EXPECTS_COLON: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_COLON;
        } break;
    case JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
        } break;
    /* these cases are for compositional JSON */
    case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE;
        } break;
    case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET;
        } break;
    case JSON_EXPECTS_VALUE_OR_REVERSE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_REVERSE;
        } break;
    case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET;
        } break;
    case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE: {
            character_types_table = keymaps->character_types_table_JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE;
        } break;
    /* these cases are for CTBL */
    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
        } break;

    case CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
        } break;

    /* these cases are for CTBL with text */
    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
        } break;

    case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_OR_TEXT;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
        } break;
    case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
        } break;

    /* for CTBL element tags */
    case CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
        } break;
    case CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
        } break;
    case CTBL_EXPECTS_IDENTIFIER: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER;
        } break;
    case CTBL_EXPECTS_INDEX_IDENTIFIER: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_INDEX_IDENTIFIER;
        } break;
    case CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG;
        } break;

    case CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
        } break;
    case CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG;
        } break;

    case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
        } break;

    case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;
        } break;

    /* for placeholders */
    case CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER;
        } break;
    case CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_COLON_OR_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON_OR_GT;
        } break;
    case CTBL_EXPECTS_ELEMENT_COLON: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_COLON;
        } break;
    case CTBL_EXPECTS_ELEMENT_GT: {
            character_types_table = keymaps->character_types_table_CTBL_EXPECTS_ELEMENT_GT;
        } break;
    default:
        character_types_table = NULL;
        break;
    }
    return character_types_table;
}


int DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(int state) {
	switch(state){
		case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_ELEMENT;
		case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
		case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
		case CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_ELEMENT;
		case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
		case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN:
			return CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
		case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
		case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
		case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
		case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_ELEMENT_OR_TEXT;
		case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
		case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
		case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
			return CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
		default:
			return 0;
	}
}

CHJSON_Syntax_State* CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(CHJSON_Tokenizer_State *state, int new_space){
    state->syntax_space_stack_pointer++;
    if(state->syntax_space_stack_pointer >= state->syntax_state_stack_size){
        size_t max_stack_size = state->syntax_state_stack_size * 2;
        if(state->syntax_state_stack_max_size > 0 && max_stack_size > state->syntax_state_stack_max_size){
            max_stack_size = state->syntax_state_stack_max_size;
            if(max_stack_size <= state->syntax_state_stack_size){
                state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_MAX_RECURSION_DEPTH_REACHED);
            }
        }
        CHJSON_Syntax_State* new_stack = malloc(sizeof(CHJSON_Syntax_State) * max_stack_size);
        if(new_stack == NULL){
            state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
        }
        memcpy(new_stack, state->syntax_state_stack, sizeof(CHJSON_Syntax_State) * state->syntax_state_stack_size);
        free(state->syntax_state_stack);
        state->syntax_state_stack = new_stack;
        state->syntax_state_stack_size = max_stack_size;
    }
    CHJSON_Syntax_State* syntax_state = &(state->syntax_state_stack[state->syntax_space_stack_pointer - 1]);
    syntax_state->space = new_space;
    syntax_state->ctbl_instance = state->syntax_state_stack[state->syntax_space_stack_pointer - 2].ctbl_instance;
    return syntax_state;
}

void CHJSON_CHECK_FOR_STOP_CONDITION(CHJSON_Tokenizer_State *state, CHJSON_Token *current){
    if(state->break_condition == CHJSON_BREAK_CONDITION_JSON_VALUE && state->syntax_space_stack_pointer == 1){
        switch(current->token_type){
        case CHJSON_TOKEN_JSON_BOOLEAN: case CHJSON_TOKEN_JSON_NULL: case CHJSON_TOKEN_JSON_NUMBER: case CHJSON_TOKEN_JSON_STRING: case CHJSON_TOKEN_JSON_EXTENSION:
        case CHJSON_TOKEN_JSON_BRACKET_CLOSE: case CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE:
            state->json_break_condition_reached = 1;
        default:
            break;
        }
    }
}

int CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(CHJSON_Tokenizer_State *state){
    size_t i;
    for(i=state->syntax_space_stack_pointer; i>0; i--){
        if(i > 1 && state->syntax_state_stack[i-1].space != CHJSON_SPACE_CTBL_SCOPE){
            return 0;
        }
    }
    return 1;
}

void CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(CHJSON_Tokenizer_State *state, CHJSON_Token *current){
    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
        state->ctbl_element_already_processed = 1;
    }
}

void CHJSON_TOKENIZER_ADVANCE_TOKEN(CHJSON_Token* current, CHJSON_Tokenizer_State* state, CHJSON_Syntax_State* syntax_state) {

    int is_value_token = 0;

    switch(syntax_state->space){
    case CHJSON_SPACE_OUTSIDE: {
        switch(syntax_state->expects){
        case JSON_EXPECTS_VALUE: {
            is_value_token = 1;
        } break;
        case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                        }
                    } else {
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                        }
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                        }
                    } else {
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                        }
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                        }
                    } else {
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                        }
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                        }
                    } else {
                        if(state->ctbl_text_enabled != 0){
                            syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                        } else {
                            syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                        }
                    }
                } break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        default:
            break;
        }
    } break;
    case CHJSON_SPACE_CTBL_ELEMENT_CHILDREN: {
        switch(syntax_state->expects){
        case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_CLOSE: {
                    state->syntax_space_stack_pointer--;
                    /* CTBL Element break condition */
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT && state->syntax_space_stack_pointer==1){
                        state->ctbl_break_condition_reached = 1;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_PCLOSE_OR_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_CLOSE: {
                    state->syntax_space_stack_pointer--;
                    /* CTBL Element break condition */
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT && state->syntax_space_stack_pointer==1){
                        state->ctbl_break_condition_reached = 1;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_CLOSE: {
                    state->syntax_space_stack_pointer--;
                    /* CTBL Element break condition */
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT && state->syntax_space_stack_pointer==1){
                        state->ctbl_break_condition_reached = 1;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_CLOSE: {
                    state->syntax_space_stack_pointer--;
                    /* CTBL Element break condition */
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT && state->syntax_space_stack_pointer==1){
                        state->ctbl_break_condition_reached = 1;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;

        default:
            break;
        }
    } break;
    case CHJSON_SPACE_CTBL_SCOPE: {
        switch(syntax_state->expects){
        case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_CLOSE: {
                    state->syntax_space_stack_pointer--;
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN: case CTBL_EXPECTS_SCLOSE_OR_ELEMENT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_CLOSE: {
                    state->syntax_space_stack_pointer--;
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_CLOSE: {
                    state->syntax_space_stack_pointer--;
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;
        case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE: case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN: case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT: {
            switch(current->token_type){
                case CHJSON_TOKEN_CTBL_ELEMENT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 1;
                    /*syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG;*/
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_TAG);
                        syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE;
                    syntax_state->helper_state = 0;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG);
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                } break;
                case CHJSON_TOKEN_CTBL_TEXT_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_TEXT);
                    syntax_state->expects = CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE; /* never checked */
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    int p_inst = syntax_state->ctbl_instance;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_SCOPE);
                    syntax_state->ctbl_instance = p_inst;
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_PAREN_OPEN: {
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    if(syntax_state->helper_state == 1){
                        int p_inst = syntax_state->ctbl_instance;
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = p_inst;
                    } else {
                        syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_ELEMENT_CHILDREN);
                        syntax_state->ctbl_instance = 0;
                    }
                    if(syntax_state->ctbl_instance == 0){
                        syntax_state->expects = CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT;
                    } else {
                        syntax_state->expects = CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT;
                    }
                } break;
                case CHJSON_TOKEN_CTBL_SCOPE_CLOSE: {
                    state->syntax_space_stack_pointer--;
                } break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol is not encountered */
                    break;
                default:
                    syntax_state->expects = CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN;
                    is_value_token = 1;
                    break;
            }
        } break;

        default:
            break;
        }
    } break;
    case CHJSON_SPACE_JSON_LIST:{
        switch(syntax_state->expects){
        case JSON_EXPECTS_VALUE: {
            is_value_token = 1;
            syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
        } break;
        case JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET: {
            if(current->token_type == CHJSON_TOKEN_JSON_BRACKET_CLOSE){
                state->syntax_space_stack_pointer--;
            } else {
                is_value_token = 1;
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
            }
        } break;
        case JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET: {
            if(current->token_type == CHJSON_TOKEN_JSON_BRACKET_CLOSE){
                state->syntax_space_stack_pointer--;
            } else {
                if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){
                    syntax_state->expects = JSON_EXPECTS_VALUE;
                } else if(state->tokenizing_mode <= CHJSON_TOKENIZING_MODE_JSON_EXTENDED) {
                    syntax_state->expects = JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET;
                } else {
                    syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET;
                }
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET: {
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_OVERRIDE: case CHJSON_TOKEN_JSON_MERGE: case CHJSON_TOKEN_JSON_INSERT:
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_REVERSE;
                break;
            case CHJSON_TOKEN_JSON_REVERSE:
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET;
                break;
            case CHJSON_TOKEN_JSON_DELETE:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
                break;
            case CHJSON_TOKEN_JSON_BRACKET_CLOSE:
                state->syntax_space_stack_pointer--;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
                is_value_token = 1;
                break;
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_REVERSE: {
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_REVERSE:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
                is_value_token = 1;
                break;
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET: {
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_OVERRIDE: case CHJSON_TOKEN_JSON_MERGE: case CHJSON_TOKEN_JSON_INSERT:
                syntax_state->expects = JSON_EXPECTS_VALUE;
                break;
            case CHJSON_TOKEN_JSON_COMMA:
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET;
                break;
            case CHJSON_TOKEN_JSON_BRACKET_CLOSE:
                state->syntax_space_stack_pointer--;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET;
                is_value_token = 1;
                break;
            }
        } break;
        default:
            break;
        }
    } break;
    case CHJSON_SPACE_JSON_DICTIONARY:{
        switch(syntax_state->expects){
        case JSON_EXPECTS_KEY: {
            syntax_state->expects = JSON_EXPECTS_COLON;
        } break;
        case JSON_EXPECTS_VALUE: {
            syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
            is_value_token = 1;
        } break;
        case JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE: {
            if(current->token_type == CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE){
                state->syntax_space_stack_pointer--;
            } else {
                syntax_state->expects = JSON_EXPECTS_COLON;
            }
        } break;
        case JSON_EXPECTS_COLON: {
            if(state->tokenizing_mode <= CHJSON_TOKENIZING_MODE_JSON_EXTENDED){
                syntax_state->expects = JSON_EXPECTS_VALUE;
            } else {
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE;
            }
        } break;

        case JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE: {
            if(current->token_type == CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE){
                state->syntax_space_stack_pointer--;
            } else {
                if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){
                    syntax_state->expects = JSON_EXPECTS_KEY;
                } else {
                    syntax_state->expects = JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
                }
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE:{
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_OVERRIDE: case CHJSON_TOKEN_JSON_MERGE: case CHJSON_TOKEN_JSON_INSERT:
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_REVERSE;
                break;
            case CHJSON_TOKEN_JSON_REVERSE:
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE;
                break;
            case CHJSON_TOKEN_JSON_DELETE:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
                is_value_token = 1;
                break;
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_REVERSE: {
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_REVERSE:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
                is_value_token = 1;
                break;
            }
        } break;
        case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE: {
            switch(current->token_type){
            case CHJSON_TOKEN_JSON_OVERRIDE: case CHJSON_TOKEN_JSON_MERGE: case CHJSON_TOKEN_JSON_INSERT:
                syntax_state->expects = JSON_EXPECTS_VALUE;
                break;
            case CHJSON_TOKEN_JSON_COMMA:
                syntax_state->expects = JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
                break;
            case CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE:
                state->syntax_space_stack_pointer--;
                break;
            default:
                syntax_state->expects = JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE;
                is_value_token = 1;
                break;
            }
        } break;

        default:
            break;
        }
    } break;

    case CHJSON_SPACE_CTBL_PLACEHOLDER: {
        switch(syntax_state->expects){
            case CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT:{
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_EXCLUDE:
                    syntax_state->helper_state = 1; /* exclude symbol is encountered */
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT;
                    break;
                case CHJSON_TOKEN_CTBL_REVERSE:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON;
                    break;
                case CHJSON_TOKEN_CTBL_NUMBER:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON_OR_GT;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT:{
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON;
                    break;
                case CHJSON_TOKEN_CTBL_NUMBER:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON_OR_GT;
                    break;
                case CHJSON_TOKEN_CTBL_REVERSE:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT:{
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON;
                    break;
                case CHJSON_TOKEN_CTBL_NUMBER:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_COLON_OR_GT;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_COLON:{
                syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER;
            } break;
            case CTBL_EXPECTS_ELEMENT_COLON_OR_GT:{
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_COLON:
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER:{
                if(syntax_state->helper_state == 0){ /* exclude symbol wasn't encountered */
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT;
                } else {
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_GT;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT:{
                if(current->token_type == CHJSON_TOKEN_CTBL_REVERSE){
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_GT;
                } else {
                    state->syntax_space_stack_pointer--;
                }
            } break;
            case CTBL_EXPECTS_ELEMENT_GT:{
                state->syntax_space_stack_pointer--;
            } break;
            default:
                break;
        }
    } break;
    case CHJSON_SPACE_CTBL_ELEMENT_TAG: {
        switch(syntax_state->expects){
            case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG: case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_IDENTIFIER:
                    syntax_state->expects = CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_LT:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
                    syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_CTBL_PLACEHOLDER);
                    syntax_state->expects = CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT;
                    syntax_state->helper_state = 0; /* exclusion symbol not encountered */
                    break;
                case CHJSON_TOKEN_CTBL_BAR:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                    break;
                }
            } break;
            case CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_IDENTIFIER:
                    syntax_state->expects = CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_BAR:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                    break;
                }
            } break;
            case CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_BAR:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_COLON:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                    break;
                }
            } break;
            case CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_IDENTIFIER:
                    syntax_state->expects = CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                    break;
                }
            } break;

            case CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_COLON:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                    break;
                }
            } break;
            case CTBL_EXPECTS_IDENTIFIER: {
                syntax_state->expects = CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
            } break;
            case CTBL_EXPECTS_INDEX_IDENTIFIER: {
                syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG;
            } break;
            case CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG: {
                if(current->token_type == CHJSON_TOKEN_CTBL_ELEMENT_CLOSE){
                    state->syntax_space_stack_pointer--;
                    CHJSON_EXAMINE_ELEMENT_TAG_CLOSE_FOR_STOP_CONDITION(state, current);
                }
            } break;
            default:
                break;
        }
    } break;


    case CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG: {
        switch(syntax_state->expects){
            case CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_IDENTIFIER:
                    syntax_state->expects = CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;

            case CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG: {
                switch(current->token_type){
                case CHJSON_TOKEN_CTBL_COLON:
                    syntax_state->expects = CTBL_EXPECTS_IDENTIFIER;
                    break;
                case CHJSON_TOKEN_CTBL_QM:
                    syntax_state->expects = CTBL_EXPECTS_INDEX_IDENTIFIER;
                    break;
                default:
                    state->syntax_space_stack_pointer--;
                    break;
                }
            } break;
            case CTBL_EXPECTS_IDENTIFIER: {
                syntax_state->expects = CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG;
            } break;
            case CTBL_EXPECTS_INDEX_IDENTIFIER: {
                syntax_state->expects = CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG;
            } break;
            case CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG: {
                if(current->token_type == CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE){
                    state->syntax_space_stack_pointer--;
                }
            } break;
            default:
                break;
        }
    } break;


    case CHJSON_SPACE_CTBL_TEXT: {
        if(current->token_type == CHJSON_TOKEN_CTBL_TEXT_CLOSE) {
            state->syntax_space_stack_pointer--;
        }
    } break;
    default:
        break;
    }

    if(is_value_token != 0){
        switch(current->token_type){
        case CHJSON_TOKEN_JSON_BRACKET_OPEN: {
            syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_JSON_LIST);
            syntax_state->expects = JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET;
            if(state->tokenizing_mode >= CHJSON_TOKENIZING_MODE_JSON_COMPOSITIONAL){
                syntax_state->expects = JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET;
            }
        } break;
        case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN: {
            syntax_state = CHJSON_TOKENIZER_PUSH_SYNTAX_STATE(state, CHJSON_SPACE_JSON_DICTIONARY);
            syntax_state->expects = JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE;
        } break;
        case CHJSON_TOKEN_INVALID:
        case CHJSON_TOKEN_JSON_NULL:case CHJSON_TOKEN_JSON_BOOLEAN:case CHJSON_TOKEN_JSON_STRING:case CHJSON_TOKEN_JSON_IDENTIFIER:case CHJSON_TOKEN_JSON_NUMBER:case CHJSON_TOKEN_JSON_EXTENSION:
            break;
        default:
            printf("ERROR");
            exit(1);
            break;
        }
    }
    CHJSON_CHECK_FOR_STOP_CONDITION(state, current);
}

void CHJSON_Tokenizer_Execute(CHJSON_Tokenizer_State* state){
    unsigned char current_byte;
    CHJSON_Token* current;

    size_t i;

    if(state->max_n_tokens > 0) {
        current = &(state->tokens[state->n_tokens]);
    }

    if(state->n_tokens >= state->max_n_tokens){
        state->requires_results_buffer_flushing = 1;
        return;
    }

    while(1){
        /* if input buffer is empty, request new data */
        if(state->input_buffer_end <= state->input_buffer_start){
            state->requires_input = 1;
        }

        if(state->n_tokens >= state->max_n_tokens){
            state->requires_results_buffer_flushing = 1;
            return;
        }

        /* if needs input or results buffer, exit */
        if(state->requires_input != 0 || state->requires_results_buffer_flushing != 0){
            break;
        }

        /* read byte */
        current_byte = state->input_buffer[state->input_buffer_start];

        /* advance read buffer */
        state->input_buffer_start++;

        /* increase total byte count */
        state->total_byte_count++;

        CHJSON_Syntax_State * syntax_state = &(state->syntax_state_stack[state->syntax_space_stack_pointer-1]);

        int advance_token = 0;
        switch(state->status){
            case CHJSON_TOKENIZER_STATUS_IDLE: {
                if(state->json_break_condition_reached != 0){
                    state->json_break_condition_reached = 0;
                    state->break_condition_encountered = 1;
                    state->requires_results_buffer_flushing = 1;
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    CHJSON_Token_Reset(current);
                    current->token_type = CHJSON_TOKEN_BREAK;
                    current->offset = state->total_byte_count;
                    current->n_bytes = 0;
                    current = &(state->tokens[++state->n_tokens]);
                    goto CHJSON_END_OF_STATE_LABEL;
                }
                if(state->ctbl_break_condition_reached != 0){
                    state->ctbl_break_condition_reached = 0;
                    state->ctbl_element_already_processed = 0;
                    state->break_condition_encountered = 1;
                    state->requires_results_buffer_flushing = 1;
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    CHJSON_Token_Reset(current);
                    current->token_type = CHJSON_TOKEN_BREAK;
                    current->offset = state->total_byte_count;
                    current->n_bytes = 0;
                    current = &(state->tokens[++state->n_tokens]);
                    goto CHJSON_END_OF_STATE_LABEL;
                }
                int * character_types_table = CHJSON_Tokenizer_Get_Expected_Keymap(state->keymaps, syntax_state->expects);
                int idle_character_status;
                unsigned char idle_character_type;
                int ignore_invalid_chars = 0;

                CHJSON_HANDLE_WHITESPACE_AND_COMMENTS(state, current_byte, character_types_table, idle_character_status, idle_character_type, ignore_invalid_chars, CHJSON_IDLE_STATE_LABEL)

                switch(idle_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE: case CHJSON_TOKENIZER_NEXT_CHARACTER_SINGLELINE_COMMENT: case CHJSON_TOKENIZER_NEXT_CHARACTER_MULTILINE_COMMENT: case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    break;
                default:
                    if(state->invalid_after_break != 0 && state->break_condition_encountered != 0){
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_ANY_NON_EMPTY_TAIL;
                        current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                        current->invalid_offset = state->total_byte_count - state->chars_in_buffer - 1;
                        current->n_bytes = state->chars_in_buffer + 1 - ignore_invalid_chars;
                        state->input_buffer_start -= ignore_invalid_chars;
                        state->total_byte_count-= ignore_invalid_chars;
                        current = &(state->tokens[++state->n_tokens]);
                        state->chars_in_buffer = 0;
                        goto CHJSON_END_OF_STATE_LABEL;
                    }
                }
                switch(idle_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_INVALID:
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                        /* FOR STOP CONDITION */
                        if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                            state->ctbl_element_already_processed = 0;
                            state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                            state->requires_results_buffer_flushing = 1;
                            state->break_condition_encountered = 1;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_BREAK;
                            current->offset = state->total_byte_count - 1; /* break on previous character */
                            current->n_bytes = 0;
                            current = &(state->tokens[++state->n_tokens]);
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }

                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER;
                    current->expected = syntax_state->expects;
                    current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                    current->invalid_offset = state->total_byte_count - state->chars_in_buffer - 1;
                    current->n_bytes = state->chars_in_buffer + 1 - ignore_invalid_chars;
                    state->input_buffer_start -= ignore_invalid_chars;
                    state->total_byte_count-= ignore_invalid_chars;
                    current = &(state->tokens[++state->n_tokens]);
                    state->chars_in_buffer = 0;
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE:
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_SINGLELINE_COMMENT:
                    state->status = CHJSON_TOKENIZER_STATUS_SINGLELINE_COMMENT;
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_MULTILINE_COMMENT:
                    state->status = CHJSON_TOKENIZER_STATUS_MULTILINE_COMMENT;
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_VALID:
                    current->offset = state->total_byte_count-1;
                    switch(idle_character_type){
                    case JSON_CHAR_DQ:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                        current->token_type = CHJSON_TOKEN_JSON_STRING;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case JSON_CHAR_SQ:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                        current->token_type = CHJSON_TOKEN_JSON_STRING;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case JSON_CHAR_NUM:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        current->char_buffer[0] = current_byte;
                        current->char_buffer_size = 1;
                        current->token_type = CHJSON_TOKEN_JSON_NUMBER;
                        current->number_flags = CHJSON_NUMBER_FLAGS_INTEGER;
                        state->status = CHJSON_TOKENIZER_STATUS_NUMBER;
                        switch(current_byte){
                            case '0': {
                                state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_FIRST_ZERO;
                                state->number_expects_character = 0;
                            } break;
                            case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9': {
                                state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_INT;
                                state->number_expects_character = 0;
                            } break;
                            case '+': case '-': {
                                state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_SIGN;
                                state->number_expects_character = 1;
                            } break;
                            case '.': {
                                state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP;
                                current->number_flags |= CHJSON_NUMBER_FLAGS_DECIMAL;
                                state->number_expects_character = 0;
                            } break;
                            default:
                                break;
                        }
                        goto CHJSON_END_OF_STATE_LABEL;
                    case JSON_CHAR_COMMA:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_COMMA;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_KW:
                        state->char_buffer[state->chars_in_buffer++] = current_byte;
                        state->valid_keywords_n = 0;
                        for(i=0; i<state->keymaps->n_keywords; i++){
                            if(state->keymaps->keywords[i][0] == current_byte){
                                state->valid_keywords[i] = 1;
                            } else {
                                state->valid_keywords[i] = 0;
                            }
                        }
                        current->token_type = CHJSON_TOKEN_JSON_KEYWORD;
                        state->status = CHJSON_TOKENIZER_STATUS_KEYWORD;
                        break;
                    case JSON_CHAR_ID:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        current->char_buffer[0] = current_byte;
                        current->char_buffer_size = 1;
                        current->token_type = CHJSON_TOKEN_JSON_IDENTIFIER;
                        state->status = CHJSON_TOKENIZER_STATUS_IDENTIFIER;
                        break;
                    case JSON_CHAR_BO:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_BRACKET_OPEN;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_BC:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_BRACKET_CLOSE;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_CBO:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_CBC:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_COL:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_JSON_COLON;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case JSON_CHAR_DOL:
                        CHJSON_Token_Reset(current);
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        current->token_type = CHJSON_TOKEN_JSON_EXTENSION;
                        state->status = CHJSON_TOKENIZER_STATUS_EXTENSION_INITIAL;
                        break;

                    case JSON_CHAR_SYM:
                        switch(current_byte){
                        case '@': {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_OVERRIDE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        case '&': {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_MERGE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        case '^': {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_INSERT;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        case '!': {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_DELETE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        case '~': {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_REVERSE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        default:
                            break;
                        }
                        break;
                    case JSON_CHAR_PO:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_PAREN_OPEN;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_PO_TXT:
                        CHJSON_Token_Reset(current);
                        state->status = CHJSON_TOKENIZER_STATUS_PAREN_OPEN;
                        /*current->n_bytes = state->total_byte_count - current->offset;*/
                        goto CHJSON_END_OF_STATE_LABEL;
                    case JSON_CHAR_PC:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_PAREN_CLOSE;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_EO:
                        state->status = CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_OPEN;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case CTBL_CHAR_EC:
                        if(state->syntax_state_stack[state->syntax_space_stack_pointer-1].space == CHJSON_SPACE_CTBL_ELEMENT_TAG){
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_CTBL_ELEMENT_CLOSE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                            break;
                        } else {
                            state->status = CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_CLOSE;
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    case CTBL_CHAR_ID:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        current->char_buffer[0] = current_byte;
                        current->char_buffer_size = 1;
                        current->token_type = CHJSON_TOKEN_CTBL_IDENTIFIER;
                        state->status = CHJSON_TOKENIZER_STATUS_CTBL_IDENTIFIER;
                        break;
                    case CTBL_CHAR_LT:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_LT;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_GT:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_GT;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_COL:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_COLON;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_TILDE:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_REVERSE;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_QM:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_QM;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_EXCL:
                        CHJSON_Token_Reset(current);
                        current->token_type = CHJSON_TOKEN_CTBL_EXCLUDE;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                        break;
                    case CTBL_CHAR_NUM:
                        CHJSON_Token_Reset_With_Buffer(state, current);
                        current->char_buffer[0] = current_byte;
                        current->char_buffer_size = 1;
                        current->token_type = CHJSON_TOKEN_CTBL_NUMBER;
                        current->number_flags = CHJSON_NUMBER_FLAGS_INTEGER;
                        if(current_byte == '-'){
                            state->status = CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER_SIGN;
                        } else {
                            state->status = CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER;
                        }
                        goto CHJSON_END_OF_STATE_LABEL;
                    case CTBL_CHAR_BAR:
                        if(state->syntax_state_stack[state->syntax_space_stack_pointer-1].space == CHJSON_SPACE_CTBL_SCOPE){
                            if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                                /* FOR STOP CONDITION */
                                if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                                    state->ctbl_element_already_processed = 0;
                                    state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                                    state->requires_results_buffer_flushing = 1;
                                    state->break_condition_encountered = 1;
                                    state->input_buffer_start--;
                                    state->total_byte_count--;
                                    CHJSON_Token_Reset(current);
                                    current->token_type = CHJSON_TOKEN_BREAK;
                                    current->offset = state->total_byte_count;
                                    current->n_bytes = 0;
                                    current = &(state->tokens[++state->n_tokens]);
                                    goto CHJSON_END_OF_STATE_LABEL;
                                }
                            }
                            state->status = CHJSON_TOKENIZER_STATUS_SCOPE_BAR;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } else {
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_CTBL_BAR;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                            break;
                        }
                    default:
                        break;
                    }
                    break;
                default:
                    break;
                }

            } break;

            case CHJSON_TOKENIZER_STATUS_SINGLELINE_COMMENT: {
                switch(current_byte){
                case 0x0A: case 0x0D:
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    goto CHJSON_END_OF_STATE_LABEL;
                default:
                    goto CHJSON_END_OF_STATE_LABEL;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_MULTILINE_COMMENT: {
                switch(state->chars_in_buffer){
                case 0:
                    switch(current_byte){
                    case '*':
                        state->char_buffer[0] = '*';
                        state->chars_in_buffer = 1;
                        goto CHJSON_END_OF_STATE_LABEL;
                    default:
                        state->chars_in_buffer = 0;
                        goto CHJSON_END_OF_STATE_LABEL;
                    }
                case 1:
                    switch(current_byte){
                    case '/':
                        state->chars_in_buffer = 0;
                        state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case '*':
                        goto CHJSON_END_OF_STATE_LABEL;
                    default:
                        state->chars_in_buffer = 0;
                        goto CHJSON_END_OF_STATE_LABEL;
                    }
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_KEYWORD: {
                const int keyword_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
                    /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  0, /*2*/  0, /*3*/  0, /*4*/  0,
                    /*5*/  0, /*6*/  0, /*7*/  0, /*8*/  0, /*9*/  0, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
                    /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
                    /*I*/  9, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  9, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
                    /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
                    /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  9, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  9, /*f*/  9,
                    /*g*/  0, /*h*/  0, /*i*/  9, /*j*/  0, /*k*/  0, /*l*/  9, /*m*/  0, /*n*/  9, /*o*/  0, /*p*/  0,
                    /*q*/  0, /*r*/  9, /*s*/  9, /*t*/  9, /*u*/  9, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
                    /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
                };

                unsigned char keyword_character_type;
                if(current_byte < '!' || current_byte > 127){
                    keyword_character_type = JSON_CHAR_INVALID;
                } else {
                    keyword_character_type = keyword_character_types_table[(current_byte & 0x7F) - 33];
                }

                int valid_keywords = 0;
                int complete_keyword = 0;
                int complete_keyword_index = 0;
                if(keyword_character_type == JSON_CHAR_KW){
                    state->char_buffer[state->chars_in_buffer++] = current_byte;
                    for(i=0; i<state->keymaps->n_keywords; i++){
                        if(state->valid_keywords[i] != 0){
                            if(state->keymaps->keywords[i][state->chars_in_buffer-1] == current_byte){
                                valid_keywords++;
                                if(state->keymaps->keyword_sizes[i] == state->chars_in_buffer){
                                    complete_keyword = 1;
                                    complete_keyword_index = i;
                                }
                            } else {
                                state->valid_keywords[i] = 0;
                            }
                        }
                    }
                }
                if(valid_keywords == 0) {
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER;
                    current->expected = syntax_state->expects;
                    current->invalid_offset = state->total_byte_count - 1;
                    current->n_bytes = state->total_byte_count - current->offset;
                    state->chars_in_buffer = 0;

                    state->input_buffer_start--;
                    state->total_byte_count--;

                    current = &(state->tokens[++state->n_tokens]);

                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else if(complete_keyword != 0){
                    switch(state->keymaps->keyword_types[complete_keyword_index]){
                        case CHJSON_TOKENIZER_KEYWORD_TYPE_NAN:{/* NaN */
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_NUMBER;
                            current->number_flags = CHJSON_NUMBER_FLAGS_NAN;
                        } break;
                        case CHJSON_TOKENIZER_KEYWORD_TYPE_INF:{/* Inf */
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_NUMBER;
                            current->number_flags = CHJSON_NUMBER_FLAGS_INF;
                        } break;
                        case CHJSON_TOKENIZER_KEYWORD_TYPE_TRUE: {/* true */
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_BOOLEAN;
                            current->boolean_value = 1;
                        } break;
                        case CHJSON_TOKENIZER_KEYWORD_TYPE_FALSE: {/* false */
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_BOOLEAN;
                            current->boolean_value = 0;
                        } break;
                        case CHJSON_TOKENIZER_KEYWORD_TYPE_NULL: {/* null */
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_JSON_NULL;
                        } break;
                        default:
                            break;
                    }
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    state->chars_in_buffer = 0;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                }

            } break;

            case CHJSON_TOKENIZER_STATUS_IDENTIFIER: {
                const int identifier_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
                    /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/ 14, /*1*/ 14, /*2*/ 14, /*3*/ 14, /*4*/ 14,
                    /*5*/ 14, /*6*/ 14, /*7*/ 14, /*8*/ 14, /*9*/ 14, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
                    /*?*/  0, /*@*/  0, /*A*/ 14, /*B*/ 14, /*C*/ 14, /*D*/ 14, /*E*/ 14, /*F*/ 14, /*G*/ 14, /*H*/ 14,
                    /*I*/ 14, /*J*/ 14, /*K*/ 14, /*L*/ 14, /*M*/ 14, /*N*/ 14, /*O*/ 14, /*P*/ 14, /*Q*/ 14, /*R*/ 14,
                    /*S*/ 14, /*T*/ 14, /*U*/ 14, /*V*/ 14, /*W*/ 14, /*X*/ 14, /*Y*/ 14, /*Z*/ 14, /*[*/  0, /*\*/  0,
                    /*]*/  0, /*^*/  0, /*_*/ 14, /*`*/  0, /*a*/ 14, /*b*/ 14, /*c*/ 14, /*d*/ 14, /*e*/ 14, /*f*/ 14,
                    /*g*/ 14, /*h*/ 14, /*i*/ 14, /*j*/ 14, /*k*/ 14, /*l*/ 14, /*m*/ 14, /*n*/ 14, /*o*/ 14, /*p*/ 14,
                    /*q*/ 14, /*r*/ 14, /*s*/ 14, /*t*/ 14, /*u*/ 14, /*v*/ 14, /*w*/ 14, /*x*/ 14, /*y*/ 14, /*z*/ 14,
                    /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
                };

                unsigned char identifier_character_type;
                if(current_byte < '!' || current_byte > 127){
                    identifier_character_type = JSON_CHAR_INVALID;
                } else {
                    identifier_character_type = identifier_character_types_table[(current_byte & 0x7F) - 33];
                }
                if(identifier_character_type == JSON_CHAR_INVALID){
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else {
                    if(current->char_buffer_size >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_CTBL_IDENTIFIER: {
                const int identifier_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
                    /*+*/  0, /*,*/  0, /*-*/ 14, /*.*/ 14, /*/*/ 14, /*0*/ 14, /*1*/ 14, /*2*/ 14, /*3*/ 14, /*4*/ 14,
                    /*5*/ 14, /*6*/ 14, /*7*/ 14, /*8*/ 14, /*9*/ 14, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
                    /*?*/  0, /*@*/  0, /*A*/ 14, /*B*/ 14, /*C*/ 14, /*D*/ 14, /*E*/ 14, /*F*/ 14, /*G*/ 14, /*H*/ 14,
                    /*I*/ 14, /*J*/ 14, /*K*/ 14, /*L*/ 14, /*M*/ 14, /*N*/ 14, /*O*/ 14, /*P*/ 14, /*Q*/ 14, /*R*/ 14,
                    /*S*/ 14, /*T*/ 14, /*U*/ 14, /*V*/ 14, /*W*/ 14, /*X*/ 14, /*Y*/ 14, /*Z*/ 14, /*[*/  0, /*\*/  0,
                    /*]*/  0, /*^*/  0, /*_*/ 14, /*`*/  0, /*a*/ 14, /*b*/ 14, /*c*/ 14, /*d*/ 14, /*e*/ 14, /*f*/ 14,
                    /*g*/ 14, /*h*/ 14, /*i*/ 14, /*j*/ 14, /*k*/ 14, /*l*/ 14, /*m*/ 14, /*n*/ 14, /*o*/ 14, /*p*/ 14,
                    /*q*/ 14, /*r*/ 14, /*s*/ 14, /*t*/ 14, /*u*/ 14, /*v*/ 14, /*w*/ 14, /*x*/ 14, /*y*/ 14, /*z*/ 14,
                    /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
                };

                unsigned char identifier_character_type;
                if(current_byte < '!' || current_byte > 127){
                    identifier_character_type = JSON_CHAR_INVALID;
                } else {
                    identifier_character_type = identifier_character_types_table[(current_byte & 0x7F) - 33];
                }
                if(identifier_character_type == JSON_CHAR_INVALID){
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else {
                    if(current->char_buffer_size >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_RECOVER:
                CHJSON_Token_Reset_With_Buffer(state, current);
                current->token_type = CHJSON_TOKEN_INVALID;
                current->error_code = CHJSON_ERROR_TOKEN_ANY_INVALID_STRING;
                current->offset = state->total_byte_count - 1;
                current->invalid_offset = state->total_byte_count - 1;
                state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
            /* no break here on purpose */
            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING: {
                switch(state->chars_in_buffer){
                case 0:
                    switch(current_byte){
                    case '\\':
                        state->char_buffer[0] = '\\';
                        state->chars_in_buffer = 1;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case '\'':
                        if(state->string_status_return == CHJSON_TOKENIZER_STATUS_IDLE){
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                            state->status = state->string_status_return;
                            break;
                        } else {
                            state->status = state->string_status_return;
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    default:
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = current_byte;
                        goto CHJSON_END_OF_STATE_LABEL;
                    } break;
                case 1:
                    switch(current_byte){
                    case 'u':
                        state->chars_in_buffer = 0;
                        state->string_codeunit_part_buffer_len = 0;
                        state->string_codeunit_buffer_len = 0;
                        state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_UTF;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'b':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\b';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'f':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\f';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'n':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\n';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'r':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\r';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 't':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\t';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case '\\': case '\'': case '/':
                    default:
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = current_byte;
                        goto CHJSON_END_OF_STATE_LABEL;
                    } break;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_UTF: {
                int finish_up = 0; /* string_codepoint_double */
                if(state->string_codeunit_part_buffer_len < 4 ){
                    if(current_byte >= '0' && current_byte <='9'){
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - '0';
                    } else if(current_byte >= 'a' && current_byte <='f') {
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - 'a' + 0xa;
                    } else if(current_byte >= 'A' && current_byte <='F') {
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - 'A' + 0xa;
                    } else {
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_ANY_INVALID_STRING;

                        current->n_bytes = state->total_byte_count - 1 - current->offset;

                        current->invalid_offset = state->total_byte_count-1;
                        current = &(state->tokens[++state->n_tokens]);

                        state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_RECOVER;
                        state->input_buffer_start--;
                        state->total_byte_count--;
                        state->chars_in_buffer = 0;
                    }
                } else {
                    switch(state->chars_in_buffer){
                    case 0:
                        switch(current_byte){
                        case '\\':
                            state->char_buffer[0] = '\\';
                            state->chars_in_buffer = 1;
                            goto CHJSON_END_OF_STATE_LABEL;
                        default:
                            state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            finish_up = 1;
                        } break;
                    case 1:
                        switch(current_byte){
                        case 'u':
                            state->char_buffer[1] = 'u';
                            state->chars_in_buffer = 0;
                            state->string_codeunit_part_buffer_len = 0;
                            goto CHJSON_END_OF_STATE_LABEL;
                        default:
                            state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            finish_up = 1;
                        } break;
                    default:
                        break;
                    }
                }
                if(state->string_codeunit_part_buffer_len == 4){
                    state->string_codeunit_buffer[state->string_codeunit_buffer_len++] = (
                        ((unsigned long long)(state->string_codeunit_part_buffer[0]) << 12) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[1]) << 8) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[2]) << 4) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[3]))
                    );
                    state->chars_in_buffer = 0;
                    if(state->string_codeunit_buffer_len == 2 || (state->string_codeunit_buffer_len == 1 && (state->string_codeunit_buffer[0] < 0xD800 || state->string_codeunit_buffer[0] >= 0xE000))){
                        finish_up = 1;
                        state->string_codeunit_part_buffer_len = 0;
                    }
                }
                if(finish_up){
                    CHJSON_Tokenizer_UTF16_Transcode(state, current, state->string_codeunit_buffer, state->string_codeunit_buffer_len);
                    state->string_codeunit_buffer_len = 0;
                    state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_RECOVER:
                CHJSON_Token_Reset_With_Buffer(state, current);
                current->token_type = CHJSON_TOKEN_INVALID;
                current->error_code = CHJSON_ERROR_TOKEN_ANY_INVALID_STRING;
                current->offset = state->total_byte_count - 1;
                current->invalid_offset = state->total_byte_count - 1;
                state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
            /* no break here on purpose */
            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING: {
                switch(state->chars_in_buffer){
                case 0:
                    switch(current_byte){
                    case '\\':
                        state->char_buffer[0] = '\\';
                        state->chars_in_buffer = 1;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case '"':
                        if(state->string_status_return == CHJSON_TOKENIZER_STATUS_IDLE){
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                            state->status = state->string_status_return;
                            break;
                        } else {
                            state->status = state->string_status_return;
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    default:
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = current_byte;
                        goto CHJSON_END_OF_STATE_LABEL;
                    } break;
                case 1:
                    switch(current_byte){
                    case 'u':
                        state->chars_in_buffer = 0;
                        state->string_codeunit_part_buffer_len = 0;
                        state->string_codeunit_buffer_len = 0;
                        state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_UTF;
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'b':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\b';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'f':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\f';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'n':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\n';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 'r':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\r';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case 't':
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = '\t';
                        goto CHJSON_END_OF_STATE_LABEL;
                    case '\\': case '"': case '/':
                    default:
                        state->chars_in_buffer = 0;
                        if(current->char_buffer_size >= current->char_buffer_max_size){
                            CHJSON_Token_Expand_Buffer(state, current, 1);
                        }
                        current->char_buffer[current->char_buffer_size++] = current_byte;
                        goto CHJSON_END_OF_STATE_LABEL;
                    } break;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_UTF: {
                int finish_up = 0; /* string_codepoint_double */
                if(state->string_codeunit_part_buffer_len < 4 ){
                    if(current_byte >= '0' && current_byte <='9'){
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - '0';
                    } else if(current_byte >= 'a' && current_byte <='f') {
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - 'a' + 0xa;
                    } else if(current_byte >= 'A' && current_byte <='F') {
                        state->string_codeunit_part_buffer[state->string_codeunit_part_buffer_len++] = current_byte - 'A' + 0xa;
                    } else {
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_ANY_INVALID_STRING;

                        current->n_bytes = state->total_byte_count - 1 - current->offset;

                        current->invalid_offset = state->total_byte_count-1;
                        current = &(state->tokens[++state->n_tokens]);

                        state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_RECOVER;
                        state->input_buffer_start--;
                        state->total_byte_count--;
                        state->chars_in_buffer = 0;
                    }
                } else {
                    switch(state->chars_in_buffer){
                    case 0:
                        switch(current_byte){
                        case '\\':
                            state->char_buffer[0] = '\\';
                            state->chars_in_buffer = 1;
                            goto CHJSON_END_OF_STATE_LABEL;
                        default:
                            state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            finish_up = 1;
                        } break;
                    case 1:
                        switch(current_byte){
                        case 'u':
                            state->char_buffer[1] = 'u';
                            state->chars_in_buffer = 0;
                            state->string_codeunit_part_buffer_len = 0;
                            goto CHJSON_END_OF_STATE_LABEL;
                        default:
                            state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            finish_up = 1;
                        } break;
                    default:
                        break;
                    }
                }
                if(state->string_codeunit_part_buffer_len == 4){
                    state->string_codeunit_buffer[state->string_codeunit_buffer_len++] = (
                        ((unsigned long long)(state->string_codeunit_part_buffer[0]) << 12) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[1]) << 8) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[2]) << 4) |
                        ((unsigned long long)(state->string_codeunit_part_buffer[3]))
                    );
                    state->chars_in_buffer = 0;
                    if(state->string_codeunit_buffer_len == 2 || (state->string_codeunit_buffer_len == 1 && (state->string_codeunit_buffer[0] < 0xD800 || state->string_codeunit_buffer[0] >= 0xE000))){
                        finish_up = 1;
                        state->string_codeunit_part_buffer_len = 0;
                    }
                }
                if(finish_up){
                    CHJSON_Tokenizer_UTF16_Transcode(state, current, state->string_codeunit_buffer, state->string_codeunit_buffer_len);
                    state->string_codeunit_buffer_len = 0;
                    state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_NUMBER: {
                int * number_character_types_table;
                switch(state->number_tokenizing_state){
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_FIRST_ZERO: {
                        number_character_types_table = state->keymaps->number_character_types_table_NUM_AFTER_FIRST_ZERO;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_SIGN: {
                        number_character_types_table = state->keymaps->number_character_types_table_NUM_AFTER_SIGN;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_INT: {
                        number_character_types_table = state->keymaps->number_character_types_table_NUM_AFTER_INT;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_DP: {
                        number_character_types_table = state->keymaps->number_character_types_table_NUM_AFTER_DP;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_DP_NUM: {
                        number_character_types_table = state->keymaps->number_character_types_table_NUM_AFTER_DP_NUM;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN: {
                        number_character_types_table = state->keymaps->number_character_types_table_E_BEFORE_SIGN;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_E_AFTER_SIGN: {
                        number_character_types_table = state->keymaps->number_character_types_table_E_AFTER_SIGN;
                    } break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_X: {
                        number_character_types_table = state->keymaps->number_character_types_table_AFTER_X;
                    } break;
                    default:
                        number_character_types_table = NULL; /* should NEVER happen */
                        break;
                }
                unsigned char number_character_type;
                if(current_byte < '!' || current_byte > 127){
                    number_character_type = JSON_CHAR_INVALID;
                } else {
                    number_character_type = number_character_types_table[(current_byte & 0x7F) - 33];
                }

                if(number_character_type == JSON_CHAR_INVALID){
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    current->n_bytes = state->total_byte_count - current->offset - 1;
                    advance_token = 1;
                } else {
                    if(current->char_buffer_size >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;

                    switch(state->number_tokenizing_state){
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_FIRST_ZERO:
                        switch(current_byte){
                        case '.':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_DECIMAL;
                            if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){
                                state->number_expects_character = 1;
                            } else {
                                state->number_expects_character = 0;
                            }
                            break;
                        case 'x': case 'X':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_X;
                            current->number_flags = CHJSON_NUMBER_FLAGS_HEX;
                            state->number_expects_character = 1;
                            break;
                        default:
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_INT;
                            state->number_expects_character = 0;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_SIGN:
                        switch(current_byte){
                        case '.':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_DECIMAL;
                            if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){
                                state->number_expects_character = 1;
                            } else {
                                state->number_expects_character = 0;
                            }
                            break;
                        case '0':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_FIRST_ZERO;
                            state->number_expects_character = 0;
                            break;
                        default:
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_INT;
                            state->number_expects_character = 0;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_INT:
                        switch(current_byte){
                        case '.':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_DECIMAL;
                            if(state->tokenizing_mode == CHJSON_TOKENIZING_MODE_JSON_STRICT){
                                state->number_expects_character = 1;
                            } else {
                                state->number_expects_character = 0;
                            }
                            break;
                        case 'e': case 'E':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN;
                            state->number_expects_character = 1;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_SCIENTIFIC;
                            break;
                        default:
                            state->number_expects_character = 0;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_DP:
                        switch(current_byte){
                        case 'e': case 'E':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN;
                            state->number_expects_character = 1;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_SCIENTIFIC;
                            break;
                        case '0':
                            state->number_expects_character = 0;
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP_NUM;
                            break;
                        default:
                            current->number_flags &= ~(CHJSON_NUMBER_FLAGS_INTEGER);
                            state->number_expects_character = 0;
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_AFTER_DP_NUM;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_DP_NUM:
                        switch(current_byte){
                        case 'e': case 'E':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN;
                            state->number_expects_character = 1;
                            current->number_flags |= CHJSON_NUMBER_FLAGS_SCIENTIFIC;
                            break;
                        case '0':
                            state->number_expects_character = 0;
                            break;
                        default:
                            current->number_flags &= ~(CHJSON_NUMBER_FLAGS_INTEGER);
                            state->number_expects_character = 0;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_E_BEFORE_SIGN:
                        switch(current_byte){
                        case '+': case '-':
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_E_AFTER_SIGN;
                            state->number_expects_character = 1;
                            break;
                        default:
                            state->number_tokenizing_state = JSON_NUMBER_EXPECTS_NUM_E_AFTER_SIGN;
                            state->number_expects_character = 0;
                            break;
                        }
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_E_AFTER_SIGN:
                        state->number_expects_character = 0;
                        break;
                    case JSON_NUMBER_EXPECTS_NUM_AFTER_X:
                        state->number_expects_character = 0;
                        break;

                    default:
                        break;
                    }
                }

                if(advance_token){
                    if(state->number_expects_character == 0){
                        state->input_buffer_start--;
                        state->total_byte_count--;
                        current->n_bytes = state->total_byte_count - current->offset;
                    } else {
                        state->input_buffer_start--;
                        state->total_byte_count--;
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER;
                        current->invalid_offset = current->offset + current->n_bytes;
                        state->chars_in_buffer = 0;
                        current = &(state->tokens[++state->n_tokens]);
                        advance_token = 0;
                    }
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER_SIGN: {
                const int integer_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
                    /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  0, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
                    /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
                    /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
                    /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
                    /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
                    /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
                    /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
                    /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
                    /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
                };

                unsigned char identifier_character_type;
                if(current_byte < '!' || current_byte > 127){
                    identifier_character_type = JSON_CHAR_INVALID;
                } else {
                    identifier_character_type = integer_character_types_table[(current_byte & 0x7F) - 33];
                }
                if(identifier_character_type == JSON_CHAR_INVALID){
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER;
                    current->invalid_offset = current->offset + current->n_bytes;
                    state->chars_in_buffer = 0;
                    current = &(state->tokens[++state->n_tokens]);
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else {
                    if(current->char_buffer_size >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;
                    state->status = CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER: {
                const int integer_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  0, /*"*/  0, /*#*/  0, /*$*/  0, /*%*/  0, /*&*/  0, /*'*/  0, /*(*/  0, /*)*/  0, /***/  0,
                    /*+*/  0, /*,*/  0, /*-*/  0, /*.*/  0, /*/*/  0, /*0*/  6, /*1*/  6, /*2*/  6, /*3*/  6, /*4*/  6,
                    /*5*/  6, /*6*/  6, /*7*/  6, /*8*/  6, /*9*/  6, /*:*/  0, /*;*/  0, /*<*/  0, /*=*/  0, /*>*/  0,
                    /*?*/  0, /*@*/  0, /*A*/  0, /*B*/  0, /*C*/  0, /*D*/  0, /*E*/  0, /*F*/  0, /*G*/  0, /*H*/  0,
                    /*I*/  0, /*J*/  0, /*K*/  0, /*L*/  0, /*M*/  0, /*N*/  0, /*O*/  0, /*P*/  0, /*Q*/  0, /*R*/  0,
                    /*S*/  0, /*T*/  0, /*U*/  0, /*V*/  0, /*W*/  0, /*X*/  0, /*Y*/  0, /*Z*/  0, /*[*/  0, /*\*/  0,
                    /*]*/  0, /*^*/  0, /*_*/  0, /*`*/  0, /*a*/  0, /*b*/  0, /*c*/  0, /*d*/  0, /*e*/  0, /*f*/  0,
                    /*g*/  0, /*h*/  0, /*i*/  0, /*j*/  0, /*k*/  0, /*l*/  0, /*m*/  0, /*n*/  0, /*o*/  0, /*p*/  0,
                    /*q*/  0, /*r*/  0, /*s*/  0, /*t*/  0, /*u*/  0, /*v*/  0, /*w*/  0, /*x*/  0, /*y*/  0, /*z*/  0,
                    /*{*/  0, /*|*/  0, /*}*/  0, /*~*/  0, /*DEL*/ 0
                };

                unsigned char identifier_character_type;
                if(current_byte < '!' || current_byte > 127){
                    identifier_character_type = JSON_CHAR_INVALID;
                } else {
                    identifier_character_type = integer_character_types_table[(current_byte & 0x7F) - 33];
                }
                if(identifier_character_type == JSON_CHAR_INVALID){
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else {
                    if(current->char_buffer_size >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_EXTENSION_INITIAL: {
                if(current_byte == '{'){
                    state->status = CHJSON_TOKENIZER_STATUS_EXTENSION_CONTENT;
                } else {
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE;
                    current->invalid_offset = state->total_byte_count - 1;
                    current->n_bytes = state->total_byte_count - 1 - current->offset;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    current = &(state->tokens[++state->n_tokens]);
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_EXTENSION_CONTENT: {
                const int extension_character_types_table[] = { /* (byte & 0x7F) - 33
                     0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM   2: JSON_CHAR_DQ    3: JSON_CHAR_SQ
                     4: JSON_CHAR_PO        5: JSON_CHAR_PC    6: JSON_CHAR_NUM   7: JSON_CHAR_COMMA
                     8: JSON_CHAR_COL       9: JSON_CHAR_KW   10: JSON_CHAR_BO   11: JSON_CHAR_BC
                    12: JSON_CHAR_CBO      13: JSON_CHAR_CBC  14: JSON_CHAR_ID */
                    /*!*/  1, /*"*/  0, /*#*/  1, /*$*/  0, /*%*/  1, /*&*/  1, /*'*/  0, /*(*/  1, /*)*/  1, /***/  1,
                    /*+*/  1, /*,*/  7, /*-*/ 14, /*.*/  1, /*/*/  1, /*0*/ 14, /*1*/ 14, /*2*/ 14, /*3*/ 14, /*4*/ 14,
                    /*5*/ 14, /*6*/ 14, /*7*/ 14, /*8*/ 14, /*9*/ 14, /*:*/  1, /*;*/  1, /*<*/  1, /*=*/  1, /*>*/  1,
                    /*?*/  1, /*@*/  1, /*A*/ 14, /*B*/ 14, /*C*/ 14, /*D*/ 14, /*E*/ 14, /*F*/ 14, /*G*/ 14, /*H*/ 14,
                    /*I*/ 14, /*J*/ 14, /*K*/ 14, /*L*/ 14, /*M*/ 14, /*N*/ 14, /*O*/ 14, /*P*/ 14, /*Q*/ 14, /*R*/ 14,
                    /*S*/ 14, /*T*/ 14, /*U*/ 14, /*V*/ 14, /*W*/ 14, /*X*/ 14, /*Y*/ 14, /*Z*/ 14, /*[*/  1, /*\*/  0,
                    /*]*/  1, /*^*/  1, /*_*/ 14, /*`*/  1, /*a*/ 14, /*b*/ 14, /*c*/ 14, /*d*/ 14, /*e*/ 14, /*f*/ 14,
                    /*g*/ 14, /*h*/ 14, /*i*/ 14, /*j*/ 14, /*k*/ 14, /*l*/ 14, /*m*/ 14, /*n*/ 14, /*o*/ 14, /*p*/ 14,
                    /*q*/ 14, /*r*/ 14, /*s*/ 14, /*t*/ 14, /*u*/ 14, /*v*/ 14, /*w*/ 14, /*x*/ 14, /*y*/ 14, /*z*/ 14,
                    /*{*/  0, /*|*/  1, /*}*/ 13, /*~*/  1, /*DEL*/ 0
                };

                unsigned char identifier_character_type;
                if(current_byte < '!' || current_byte > 127){
                    identifier_character_type = JSON_CHAR_INVALID;
                } else {
                    identifier_character_type = extension_character_types_table[(current_byte & 0x7F) - 33];
                }

                switch(identifier_character_type){
                case JSON_CHAR_INVALID:
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE;
                    current->invalid_offset = state->total_byte_count - 1;
                    current->char_buffer_size = 0;
                    state->status = CHJSON_TOKENIZER_STATUS_EXTENSION_INVALID;
                    break;
                case JSON_CHAR_CBC:
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                default:
                    if(current->char_buffer_size + 1 >= current->char_buffer_max_size){
                        CHJSON_Token_Expand_Buffer(state, current, 1);
                    }
                    current->char_buffer[current->char_buffer_size++] = current_byte;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_EXTENSION_INVALID: {
                if(current_byte == '}'){
                    current->n_bytes = state->total_byte_count - 1 - current->offset;
                    current = &(state->tokens[++state->n_tokens]);
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                }
            } break;

            /* -------------------- CTBL ----------------------- */

            case CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_OPEN: {
                switch(current_byte){
                case '[':
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                        /* FOR STOP CONDITION */
                        if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                            state->ctbl_element_already_processed = 0;
                            state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                            state->requires_results_buffer_flushing = 1;
                            state->break_condition_encountered = 1;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_BREAK;
                            current->offset = state->total_byte_count - 1; /* break on previous character */
                            current->n_bytes = 0;
                            current = &(state->tokens[++state->n_tokens]);
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    if(state->ctbl_allow_only_elements==1 || (state->ctbl_allow_only_elements==2 && state->syntax_space_stack_pointer==1)){
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_CTBL_ELEMENT_DEFINITION_NOT_ALLOWED;
                        current->n_bytes = state->total_byte_count - current->offset;
                        current->invalid_offset = current->offset;
                        current = &(state->tokens[++state->n_tokens]);
                        state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                        goto CHJSON_END_OF_STATE_LABEL;
                    }
                    current->token_type = CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                default:
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                        /* FOR STOP CONDITION */
                        if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                            state->ctbl_element_already_processed = 0;
                            state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                            state->requires_results_buffer_flushing = 1;
                            state->break_condition_encountered = 1;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_BREAK;
                            current->offset = state->total_byte_count - 1; /* break on previous character */
                            current->n_bytes = 0;
                            current = &(state->tokens[++state->n_tokens]);
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->token_type = CHJSON_TOKEN_CTBL_ELEMENT_OPEN;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_CLOSE: {
                switch(current_byte){
                case ']':
                    current->token_type = CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                default:
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE;
                    current->invalid_offset = state->total_byte_count - 1;
                    current->n_bytes = state->total_byte_count - 1 - current->offset;
                    current = &(state->tokens[++state->n_tokens]);
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_PAREN_OPEN: {
                switch(current_byte){
                case '~':
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                        /* FOR STOP CONDITION */
                        if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                            state->ctbl_element_already_processed = 0;
                            state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                            state->requires_results_buffer_flushing = 1;
                            state->break_condition_encountered = 1;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_BREAK;
                            current->n_bytes = 0;
                            current = &(state->tokens[++state->n_tokens]);
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    current->token_type = CHJSON_TOKEN_CTBL_TEXT_OPEN;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->ctbl_text_in_space = 0;
                    state->ctbl_text_just_entered = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START;
                    state->string_status_return = CHJSON_TOKENIZER_STATUS_TEXT_WORD;
                    break;
                case '|':
                    if(state->break_condition == CHJSON_BREAK_CONDITION_CTBL_ELEMENT){
                        /* FOR STOP CONDITION */
                        if(state->ctbl_element_already_processed != 0 && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0){
                            state->ctbl_element_already_processed = 0;
                            state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects = DEGENERATE_EXPECTATION_AFTER_ELEMENT_BREAK(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects);
                            state->requires_results_buffer_flushing = 1;
                            state->break_condition_encountered = 1;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_BREAK;
                            current->n_bytes = 0;
                            current = &(state->tokens[++state->n_tokens]);
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    if(state->ctbl_allow_only_elements==1 || (state->ctbl_allow_only_elements==2 && state->syntax_space_stack_pointer==1)){
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_CTBL_SCOPE_NOT_ALLOWED;
                        current->n_bytes = state->total_byte_count - current->offset;
                        current->invalid_offset = current->offset;
                        current = &(state->tokens[++state->n_tokens]);
                        state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                        goto CHJSON_END_OF_STATE_LABEL;
                    }
                    current->token_type = CHJSON_TOKEN_CTBL_SCOPE_OPEN;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    break;
                default:
                    switch(state->syntax_state_stack[state->syntax_space_stack_pointer-1].expects){
                        case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN:
                        case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                        case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                        case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                        case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                        case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                        case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                        case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            current->token_type = CHJSON_TOKEN_CTBL_PAREN_OPEN;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                            state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                        break;
                        default:
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            current->token_type = CHJSON_TOKEN_INVALID;
                            current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START;
                            current->n_bytes = state->total_byte_count - current->offset;
                            current->invalid_offset = current->offset;
                            current = &(state->tokens[++state->n_tokens]);
                            state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                            goto CHJSON_END_OF_STATE_LABEL;
                    }
                    break;
                }
            } break;
            case CHJSON_TOKENIZER_STATUS_SCOPE_BAR:{
                if(current_byte == ')'){
                    current->token_type = CHJSON_TOKEN_CTBL_SCOPE_CLOSE;
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                } else {
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->token_type = CHJSON_TOKEN_INVALID;
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE;
                    current->n_bytes = state->total_byte_count - current->offset;
                    current->invalid_offset = current->offset;
                    current = &(state->tokens[++state->n_tokens]);
                    state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                    goto CHJSON_END_OF_STATE_LABEL;
                }
            } break;

            /* ------------------- CTBL TEXT -------------------- */

            case CHJSON_TOKENIZER_STATUS_TEXT_WHITESPACE:{
                state->ctbl_text_in_space = 0;
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START;
                CHJSON_Token_Reset(current);
                current->token_type = CHJSON_TOKEN_CTBL_TEXT_SPACE;
                current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer - 1;
                state->input_buffer_start--;
                state->total_byte_count--;
                advance_token = 1;
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START:{
                state->ctbl_text_ws = 1;
                state->ctbl_text_we = 1;
            } /* no break on purpose */
            case CHJSON_TOKENIZER_STATUS_TEXT_IDLE: {
                int text_character_status;
                /*int ignore_invalid_chars = 0;*/
                CHJSON_HANDLE_TEXT_WHITESPACE(state, current_byte, text_character_status, EXIT_LABEL_TEXT_IDLE)
                switch(text_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE:
                    state->ctbl_text_just_entered = 0;
                    if(state->ctbl_text_emit_spaces != 0 && state->ctbl_text_in_space != 0){
                        if(current_byte == '~'){
                            state->ctbl_text_in_word_part = 0;
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE;
                            CHJSON_Token_Reset(current);
                            current->token_type = CHJSON_TOKEN_CTBL_TEXT_SPACE;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } else {
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WHITESPACE;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    switch(current_byte){
                        case '~': {
                            CHJSON_Token_Reset(current);
                            current->offset = state->total_byte_count-1;
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        case '\'': {
                            state->ctbl_text_in_word_part = 1;
                            CHJSON_Token_Reset_With_Buffer(state, current);
                            current->offset = state->total_byte_count-1;
                            state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                            current->token_type = CHJSON_TOKEN_CTBL_WORD_PART;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        case '"': {
                            state->ctbl_text_in_word_part = 1;
                            CHJSON_Token_Reset_With_Buffer(state, current);
                            current->offset = state->total_byte_count-1;
                            state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                            current->token_type = CHJSON_TOKEN_CTBL_WORD_PART;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        default: {
                            state->ctbl_text_in_word_part = 1;
                            current->token_type = CHJSON_TOKEN_CTBL_WORD_PART;
                            current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                            CHJSON_Token_Reset_With_Buffer(state, current);
                            if(current->char_buffer_size + state->chars_in_buffer + 1 >= current->char_buffer_max_size){
                                CHJSON_Token_Expand_Buffer(state, current, state->chars_in_buffer + 1);
                            }
                            for(i=0; i<state->chars_in_buffer; i++){
                                current->char_buffer[current->char_buffer_size++] = state->char_buffer[i];
                            }
                            current->char_buffer[current->char_buffer_size++] = current_byte;
                            state->chars_in_buffer = 0;
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                    }
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE:
                    state->ctbl_text_ws = 1;
                    state->ctbl_text_we = 1;
                    if(state->ctbl_text_in_space == 0 && state->ctbl_text_just_entered==0){
                        current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                        state->ctbl_text_in_space = 1;
                    }
                    state->chars_in_buffer = 0;
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE;
                    goto CHJSON_END_OF_STATE_LABEL;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    goto CHJSON_END_OF_STATE_LABEL;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_WORD: {
                int text_character_status;
                /*int ignore_invalid_chars = 0;*/
                CHJSON_HANDLE_TEXT_WHITESPACE(state, current_byte, text_character_status, EXIT_LABEL_TEXT_WORD)
                switch(text_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE:
                    switch(current_byte){
                        case '~': {
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        case '\'': {
                            state->status = CHJSON_TOKENIZER_STATUS_SQUOTED_STRING;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        case '"': {
                            state->status = CHJSON_TOKENIZER_STATUS_DQUOTED_STRING;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        default: {
                            if(current->char_buffer_size + state->chars_in_buffer + 1 >= current->char_buffer_max_size){
                                CHJSON_Token_Expand_Buffer(state, current, state->chars_in_buffer + 1);
                            }
                            for(i=0; i<state->chars_in_buffer; i++){
                                current->char_buffer[current->char_buffer_size++] = state->char_buffer[i];
                            }
                            current->char_buffer[current->char_buffer_size++] = current_byte;
                            state->chars_in_buffer = 0;
                            goto CHJSON_END_OF_STATE_LABEL;
                        }
                    }
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE:
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START;
                    state->ctbl_text_we = 1;
                    DECORATE_TEXT_TOKEN(state, current)
                    current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                    advance_token = 1;
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    goto CHJSON_END_OF_STATE_LABEL;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE_INIT: {
                CHJSON_Token_Reset(current);
                state->ctbl_text_in_space = 0;
                current->offset = state->total_byte_count-2;
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
            } /* no break on purpose */
            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE: {
                int text_character_status;
                /*int ignore_invalid_chars = 0;*/
                CHJSON_HANDLE_TEXT_WHITESPACE(state, current_byte, text_character_status, EXIT_LABEL_TIDLE)
                switch(text_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE:
                    switch(current_byte){
                        case ')': {
                            state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                            state->string_status_return = CHJSON_TOKENIZER_STATUS_IDLE;
                            current->token_type = CHJSON_TOKEN_CTBL_TEXT_CLOSE;
                            current->n_bytes = state->total_byte_count - current->offset;
                            advance_token = 1;
                        } break;
                        case '~': {
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE_TILDE;
                            goto CHJSON_END_OF_STATE_LABEL;
                        } break;
                        default: {
                            state->ctbl_text_we = 0;
                            DECORATE_TIDLE_TOKEN(state, current)
                            state->ctbl_text_ws = 0;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE;
                            current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                            advance_token = 1;
                        }
                    }
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE:
                    state->ctbl_text_we = 1;
                    DECORATE_TIDLE_TOKEN(state, current)
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START;
                    current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                    advance_token = 1;
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    goto CHJSON_END_OF_STATE_LABEL;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE_TILDE: {
                if(current_byte == ')'){
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE_INIT;
                    state->ctbl_text_we=1;
                    DECORATE_TIDLE_TOKEN(state, current)
                } else {
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE_INIT;
                    state->ctbl_text_we=0;
                    DECORATE_TIDLE_TOKEN(state, current)
                    state->ctbl_text_ws=0;
                }
                state->input_buffer_start--;
                state->total_byte_count--;
                current->n_bytes = state->total_byte_count - current->offset-1;
                advance_token = 1;
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE: {
                int text_character_status;
                /*int ignore_invalid_chars = 0;*/
                CHJSON_HANDLE_TEXT_WHITESPACE(state, current_byte, text_character_status, EXIT_LABEL_WORD_TIDLE)
                switch(text_character_status){
                case CHJSON_TOKENIZER_NEXT_CHARACTER_NON_WHITESPACE:
                    switch(current_byte){
                        case ')': {
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_END;
                            state->ctbl_text_we = 1;
                            DECORATE_TEXT_TOKEN(state, current)
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            current->n_bytes = state->total_byte_count - current->offset - 1 - state->chars_in_buffer;
                            advance_token = 1;
                        } break;
                        case '~': {
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_TILDE;
                            state->ctbl_text_we = 0;
                            DECORATE_TEXT_TOKEN(state, current)
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            current->n_bytes = state->total_byte_count - current->offset - 1 - state->chars_in_buffer;
                            advance_token = 1;
                        } break;
                        default: {
                            state->ctbl_text_we = 0;
                            DECORATE_TEXT_TOKEN(state, current)
                            state->ctbl_text_ws = 0;
                            state->input_buffer_start--;
                            state->total_byte_count--;
                            state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER;
                            current->n_bytes = state->total_byte_count - current->offset - 1 - state->chars_in_buffer;
                            advance_token = 1;
                        }
                    }
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_WHITESPACE:
                    state->ctbl_text_we = 0;
                    DECORATE_TEXT_TOKEN(state, current)
                    state->ctbl_text_ws = 0;
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER;
                    current->n_bytes = state->total_byte_count - current->offset - 1 - state->chars_in_buffer;
                    advance_token = 1;
                    break;
                case CHJSON_TOKENIZER_NEXT_CHARACTER_PART:
                    goto CHJSON_END_OF_STATE_LABEL;
                default:
                    break;
                }
            } break;

            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE: {
                if(current_byte == ')'){
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                    state->ctbl_text_in_space = 0;
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->offset = state->total_byte_count - 1;
                    goto CHJSON_END_OF_STATE_LABEL;
                } else {
                    state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER;
                    state->ctbl_text_in_space = 0;
                    state->input_buffer_start--;
                    state->total_byte_count--;
                    current->n_bytes = state->total_byte_count - current->offset - 1;
                    advance_token = 1;
                }
            } break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER:{
                CHJSON_Token_Reset(current);
                state->input_buffer_start--;
                state->total_byte_count--;
                current->offset = state->total_byte_count - 1;
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                goto CHJSON_END_OF_STATE_LABEL;
            } break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_END: {
                state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                state->string_status_return = CHJSON_TOKENIZER_STATUS_IDLE;
                current->token_type = CHJSON_TOKEN_CTBL_TEXT_CLOSE;
                current->offset = state->total_byte_count - state->chars_in_buffer - 2;
                current->n_bytes = state->total_byte_count - current->offset;
                advance_token = 1;
            } break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_TILDE: {
                if(state->ctbl_text_in_word_part != 0){
                    state->ctbl_text_ws = 0;
                }
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                CHJSON_Token_Reset(current);
                state->input_buffer_start--;
                state->total_byte_count--;
                current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                current->token_type = CHJSON_TOKEN_CTBL_TILDE;
                goto CHJSON_END_OF_STATE_LABEL;
            } break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER: {
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                CHJSON_Token_Reset(current);
                state->input_buffer_start--;
                state->total_byte_count--;
                current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                current->token_type = CHJSON_TOKEN_CTBL_TILDE;
                goto CHJSON_END_OF_STATE_LABEL;
            } break;

            default:
                break;
        }

        if(advance_token != 0){
            CHJSON_TOKENIZER_ADVANCE_TOKEN(current, state, syntax_state);
            current = &(state->tokens[++state->n_tokens]);
        }

        CHJSON_END_OF_STATE_LABEL:
        continue; /* dummy statement */
    }
}

int CHJSON_Tokenizer_Finalize_Results(CHJSON_Tokenizer_State* state){
    int advance_token = 0;
    int is_invalid = 0;
    if(state->max_n_tokens == 0){
        return 1;
    }
    CHJSON_Token* current;
    current = &(state->tokens[state->n_tokens]);
    while(1){
        CHJSON_Syntax_State * syntax_state = &(state->syntax_state_stack[state->syntax_space_stack_pointer-1]);
        if(state->n_tokens >= state->max_n_tokens){
            state->requires_results_buffer_flushing = 1;
        }
        if(state->requires_results_buffer_flushing != 0){
            return 0;
        }
        if(state->json_break_condition_reached != 0){
            state->json_break_condition_reached = 0;
            state->ctbl_element_already_processed = 0;
            state->break_condition_encountered = 1;
            state->requires_results_buffer_flushing = 1;
            CHJSON_Token_Reset(current);
            current->token_type = CHJSON_TOKEN_BREAK;
            current->offset = state->total_byte_count;
            current->n_bytes = 0;
            current = &(state->tokens[++state->n_tokens]);
            return 0;
        }
        if(((state->ctbl_element_already_processed != 0 || state->ctbl_break_condition_reached != 0) && CHJSON_CHECK_ELEMENT_FOR_STOP_CONDITION(state) != 0)){
            state->ctbl_break_condition_reached = 0;
            state->ctbl_element_already_processed = 0;
            state->break_condition_encountered = 1;
            state->requires_results_buffer_flushing = 1;
            CHJSON_Token_Reset(current);
            current->token_type = CHJSON_TOKEN_BREAK;
            switch(state->status){
            case CHJSON_TOKENIZER_STATUS_PAREN_OPEN: case CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_OPEN:
                current->offset = state->total_byte_count - 1;
                break;
            default:
                current->offset = state->total_byte_count;
                break;
            }
            current->n_bytes = 0;
            current = &(state->tokens[++state->n_tokens]);
            return 0;
        }

        if(state->status != CHJSON_TOKENIZER_STATUS_IDLE){
            switch(state->status){
            case CHJSON_TOKENIZER_STATUS_IDLE:
                break;
            case CHJSON_TOKENIZER_STATUS_KEYWORD:
                is_invalid = 1;
                current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN;
                break;
            case CHJSON_TOKENIZER_STATUS_IDENTIFIER: case CHJSON_TOKENIZER_STATUS_CTBL_IDENTIFIER:
                current->n_bytes = state->total_byte_count - current->offset;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_NUMBER:
                if(state->number_expects_character == 0){
                    current->n_bytes = state->total_byte_count - current->offset;
                    advance_token = 1;
                } else {
                    is_invalid = 1;
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER;
                }
                break;
            case CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER_SIGN:
                is_invalid = 1;
                current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER;
                break;
            case CHJSON_TOKENIZER_STATUS_INTEGER_NUMBER:
                current->n_bytes = state->total_byte_count - current->offset;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING:
            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_UTF:
            case CHJSON_TOKENIZER_STATUS_DQUOTED_STRING_RECOVER:
            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING:
            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_UTF:
            case CHJSON_TOKENIZER_STATUS_SQUOTED_STRING_RECOVER:
                is_invalid = 1;
                current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STRING;
                break;
            case CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_OPEN:
                current->token_type = CHJSON_TOKEN_CTBL_ELEMENT_OPEN;
                current->n_bytes = state->total_byte_count - current->offset;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_ELEMENT_TAG_CLOSE:
                is_invalid = 1;
                current->error_code = CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE;
                break;
            case CHJSON_TOKENIZER_STATUS_PAREN_OPEN:
                switch(syntax_state->expects){
                    case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN:
                    case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                    case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                    case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                    case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                        current->token_type = CHJSON_TOKEN_CTBL_PAREN_OPEN;
                        current->n_bytes = state->total_byte_count - current->offset;
                        advance_token = 1;
                    break;
                    default:
                        current->token_type = CHJSON_TOKEN_INVALID;
                        current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START;
                        is_invalid = 1;
                }
                break;
            case CHJSON_TOKENIZER_STATUS_SCOPE_BAR:
                current->token_type = CHJSON_TOKEN_INVALID;
                current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE;
                is_invalid = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WHITESPACE: case CHJSON_TOKENIZER_STATUS_TEXT_IDLE_START: case CHJSON_TOKENIZER_STATUS_TEXT_IDLE:
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD:
                state->ctbl_text_we = 1;
                DECORATE_TEXT_TOKEN(state, current)
                current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE_INIT:
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE:
                state->ctbl_text_we = 1;
                DECORATE_TIDLE_TOKEN(state, current)
                state->ctbl_text_ws = 0;
                current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_TILDE_TILDE:
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE:
                state->ctbl_text_we = 0;
                DECORATE_TEXT_TOKEN(state, current)
                state->ctbl_text_ws = 0;
                current->n_bytes = state->total_byte_count - current->offset - 1 - state->chars_in_buffer;
                advance_token = 1;
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE:
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER;
                state->ctbl_text_in_space = 0;
                current->n_bytes = state->total_byte_count - current->offset - 1;
                advance_token = 1;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER:
                CHJSON_Token_Reset(current);
                current->offset = state->total_byte_count - 1;
                current->n_bytes = state->total_byte_count - current->offset;
                state->ctbl_text_we = 1;
                DECORATE_TIDLE_TOKEN(state, current)
                state->ctbl_text_ws = 0;
                advance_token = 1;
                state->status = CHJSON_TOKENIZER_STATUS_TEXT_TILDE;
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_END: case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_TILDE:
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER:
                CHJSON_Token_Reset(current);
                current->offset = state->total_byte_count - state->chars_in_buffer - 1;
                current->n_bytes = state->total_byte_count - current->offset - state->chars_in_buffer;
                current->token_type = CHJSON_TOKEN_CTBL_TILDE;
                state->ctbl_text_we = 1;
                DECORATE_TIDLE_TOKEN(state, current)
                advance_token = 1;
                state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                break;
            default:
                if(state->chars_in_buffer > 0){
                    is_invalid = 1;
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN;
                }
                break;
            }

            if(is_invalid != 0){
                current->token_type = CHJSON_TOKEN_INVALID;
                current->n_bytes = state->total_byte_count - current->offset;
                current->invalid_offset = current->offset + current->n_bytes;
                current = &(state->tokens[++state->n_tokens]);
            } else if(advance_token != 0){
                CHJSON_TOKENIZER_ADVANCE_TOKEN(current, state, syntax_state);
                current = &(state->tokens[++state->n_tokens]);
            }
            switch(state->status){
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_TILDE_OTHER:
                break;
            case CHJSON_TOKENIZER_STATUS_TEXT_WORD_SPACE_TILDE_AFTER:
                break;
            default:
                state->status = CHJSON_TOKENIZER_STATUS_IDLE;
                break;
            }
        } else {
            if(state->syntax_space_stack_pointer > 1){
                current->token_type = CHJSON_TOKEN_INVALID;
                switch(state->syntax_state_stack[state->syntax_space_stack_pointer-1].space){
                case CHJSON_SPACE_JSON_LIST:
                    current->error_code = CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_LIST;
                    break;
                case CHJSON_SPACE_JSON_DICTIONARY:
                    current->error_code = CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_DICTIONARY;
                    break;
                case CHJSON_SPACE_CTBL_ELEMENT_TAG:
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TAG;
                    break;
                case CHJSON_SPACE_CTBL_ELEMENT_DEFINITION_TAG:
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_DEFINITION_TAG;
                    break;
                case CHJSON_SPACE_CTBL_PLACEHOLDER:
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_PLACEHOLDER;
                    break;
                case CHJSON_SPACE_CTBL_ELEMENT_CHILDREN:
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_CHILDREN;
                    break;
                case CHJSON_SPACE_CTBL_TEXT:
                    current->error_code = CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TEXT;
                    break;
                default:
                    current->error_code = CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STREAM;
                    break;
                }
                current->expected = syntax_state->expects;
                current->offset = state->total_byte_count;
                current->invalid_offset = state->total_byte_count;
                current->n_bytes = 0;
                current = &(state->tokens[++state->n_tokens]);
            }
            return 1;
        }
    }
    return 0;
}

const char* CHJSON_Tokenizer_Get_Character_From_Type(int character_type){
    /*0: JSON_CHAR_INVALID   1: JSON_CHAR_SYM    2: JSON_CHAR_DQ     3: JSON_CHAR_SQ
      4: JSON_CHAR_PO        5: JSON_CHAR_PC     6: JSON_CHAR_NUM    7: JSON_CHAR_COMMA
      8: JSON_CHAR_COL       9: JSON_CHAR_KW    10: JSON_CHAR_BO    11: JSON_CHAR_BC
     12: JSON_CHAR_CBO      13: JSON_CHAR_CBC   14: JSON_CHAR_ID    27: JSON_CHAR_DOL
     15: CTBL_CHAR_EO       16: CTBL_CHAR_EC    17: CTBL_CHAR_LT    18: CTBL_CHAR_GT
     19: CTBL_CHAR_PO_TXT   20: CTBL_CHAR_COL   21: CTBL_CHAR_TILDE 22: CTBL_CHAR_QM
     23: CTBL_CHAR_EXCL     24: CTBL_CHAR_NUM   25: CTBL_CHAR_ID    26: CTBL_CHAR_BAR */
    static const char* char_types[] = {
        "", "symbol", "\"", "'",
        "(", ")", "number", "comma",
        ":", "keyword", "[", "]",
        "{", "}", "identifier",
        "[", "]", "<", ">",
        "(", ":", "~", "?",
        "!", "number", "identifier", "|", "$"
    };
    return char_types[character_type];
}

void CHJSON_Tokenizer_Get_Expected_Character_Types(char* buf, int* character_types_table){
    int ctypes[64];
    memset(ctypes, 0, sizeof(int) * 64);
    size_t buf_seek = 0;
    size_t i;
    for(i=0; i<95; i++){
        if(character_types_table[i] > 0){
            ctypes[character_types_table[i]] = 1;
        }
    }
    int first = 1;
    for(i=0; i<64; i++){
        if(ctypes[i] > 0){
            if(first!=0){
                sprintf(&buf[buf_seek], "%s", CHJSON_Tokenizer_Get_Character_From_Type(i));
                buf_seek = strlen(&buf[buf_seek]);
                first = 0;
            } else {
                sprintf(&buf[buf_seek], ", %s", CHJSON_Tokenizer_Get_Character_From_Type(i));
                buf_seek += strlen(&buf[buf_seek]);
            }
        }
    }
}

void CHJSON_Tokenizer_Get_Expected_Characters(char* buf, int* character_types_table){
    size_t buf_seek = 0;
    size_t i;
    int first = 1;
    for(i=0; i<95; i++){
        if(character_types_table[i] > 0){
            if(first!=0){
                sprintf(&buf[buf_seek], "%c", '!' + i);
                buf_seek = strlen(&buf[buf_seek]);
                first = 0;
            } else {
                sprintf(&buf[buf_seek], " %c", '!' + i);
                buf_seek += strlen(&buf[buf_seek]);
            }
        }
    }
}


const char* CHJSON_Tokenizer_Get_Error_Msg_For_Code(int error_code){
    switch(error_code){
    case CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER:
        return "unexpected character";
    case CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_CREATE:
        return "tokenizer state attempted to be initialized without being created";
    case CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_DESTROY:
        return "tokenizer state attempted to be destroyed without being created";
    case CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY:
        return "out of memory";
    case CHJSON_ERROR_TOKENIZER_MAX_RECURSION_DEPTH_REACHED:
        return "maximum recursion depth reached";
    case CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED:
        return "token maximum character buffer size exceeded";
    case CHJSON_ERROR_TOKEN_ANY_INVALID_STRING:
        return "invalid string";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STRING:
        return "incomplete string";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN:
        return "incomplete token";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER:
        return "incomplete number";
    case CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE:
        return "malformed extension value";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STREAM:
        return "incomplete input";
    case CHJSON_ERROR_TOKEN_ANY_NON_EMPTY_TAIL:
        return "unexpected input";
    case CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_LIST:
        return "incomplete list";
    case CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_DICTIONARY:
        return "incomplete object";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TAG:
        return "incomplete element tag";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_DEFINITION_TAG:
        return "incomplete element definition tag";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_PLACEHOLDER:
        return "incomplete placeholder";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_CHILDREN:
        return "incomplete element children";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TEXT:
        return "incomplete text segment";
    case CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE:
        return "invalid element definition tag close";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START:
        return "incomplete text or scope segment start";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE:
        return "incomplete scope segment close";
    case CHJSON_ERROR_TOKEN_CTBL_SCOPE_NOT_ALLOWED:
        return "scope segment not allowed";
    case CHJSON_ERROR_TOKEN_CTBL_ELEMENT_DEFINITION_NOT_ALLOWED:
        return "element definition not allowed";
    default:
        return "unknown error";
    }
}

const char* CHJSON_Tokenizer_Get_Error_Msg(CHJSON_Token* token){
    switch(token->error_code){
    case CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER:{
        switch(token->expected){
            case JSON_EXPECTS_VALUE:
                return "expected JSON value";
            case JSON_EXPECTS_VALUE_OR_CLOSING_BRACKET:
                return "expected JSON value or ']'";
            case JSON_EXPECTS_COMMA_OR_CLOSING_BRACKET:
                return "expected ',' or ']'";
            case JSON_EXPECTS_KEY:
                return "expected JSON object key";
            case JSON_EXPECTS_KEY_OR_CLOSING_CURLY_BRACE:
                return "expected JSON object key or '}'";
            case JSON_EXPECTS_COLON:
                return "expected ':'";
            case JSON_EXPECTS_COMMA_OR_CLOSING_CURLY_BRACE:
                return "expected ',' or '}'";

            case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE:
                return "expected JSON value or '@' or '&' or '^' or '~' or '!'";
            case JSON_EXPECTS_VALUE_OR_OP_OR_REVERSE_OR_DELETE_OR_CLOSING_BRACKET:
                return "expected JSON value or '@' or '&' or '^' or '~' or '!' or ']'";
            case JSON_EXPECTS_VALUE_OR_REVERSE:
                return "expected JSON value or '~'";
            case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_BRACKET:
                return "expected JSON value or '@' or '&' or '^' or '~' or '!' or ',' or ']'";
            case JSON_EXPECTS_VALUE_OR_OP_OR_COMMA_OR_CLOSING_CURLY_BRACE:
                return "expected JSON value or '@' or '&' or '^' or '~' or '!' or ',' or '}'";

            /* for CTBL */
            case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected '[' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_ELEMENT_OR_CHILDREN:
                return "expected '[' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_ELEMENT:
                return "expected '[' or '<'";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected ')' or [' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_CHILDREN:
                return "expected ')' or [' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT:
                return "expected ')' or [' or '<'";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected '|' or [' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_CHILDREN:
                return "expected '|' or [' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT:
                return "expected '|' or [' or '<'";

            case CTBL_EXPECTS_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected '[' or '(' or JSON object";
            case CTBL_EXPECTS_ELEMENT_OR_CHILDREN:
                return "expected '[' or '('";
            case CTBL_EXPECTS_ELEMENT:
                return "expected '['";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected ')' or [' or '(' or JSON object";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_CHILDREN:
                return "expected ')' or [' or '('";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT:
                return "expected ')' or ['";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN_OR_VALUE:
                return "expected '|' or [' or '(' or JSON object";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_CHILDREN:
                return "expected '|' or [' or '('";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT:
                return "expected '|' or ['";

            /* for CTBL with text */
            case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected '[' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected '[' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_ELEMENT_OR_TEXT:
                return "expected '[' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected ')' or [' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected ')' or [' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_PCLOSE_OR_ELEMENT_OR_TEXT:
                return "expected ')' or [' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected '|' or [' or '(' or '<' or JSON object";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected '|' or [' or '(' or '<'";
            case CTBL_EXPECTS_LT_OR_SCLOSE_OR_ELEMENT_OR_TEXT:
                return "expected '|' or [' or '(' or '<'";

            case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected '[' or '(' or JSON object";
            case CTBL_EXPECTS_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected '[' or '('";
            case CTBL_EXPECTS_ELEMENT_OR_TEXT:
                return "expected '[' or '('";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected ')' or [' or '(' or JSON object";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected ')' or [' or '('";
            case CTBL_EXPECTS_PCLOSE_OR_ELEMENT_OR_TEXT:
                return "expected ')' or [' or '('";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN_OR_VALUE:
                return "expected '|' or [' or '(' or JSON object";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT_OR_CHILDREN:
                return "expected '|' or [' or '('";
            case CTBL_EXPECTS_SCLOSE_OR_ELEMENT_OR_TEXT:
                return "expected '|' or [' or '('";

            case CTBL_EXPECTS_TEXT_OR_TILDE_OR_TEXT_CLOSE:
                return "expected text or '~'";
            case CTBL_EXPECTS_IDENTIFIER_OR_QM_OR_CLOSING_TAG:
                return "expected identifier or '?' or ']'";
            case CTBL_EXPECTS_COLON_OR_QM_OR_CLOSING_TAG:
                return "expected ':' or '?' or ']'";
            case CTBL_EXPECTS_IDENTIFIER:
                return "expected identifier";
            case CTBL_EXPECTS_INDEX_IDENTIFIER:
                return "expected identifier";
            case CTBL_EXPECTS_IDENTIFIER_OR_CLOSING_TAG:
                return "expected identifier or ']'";
            case CTBL_EXPECTS_IDENTIFIER_OR_BAR_OR_QM_OR_CLOSING_TAG:
                return "expected identifier or '?' or ']'";
            case CTBL_EXPECTS_BAR_OR_COLON_OR_QM_OR_CLOSING_TAG:
                return "expected '|' or ':' or '?' or ']'";
            case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_QM_OR_CLOSING_TAG:
                return "expected identifier or '<' or '?' or ']'";
            case CTBL_EXPECTS_IDENTIFIER_OR_LT_OR_BAR_OR_QM_OR_CLOSING_TAG:
                return "expected identifier or '<' or '?' or ']'";

            case CTBL_EXPECTS_ELEMENT_EXCLUDE_OR_REVERSE_OR_QM_OR_NUMBER_OR_GT:
                return "expected number or '!' or '~' or '?' or '>'";
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_REVERSE_OR_GT:
                return "expected number or '~' or '?' or '>'";
            case CTBL_EXPECTS_ELEMENT_COLON_OR_REVERSE_OR_GT:
                return "expected ':' or '~' or '>'";
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER_OR_GT:
                return "expected number or '?' or '>'";
            case CTBL_EXPECTS_ELEMENT_QM_OR_NUMBER:
                return "expected number or '?'";
            case CTBL_EXPECTS_ELEMENT_REVERSE_OR_GT:
                return "expected '~' or '>'";
            case CTBL_EXPECTS_ELEMENT_COLON_OR_GT:
                return "expected ':' or '>'";
            case CTBL_EXPECTS_ELEMENT_COLON:
                return "expected ':'";
            case CTBL_EXPECTS_ELEMENT_GT:
                return "expected '>'";
            default:
                return "unexpected character";
        }
    }
    default:
        return CHJSON_Tokenizer_Get_Error_Msg_For_Code(token->error_code);
    }
}



void CHJSON_Tokenizer_Get_Error_Msg_With_Characters_Or_Character_Types(char* msg_buffer, CHJSON_Tokenizer_State *state, CHJSON_Token* token, int char_types){
    switch(token->error_code){
    case CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER:{
        char cbuf[CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE];
        int* character_types_table = CHJSON_Tokenizer_Get_Expected_Keymap(state->keymaps, token->expected);
        if(char_types ==0){
            CHJSON_Tokenizer_Get_Expected_Character_Types(cbuf, character_types_table);
            sprintf(msg_buffer, "expected: %s", cbuf);
        } else {
            CHJSON_Tokenizer_Get_Expected_Characters(cbuf, character_types_table);
            sprintf(msg_buffer, "expected characters: %s", cbuf);
        }
    } break;
    default:
        sprintf(msg_buffer, CHJSON_Tokenizer_Get_Error_Msg_For_Code(token->error_code));
    }
}

void CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Character_Types(char* msg_buffer, CHJSON_Tokenizer_State *state, CHJSON_Token* token){
    CHJSON_Tokenizer_Get_Error_Msg_With_Characters_Or_Character_Types(msg_buffer, state, token, 0);
}

void CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Characters(char* msg_buffer, CHJSON_Tokenizer_State *state, CHJSON_Token* token){
    CHJSON_Tokenizer_Get_Error_Msg_With_Characters_Or_Character_Types(msg_buffer, state, token, 1);
}


/*
    Basic tokenizing loop. If you don't want to use this function you must copy its general structure.
*/
int CHJSON_Tokenizer_Consume(CHJSON_Tokenizer_State *state, CHJSON_Input_Buffer_Fill_Func input_buffer_fill, CHJSON_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, CHJSON_Tokenizer_Consume_Func consumer, void* consumer_param, unsigned char *input_buffer, size_t input_buffer_size, CHJSON_Token *token_buffer, size_t token_buffer_size){

    /* initialize the token buffer */
    CHJSON_Token_Initialize_Buffer(state, token_buffer, token_buffer_size);

    /* main tokenizing loop */
    while(1){
        /* if the token buffer is full, consume its contents, and flush it */
        if(state->requires_results_buffer_flushing != 0){
            /* if there are tokens available, consume them */
            if(state->n_tokens > 0){
                if(consumer(consumer_param, state->tokens, state->n_tokens) == 0){
                    /* destroy the token buffer */
                    CHJSON_Token_Destroy_Buffer(state, token_buffer, token_buffer_size);
                    return 0; /* tokenizing abruptly stopped */
                }
            }

            /* flush the token buffer */
            CHJSON_Tokenizer_Update_And_Flush_Results(state, token_buffer, token_buffer_size);
        }

        /* if the input buffer is empty, read more data */
        if(state->requires_input != 0){
            if(!input_buffer_eof(input_buffer_obj)){
                size_t n = input_buffer_fill(input_buffer_obj, input_buffer, input_buffer_size);
                CHJSON_Tokenizer_Feed_Input(state, input_buffer, n);
            } else {
                /* if there is no more data to read, exit the loop */
                break;
            }
        }

        /* run CHJSON tokenizing */
        CHJSON_Tokenizer_Execute(state);
    }

    /* residual tokenizing after input was exhausted */
    while(1){
        /* finalize token buffer */
        int is_finished = CHJSON_Tokenizer_Finalize_Results(state);

        /* if there are tokens available, consume them */
        if(state->n_tokens > 0){
            if(consumer(consumer_param, state->tokens, state->n_tokens) == 0){
                /* destroy the token buffer */
                CHJSON_Token_Destroy_Buffer(state, token_buffer, token_buffer_size);
                return 0; /* tokenizing abruptly stopped */
            }
        }

        /* if the token buffer is full, flush it */
        if(state->requires_results_buffer_flushing != 0){
            /* flush the token buffer */
            CHJSON_Tokenizer_Update_And_Flush_Results(state, token_buffer, token_buffer_size);
        }

        if(is_finished!=0){
            break;
        }
    }

    /* destroy the token buffer */
    CHJSON_Token_Destroy_Buffer(state, token_buffer, token_buffer_size);
    return 1; /* tokenizing ran to completion */
}

/*
    Basic tokenizing loop wrapper that uses the tokenizing state's memory allocator. If you don't want to use this function you must copy its general structure.
*/
int CHJSON_Tokenizer_Consume_Dynamic(CHJSON_Tokenizer_State *state, CHJSON_Input_Buffer_Fill_Func input_buffer_fill, CHJSON_Input_Buffer_Eof_Func input_buffer_eof, void* input_buffer_obj, CHJSON_Tokenizer_Consume_Func consumer, void* consumer_param, size_t input_buffer_size, size_t token_buffer_size){
    unsigned char * input_buffer; /* input buffer */
    CHJSON_Token * token_buffer; /* token buffer */

    /* allocate both buffers */
    input_buffer = state->mem_alloc(state->mem_alloc_param, sizeof(unsigned char) * (input_buffer_size + 1));
    if(input_buffer == NULL){
        state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
    }
    token_buffer = state->mem_alloc(state->mem_alloc_param, sizeof(CHJSON_Token) * (token_buffer_size));
    if(token_buffer == NULL){
        state->error_callback(state->error_callback_param, state, CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY);
    }

    int ret_value = CHJSON_Tokenizer_Consume(state, input_buffer_fill, input_buffer_eof, input_buffer_obj, consumer, consumer_param, input_buffer, input_buffer_size, token_buffer, token_buffer_size);

    /* deallocate both buffers */
    state->mem_free(state->mem_free_param, input_buffer);
    state->mem_free(state->mem_free_param, token_buffer);

    return ret_value;
}


/* ----- Core UTF8 Encoder functions (copied from utf8.c) ----- */

void CHJSON_Tokenizer_UTF8_Encoder_Encode_N_Bytes(unsigned long long codepoint, size_t n_bytes, unsigned char* buffer){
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

size_t CHJSON_Tokenizer_UTF8_Encoder_Get_Number_Of_Bytes(unsigned long long codepoint){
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

size_t CHJSON_Tokenizer_UTF8_Encoder_Encode_Single(unsigned long long codepoint, unsigned char * buffer){
    size_t n_bytes = CHJSON_Tokenizer_UTF8_Encoder_Get_Number_Of_Bytes(codepoint);
    CHJSON_Tokenizer_UTF8_Encoder_Encode_N_Bytes(codepoint, n_bytes, buffer);
    return n_bytes;
}
