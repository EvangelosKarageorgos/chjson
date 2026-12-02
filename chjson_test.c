/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include "chjson.h"
#include "chjson_debug.h"

#include "common.h"

#include "stdio.h"
#include "stdlib.h"

#include "string.h"

#define CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT 0
#define CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED 1
#define CHJSON_TEST_TOKENIZING_MODE_JSON_EXTENDED 2
#define CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL 3
#define CHJSON_TEST_TOKENIZING_MODE_CTBL 4
#define CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT 5
#define CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES 6
#define CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS 7
#define CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS_ON_TOP_LEVEL 8

#define CHJSON_TEST_BREAK_CONDITION_NONE 0
#define CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_ONE 1
#define CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_MANY 2
#define CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_ONE 3
#define CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY 4

/* functions from chjson.c */
void CHJSON_Token_Reset(CHJSON_Token * result);
void CHJSON_Token_Reset_With_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * result);
void CHJSON_Token_Expand_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * result, size_t extra_bytes);

int CHJSON_TEST_Translate_Tokenizing_Mode(int tokenizing_mode){
    switch(tokenizing_mode){
    case CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT:
        return CHJSON_TOKENIZING_MODE_JSON_STRICT;
    case CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED:
        return CHJSON_TOKENIZING_MODE_JSON_RELAXED;
    case CHJSON_TEST_TOKENIZING_MODE_JSON_EXTENDED:
        return CHJSON_TOKENIZING_MODE_JSON_EXTENDED;
    case CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL:
        return CHJSON_TOKENIZING_MODE_JSON_COMPOSITIONAL;
    default:
        return CHJSON_TEST_TOKENIZING_MODE_CTBL;
    }
}

void CHJSON_TEST_Adjust_Tokenizer_Settings(CHJSON_Tokenizer_State *state, int tokenizing_mode, int end_condition){
    CHJSON_Tokenizer_Set_Tokenizing_Mode(state, CHJSON_TEST_Translate_Tokenizing_Mode(tokenizing_mode));
    switch(tokenizing_mode){
    case CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT:
        CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 0);
        break;
    case CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES:
        CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 1);
        break;
    case CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS:
        CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Allow_Only_Elements(state, 1);
        break;
    case CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS_ON_TOP_LEVEL:
        CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 1);
        CHJSON_Tokenizer_Set_CTBL_Allow_Only_Elements(state, 2);
        break;
    default:
        CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 0);
        CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 0);
        break;
    }
    switch(end_condition){
    case CHJSON_TEST_BREAK_CONDITION_NONE:
        CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_NONE);
        CHJSON_Tokenizer_Set_Invalid_After_Break(state, 0);
        break;
    case CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_ONE:
        CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_JSON_VALUE);
        CHJSON_Tokenizer_Set_Invalid_After_Break(state, 1);
        break;
    case CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_MANY:
        CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_JSON_VALUE);
        CHJSON_Tokenizer_Set_Invalid_After_Break(state, 0);
        break;
    case CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_ONE:
        CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_CTBL_ELEMENT);
        CHJSON_Tokenizer_Set_Invalid_After_Break(state, 1);
        break;
    case CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY:
        CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_CTBL_ELEMENT);
        CHJSON_Tokenizer_Set_Invalid_After_Break(state, 0);
        break;
    }
}


typedef struct CHJSON_TEST_Test_Comparison_State{
    CHJSON_Token* results;
    size_t n_results;
    size_t results_seek;
}CHJSON_TEST_Test_Comparison_State;

int CHJSON_TEST_Consume_Compare(void* param, CHJSON_Token* results, size_t n_results){
    CHJSON_TEST_Test_Comparison_State* comparison_state = (CHJSON_TEST_Test_Comparison_State*)(param);
    CHJSON_Token *baseline_result, *tokenizer_result;
    if(n_results + comparison_state->results_seek > comparison_state->n_results){
        printf("ERROR: tokenizing produces more results than the baseline\n");
        return 1;
    }
    size_t i;
    for(i=0; i<n_results; i++){
        baseline_result = &(comparison_state->results[(comparison_state->results_seek++)]);
        tokenizer_result = &(results[i]);
        if(baseline_result->token_type != tokenizer_result->token_type){
            printf("ERROR: wrong token type at %u\n", baseline_result->offset);
        }
        if(baseline_result->offset != tokenizer_result->offset){
            printf("ERROR: wrong token offset at %u\n", baseline_result->offset);
        }
        if(baseline_result->n_bytes != tokenizer_result->n_bytes){
            printf("ERROR: wrong token length at %u\n", baseline_result->offset);
        }
        int check_buffer = 0;
        switch(baseline_result->token_type){
            case CHJSON_TOKEN_JSON_BOOLEAN:
                if(baseline_result->boolean_value != tokenizer_result->boolean_value){
                    printf("ERROR: wrong boolean value at %u\n", baseline_result->offset);
                }
            break;
            case CHJSON_TOKEN_JSON_NUMBER:
                if(baseline_result->number_flags != tokenizer_result->number_flags){
                    printf("ERROR: wrong number type at %u\n", baseline_result->offset);
                }
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_JSON_KEYWORD:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_JSON_STRING:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_JSON_IDENTIFIER:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_IDENTIFIER:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_NUMBER:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_WORD_PART:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_WORD_PART_SW:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_WORD_PART_EW:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_CTBL_WORD_PART_SW_EW:
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
            case CHJSON_TOKEN_INVALID:
                if(baseline_result->invalid_offset != tokenizer_result->invalid_offset){
                    printf("ERROR: wrong token invalid offset at %u\n", baseline_result->offset);
                }
                if(baseline_result->error_code != tokenizer_result->error_code){
                    printf("ERROR: wrong token invalid error code at %u\n", baseline_result->offset);
                }
                if(baseline_result->char_buffer_size > 0){
                    check_buffer = 1;
                }
            break;
        }
        if(check_buffer){
            if(baseline_result->char_buffer_size > 0){
                if(baseline_result->char_buffer_size != tokenizer_result->char_buffer_size){
                    printf("ERROR: wrong literal value size at %u\n", baseline_result->offset);
                } else {
                    if(strncmp((char*)baseline_result->char_buffer, (char*)tokenizer_result->char_buffer, baseline_result->char_buffer_size) != 0){
                        printf("ERROR: wrong literal value at %u\n", baseline_result->offset);
                    }
                }
            }
        }
    }
    return 1;
}

void CHJSON_TEST_Compare(char * source_buffer, size_t source_buffer_len, int tokenizing_mode, int end_condition, char* result_tokens, size_t result_tokens_len, size_t input_buffer_size, size_t results_buffer_size){
    ArrayBuffer input;
    input.buffer = (unsigned char*)source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    size_t i;

    CHJSON_TEST_Test_Comparison_State comparison_state;

    CHJSON_Token *current;
    char tok_buffer1[1024];
    char tok_buffer2[2048];
    size_t total_str_seek = 0;
    /* size_t str_seek; */
    comparison_state.n_results = 0;
    while(total_str_seek < result_tokens_len){
        sscanf(&(result_tokens[total_str_seek]), "%s %s", tok_buffer1, tok_buffer2);
        total_str_seek += strlen(tok_buffer1)+1;
        comparison_state.n_results++;
    }

    comparison_state.results_seek = 0;
    comparison_state.results = (CHJSON_Token*) malloc(sizeof(CHJSON_Token) * comparison_state.n_results);

    CHJSON_Tokenizer_State tokenizer_state;
    CHJSON_Tokenizer_Create(&tokenizer_state);
    CHJSON_TEST_Adjust_Tokenizer_Settings(&tokenizer_state, tokenizing_mode, end_condition);
    CHJSON_Tokenizer_Initialize(&tokenizer_state);

    CHJSON_Token_Initialize_Buffer(&tokenizer_state, comparison_state.results, comparison_state.n_results);

    for(i=0; i<comparison_state.n_results; i++){
        CHJSON_Token_Reset(&(comparison_state.results[i]));
    }

    total_str_seek = 0;
    comparison_state.n_results = 0;
    while(total_str_seek < result_tokens_len){
        sscanf(&(result_tokens[total_str_seek]), "%s %s", tok_buffer1, tok_buffer2);
        total_str_seek += strlen(tok_buffer1)+1;
        current = &(comparison_state.results[comparison_state.n_results++]);
        CHJSON_Tokenizer_Debug_Scan_Token(&tokenizer_state, current, tok_buffer1);
    }

    CHJSON_Tokenizer_Consume_Dynamic(&tokenizer_state, &Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &CHJSON_TEST_Consume_Compare, (void*)(&comparison_state), input_buffer_size, results_buffer_size);
    CHJSON_Tokenizer_Destroy(&tokenizer_state);
}

/* CHJSON_Tokenizer_Consume_Func implementation */
int CHJSON_TEST_Consume_Print_Short_Error(void* param, CHJSON_Token* results, size_t n_results){
    size_t i;
    if(n_results > 0){
        for(i=0; i<n_results; i++){
            if(i>0){
                printf(" ");
            }
            CHJSON_Tokenizer_Debug_Print_Token(&(results[i]));
        }
        printf(" ");
    }
    return 1;
}

struct CHJSON_TEST_Print_Error_Struct{
    CHJSON_Tokenizer_State* state;
    int error_level;
    int has_error;
};

/* CHJSON_Tokenizer_Consume_Func implementation */
int CHJSON_TEST_Consume_Print_Full_Error(void* param, CHJSON_Token* results, size_t n_results){
    struct CHJSON_TEST_Print_Error_Struct * conf = (struct CHJSON_TEST_Print_Error_Struct*)(param);
    CHJSON_Tokenizer_State *state = conf->state;
    size_t i;
    if(n_results > 0){
        for(i=0; i<n_results; i++){
            if(i>0){
                printf(" ");
            }
            if(results[i].token_type == CHJSON_TOKEN_INVALID){
                conf->has_error = 1;
                char msg_buffer[CHJSON_TOKENIZER_MAX_ERROR_MESSAGE_SIZE + 38];
                char* err_msg;
                switch(conf->error_level){
                case 0:
                    err_msg = (char*)(CHJSON_Tokenizer_Get_Error_Msg(&(results[i])));
                    break;
                case 1:
                    CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Character_Types(msg_buffer, state, &(results[i]));
                    err_msg = msg_buffer;
                    break;
                case 2:
                    CHJSON_Tokenizer_Get_Error_Msg_With_Expected_Characters(msg_buffer, state, &(results[i]));
                    err_msg = msg_buffer;
                    break;
                }
                printf("Error at [%i, %i]: %s\n", results[i].offset, results[i].invalid_offset, err_msg);
                return 0;
            } else {
                CHJSON_Tokenizer_Debug_Print_Token(&(results[i]));
            }
        }
        printf("\n");
    }
    return 1;
}

void CHJSON_TEST_Print_Decode_Test(unsigned char * source_buffer, size_t source_buffer_len, int tokenizing_mode, int end_condition, size_t input_buffer_size, size_t results_buffer_size){
    ArrayBuffer input;
    input.buffer = source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    CHJSON_Tokenizer_State tokenizer_state;
    CHJSON_Tokenizer_Create(&tokenizer_state);
    CHJSON_TEST_Adjust_Tokenizer_Settings(&tokenizer_state, tokenizing_mode, end_condition);
    CHJSON_Tokenizer_Initialize(&tokenizer_state);

    CHJSON_Tokenizer_Consume_Dynamic(&tokenizer_state, &Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &CHJSON_TEST_Consume_Print_Short_Error, NULL, input_buffer_size, results_buffer_size);

    CHJSON_Tokenizer_Destroy(&tokenizer_state);
}

int CHJSON_TEST_Print_Error(unsigned char * source_buffer, size_t source_buffer_len, int tokenizing_mode, int end_condition, int error_level, size_t input_buffer_size, size_t results_buffer_size){
    struct CHJSON_TEST_Print_Error_Struct conf;
    conf.has_error = 0;

    ArrayBuffer input;
    input.buffer = source_buffer;
    input.buffer_size = source_buffer_len;
    input.seek = 0;

    CHJSON_Tokenizer_State tokenizer_state;
    CHJSON_Tokenizer_Create(&tokenizer_state);
    CHJSON_TEST_Adjust_Tokenizer_Settings(&tokenizer_state, tokenizing_mode, end_condition);
    CHJSON_Tokenizer_Initialize(&tokenizer_state);

    conf.state = &tokenizer_state;
    conf.error_level = error_level;
    CHJSON_Tokenizer_Consume_Dynamic(&tokenizer_state, &Input_Buffer_Fill_Array, &Input_Buffer_Eof_Array, &input, &CHJSON_TEST_Consume_Print_Full_Error, &conf, input_buffer_size, results_buffer_size);

    CHJSON_Tokenizer_Destroy(&tokenizer_state);
    return conf.has_error;
}

void CHJSON_TEST_Print_And_Compare(char * json_input, char* result_tokens, int tokenize_level, int end_condition, int to_print, int to_compare){
    if(to_print != 0){
        CHJSON_TEST_Print_Decode_Test((unsigned char*)json_input, strlen(json_input), tokenize_level, end_condition, 1000, 1000);
        printf("\n");
    }
    if(to_compare != 0){
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 1000, 1000);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 13, 1000);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 1000, 13);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 7, 5);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 5, 7);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 7, 1);
        CHJSON_TEST_Compare(json_input, strlen(json_input), tokenize_level, end_condition, result_tokens, strlen(result_tokens), 1, 1);
    }
}

void CHJSON_TEST_Print(char * json_input, int tokenize_level, int end_condition, int to_print){
    if(to_print != 0){
        int has_error = CHJSON_TEST_Print_Error((unsigned char*)json_input, strlen(json_input), tokenize_level, end_condition, 0, 1000, 1000);
        if(has_error != 0){
            CHJSON_TEST_Print_Error((unsigned char*)json_input, strlen(json_input), tokenize_level, end_condition, 1, 1000, 1000);
            CHJSON_TEST_Print_Error((unsigned char*)json_input, strlen(json_input), tokenize_level, end_condition, 2, 1000, 1000);
        }
        printf("\n");
    }
}

void CHJSON_TEST_Tokenizer_Cases(){
    int print_all = 0;
    int compare_all = 1;

    /* sequence of all types of values */
    CHJSON_TEST_Print_And_Compare(
        " -1.5e+20 \"hi\" true false null [] [1,2] {} {\"id\":5} ",
        "NUMBER[1,8](DEC,SCI:-1.5e+20) STRING[10,4](68,69) BOOLEAN[15,4](TRUE) BOOLEAN[20,5](FALSE) NULL[26,4] BRACKET_OPEN[31,1] BRACKET_CLOSE[32,1] BRACKET_OPEN[34,1] NUMBER[35,1](INT:1) COMMA[36,1] NUMBER[37,1](INT:2) BRACKET_CLOSE[38,1] CURLY_BRACE_OPEN[40,1] CURLY_BRACE_CLOSE[41,1] CURLY_BRACE_OPEN[43,1] STRING[44,4](69,64) COLON[48,1] NUMBER[49,1](INT:5) CURLY_BRACE_CLOSE[50,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* stacked values with no space seperation */
    CHJSON_TEST_Print_And_Compare(
        "\"a\"5.0truefalse\"b\"-1null[]",
        "STRING[0,3](61) NUMBER[3,3](INT,DEC:5.0) BOOLEAN[6,4](TRUE) BOOLEAN[10,5](FALSE) STRING[15,3](62) NUMBER[18,2](INT:-1) NULL[20,4] BRACKET_OPEN[24,1] BRACKET_CLOSE[25,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* simple object */
    CHJSON_TEST_Print_And_Compare(
        " {\"id\": true} ",
        "CURLY_BRACE_OPEN[1,1] STRING[2,4](69,64) COLON[6,1] BOOLEAN[8,4](TRUE) CURLY_BRACE_CLOSE[12,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* complicated object */
    CHJSON_TEST_Print_And_Compare(
        "{\"values\":[1,null,2,{\"id\":5}],\"coords\":{\"x\":5,\"y\":6}}",
        "CURLY_BRACE_OPEN[0,1] STRING[1,8](76,61,6c,75,65,73) COLON[9,1] BRACKET_OPEN[10,1] NUMBER[11,1](INT:1) COMMA[12,1] NULL[13,4] COMMA[17,1] NUMBER[18,1](INT:2) COMMA[19,1] CURLY_BRACE_OPEN[20,1] STRING[21,4](69,64) COLON[25,1] NUMBER[26,1](INT:5) CURLY_BRACE_CLOSE[27,1] BRACKET_CLOSE[28,1] COMMA[29,1] STRING[30,8](63,6f,6f,72,64,73) COLON[38,1] CURLY_BRACE_OPEN[39,1] STRING[40,3](78) COLON[43,1] NUMBER[44,1](INT:5) COMMA[45,1] STRING[46,3](79) COLON[49,1] NUMBER[50,1](INT:6) CURLY_BRACE_CLOSE[51,1] CURLY_BRACE_CLOSE[52,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid symbol */
    CHJSON_TEST_Print_And_Compare(
        " [1,&,6] ",
        "BRACKET_OPEN[1,1] NUMBER[2,1](INT:1) COMMA[3,1] INVALID[4,4,1](UC) INVALID[5,5,1](UC) NUMBER[6,1](INT:6) BRACKET_CLOSE[7,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* tokens seperated by comments */
    CHJSON_TEST_Print_And_Compare(
        " 1/**/2// line comment \n3/**/4",
        "NUMBER[1,1](INT:1) NUMBER[6,1](INT:2) NUMBER[24,1](INT:3) NUMBER[29,1](INT:4)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid input, comments and multi-byte whitespace */
    CHJSON_TEST_Print_And_Compare(
        "{i/**/:1\xE1\x9A\x80}",
        "CURLY_BRACE_OPEN[0,1] ID[1,1](i) COLON[6,1] NUMBER[7,1](INT:1) CURLY_BRACE_CLOSE[11,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid input, comments and multi-byte whitespace in strict mode */
    CHJSON_TEST_Print_And_Compare(
        "{i/**/:1\xE1\x9A\x80}",
        "CURLY_BRACE_OPEN[0,1] INVALID[1,1,1](UC) INVALID[2,2,1](UC) INVALID[3,3,1](UC) INVALID[4,4,1](UC) INVALID[5,5,1](UC) INVALID[6,6,1](UC) INVALID[7,7,1](UC) INVALID[8,8,1](UC) INVALID[9,9,1](UC) INVALID[10,10,1](UC) CURLY_BRACE_CLOSE[11,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid whitespaces, invalid strings */
    CHJSON_TEST_Print_And_Compare(
        "[0/**/,1\xE1\x9At,\"test\\u00test\"\xC2\x85,2]",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:0) COMMA[6,1] NUMBER[7,1](INT:1) INVALID[8,8,2](UC) INVALID[10,10,1](UC) COMMA[11,1] INVALID[12,21,9](IVS) INVALID[21,21,5](IVS) COMMA[28,1] NUMBER[29,1](INT:2) BRACKET_CLOSE[30,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid whitespaces, invalid strings */
    CHJSON_TEST_Print_And_Compare(
        "{i/**/:1\xE1\x9At,\"test\\u00test\"\xC2\x85:2}",
        "CURLY_BRACE_OPEN[0,1] ID[1,1](i) COLON[6,1] NUMBER[7,1](INT:1) INVALID[8,8,2](UC) INVALID[10,10,1](UC) COMMA[11,1] INVALID[12,21,9](IVS) INVALID[21,21,5](IVS) COLON[28,1] NUMBER[29,1](INT:2) CURLY_BRACE_CLOSE[30,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid codeword letter */
    CHJSON_TEST_Print_And_Compare(
        "     [\"his\\uthere\"] ",
        "BRACKET_OPEN[5,1] INVALID[6,12,6](IVS) INVALID[12,12,6](IVS) BRACKET_CLOSE[18,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid sequence with multi-byte whitespaces and comments */
    CHJSON_TEST_Print_And_Compare(
        " /* comment */ 1 // line comment \n2\xE1\x9A\x80true  [5\xC2\x85, 6]",
        "NUMBER[15,1](INT:1) NUMBER[34,1](INT:2) BOOLEAN[38,4](TRUE) BRACKET_OPEN[44,1] NUMBER[45,1](INT:5) COMMA[48,1] NUMBER[50,1](INT:6) BRACKET_CLOSE[51,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* test for invalid multi-byte characters. the / character should be invalid, all 3 bytes of the first multi-byte character should be absorbed as one character, while the second one is invalid utf-8, therefore only the first two characters should be absorbed, producing another invalid character at the end */
    CHJSON_TEST_Print_And_Compare(
        " /1 2 \xE1\x9A\xA0true \xE1\x9A\x5Anull",
        "INVALID[1,1,1](UC) NUMBER[2,1](INT:1) NUMBER[4,1](INT:2) INVALID[6,6,3](UC) BOOLEAN[9,4](TRUE) INVALID[14,14,2](UC) INVALID[16,16,1](UC) NULL[17,4]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* test for two-byte whitespace. the first case is valid, the second case is invalid, but one valid utf8 character, the third case is invalid, but a broken utf8 character (it should produce 2 invalid tokens) */
    CHJSON_TEST_Print_And_Compare(
        "[1\xC2\x85,2][3\xC2\x86,4][5\xC2\x65,6]",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:1) COMMA[4,1] NUMBER[5,1](INT:2) BRACKET_CLOSE[6,1] BRACKET_OPEN[7,1] NUMBER[8,1](INT:3) INVALID[9,9,2](UC) COMMA[11,1] NUMBER[12,1](INT:4) BRACKET_CLOSE[13,1] BRACKET_OPEN[14,1] NUMBER[15,1](INT:5) INVALID[16,16,1](UC) INVALID[17,17,1](UC) COMMA[18,1] NUMBER[19,1](INT:6) BRACKET_CLOSE[20,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* string with utf-16 escaped codepoints */
    CHJSON_TEST_Print_And_Compare(
        "\"[\\u0568\\u22e9\\u0471]\"",
        "STRING[0,22](5b,d5,a8,e2,8b,a9,d1,b1,5d)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* --------------------- string utf-16 tests ---------------------- */
    /* tests the codepoints (base 10) 77 65536 78 65536 79 (the first, middle and last are single characters ('M', 'N' and 'O'), the other two are surrogate pairs) */
    /* utf-16 encoding is 004d d800 dc00 004e d814 dc00 004f */
    /* expects bytes 4d f0 90 80 80 4e f0 95 80 80 4f */

    /* surrogate pairs continuous, mixed */
    CHJSON_TEST_Print_And_Compare(
        "\"[\\u004D\\ud800\\udc00\\u004e\\ud814\\udc00\\u004F]\"",
        "STRING[0,46](5b,4d,f0,90,80,80,4e,f0,95,80,80,4f,5d)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );


    /* surrogate pairs seperated by spaces (intact pairs) */
    CHJSON_TEST_Print_And_Compare(
        "\"[\\u004D \\ud800\\udc00 \\u004e \\ud814\\udc00 \\u004F]\"",
        "STRING[0,50](5b,4d,20,f0,90,80,80,20,4e,20,f0,95,80,80,20,4f,5d)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* surrogate pairs seperated by spaces (seperated pairs) */
    CHJSON_TEST_Print_And_Compare(
        "\"[\\u004D\\ud800 \\udc00\\u004e\\ud814 \\udc00\\u004F]\"",
        "STRING[0,48](5b,4d,ed,a0,80,ed,a0,80,20,ed,b0,80,4e,ed,a0,94,ed,a0,94,20,ed,b0,80,4f,5d)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* reverse surrogate pairs */
    CHJSON_TEST_Print_And_Compare(
        "\"[\\u004D\\udc00\\ud800\\u004e\\udc00\\ud814\\u004F]\"",
        "STRING[0,46](5b,4d,f0,90,80,80,4e,f0,95,80,80,4f,5d)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* ----------------------------------------------------- */

    /* unfinished number */
    CHJSON_TEST_Print_And_Compare(
        " [67.64e+,6.6e10] ",
        "BRACKET_OPEN[1,1] INVALID[2,9,7](IN) INVALID[9,9,1](UC) NUMBER[10,6](DEC,SCI:6.6e10) BRACKET_CLOSE[16,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid relaxed mode object */
    CHJSON_TEST_Print_And_Compare(
        " {\"key1\": 'hi', key2:+1.3e10,}",
        "CURLY_BRACE_OPEN[1,1] STRING[2,6](6b,65,79,31) COLON[8,1] STRING[10,4](68,69) COMMA[14,1] ID[16,4](key2) COLON[20,1] NUMBER[21,7](DEC,SCI:+1.3e10) COMMA[28,1] CURLY_BRACE_CLOSE[29,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid strict mode numbers */
    CHJSON_TEST_Print_And_Compare(
        "0 1 20 0.3 4.0 5.0e5",
        "NUMBER[0,1](INT:0) NUMBER[2,1](INT:1) NUMBER[4,2](INT:20) NUMBER[7,3](DEC:0.3) NUMBER[11,3](INT,DEC:4.0) NUMBER[15,5](INT,DEC,SCI:5.0e5)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid strict mode numbers, but valid relaxed mode */
    CHJSON_TEST_Print_And_Compare(
        "00 -01 +02 3. . .4 5.e5 .e6 0x78 0X9a 0xBc inf nan Inf NaN",
        "NUMBER[0,1](INT:0) NUMBER[1,1](INT:0) NUMBER[3,2](INT:-0) NUMBER[5,1](INT:1) INVALID[7,7,1](UC) NUMBER[8,1](INT:0) NUMBER[9,1](INT:2) INVALID[11,13,2](IN) INVALID[14,14,1](UC) INVALID[16,16,1](UC) NUMBER[17,1](INT:4) INVALID[19,21,2](IN) INVALID[21,21,1](UC) NUMBER[22,1](INT:5) INVALID[24,24,1](UC) INVALID[25,25,1](UC) NUMBER[26,1](INT:6) NUMBER[28,1](INT:0) INVALID[29,29,1](UC) NUMBER[30,2](INT:78) NUMBER[33,1](INT:0) INVALID[34,34,1](UC) NUMBER[35,1](INT:9) INVALID[36,36,1](UC) NUMBER[38,1](INT:0) INVALID[39,39,1](UC) INVALID[40,40,1](UC) INVALID[41,41,1](UC) INVALID[43,43,1](UC) INVALID[44,45,2](UC) INVALID[45,46,2](UC) INVALID[47,48,2](UC) INVALID[48,48,1](UC) INVALID[49,50,2](UC) INVALID[51,51,1](UC) INVALID[52,53,2](UC) INVALID[53,54,2](UC) INVALID[55,55,1](UC) INVALID[56,56,1](UC) INVALID[57,57,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "00 -01 +02 3. . .4 5.e5 .e6 0x78 0X9a 0xBc inf nan Inf NaN",
        "NUMBER[0,2](INT:00) NUMBER[3,3](INT:-01) NUMBER[7,3](INT:+02) NUMBER[11,2](INT,DEC:3.) NUMBER[14,1](INT,DEC:.) NUMBER[16,2](DEC:.4) NUMBER[19,4](INT,DEC,SCI:5.e5) NUMBER[24,3](INT,DEC,SCI:.e6) NUMBER[28,4](HEX:0x78) NUMBER[33,4](HEX:0X9a) NUMBER[38,4](HEX:0xBc) NUMBER[43,3](INF) NUMBER[47,3](NAN) NUMBER[51,3](INF) NUMBER[55,3](NAN)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* test relaxed value as first element of list */
    CHJSON_TEST_Print_And_Compare(
        "[inf]",
        "BRACKET_OPEN[0,1] NUMBER[1,3](INF) BRACKET_CLOSE[4,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_RELAXED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* ----------------------------------------------------- */

    /* valid extension */
    CHJSON_TEST_Print_And_Compare(
        "{id:5,handle:${abc-def}}",
        "CURLY_BRACE_OPEN[0,1] ID[1,2](id) COLON[3,1] NUMBER[4,1](INT:5) COMMA[5,1] ID[6,6](handle) COLON[12,1] EXTENSION[13,10](abc-def) CURLY_BRACE_CLOSE[23,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_EXTENDED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid extension - error inside definition */
    CHJSON_TEST_Print_And_Compare(
        "{id:5,handle:${abc -def}, id2:5}",
        "CURLY_BRACE_OPEN[0,1] ID[1,2](id) COLON[3,1] NUMBER[4,1](INT:5) COMMA[5,1] ID[6,6](handle) COLON[12,1] INVALID[13,18,10](MXV) INVALID[24,24,1](UC) INVALID[26,27,2](UC) INVALID[27,27,1](UC) NUMBER[28,1](INT:2) INVALID[29,29,1](UC) INVALID[30,30,1](UC) CURLY_BRACE_CLOSE[31,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_EXTENDED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid extension - error outside definition */
    CHJSON_TEST_Print_And_Compare(
        "{id:5,handle:$ {abc-def}, id2:5}",
        "CURLY_BRACE_OPEN[0,1] ID[1,2](id) COLON[3,1] NUMBER[4,1](INT:5) COMMA[5,1] ID[6,6](handle) COLON[12,1] INVALID[13,14,1](MXV) CURLY_BRACE_OPEN[15,1] ID[16,3](abc) INVALID[19,19,1](UC) INVALID[20,20,1](UC) INVALID[21,21,1](UC) INVALID[22,22,1](UC) INVALID[23,23,1](UC) INVALID[24,24,1](UC) INVALID[26,26,1](UC) INVALID[27,27,1](UC) INVALID[28,28,1](UC) COLON[29,1] NUMBER[30,1](INT:5) CURLY_BRACE_CLOSE[31,1] INVALID[32,32,0](ID)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_EXTENDED, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* ----------------------------------------------------- */

    /* valid list with compositional symbols */
    CHJSON_TEST_Print_And_Compare(
        "[1, @2, &3, ~, ~^4, ^~, !]",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:1) COMMA[2,1] OVERRIDE[4,1] NUMBER[5,1](INT:2) COMMA[6,1] MERGE[8,1] NUMBER[9,1](INT:3) COMMA[10,1] REVERSE[12,1] COMMA[13,1] REVERSE[15,1] INSERT[16,1] NUMBER[17,1](INT:4) COMMA[18,1] INSERT[20,1] REVERSE[21,1] COMMA[22,1] DELETE[24,1] BRACKET_CLOSE[25,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid dict with compositional symbols */
    CHJSON_TEST_Print_And_Compare(
        "{p1:@'v1', p2:~&'v2', p3:~, p4:^~, p5:!}",
        "CURLY_BRACE_OPEN[0,1] ID[1,2](p1) COLON[3,1] OVERRIDE[4,1] STRING[5,4](76,31) COMMA[9,1] ID[11,2](p2) COLON[13,1] REVERSE[14,1] MERGE[15,1] STRING[16,4](76,32) COMMA[20,1] ID[22,2](p3) COLON[24,1] REVERSE[25,1] COMMA[26,1] ID[28,2](p4) COLON[30,1] INSERT[31,1] REVERSE[32,1] COMMA[33,1] ID[35,2](p5) COLON[37,1] DELETE[38,1] CURLY_BRACE_CLOSE[39,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid list with stand-alone reverse symbols */
    CHJSON_TEST_Print_And_Compare(
        "[&1, ~ ][~][5]",
        "BRACKET_OPEN[0,1] MERGE[1,1] NUMBER[2,1](INT:1) COMMA[3,1] REVERSE[5,1] BRACKET_CLOSE[7,1] BRACKET_OPEN[8,1] REVERSE[9,1] BRACKET_CLOSE[10,1] BRACKET_OPEN[11,1] NUMBER[12,1](INT:5) BRACKET_CLOSE[13,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid dict with stand-alone reverse symbols */
    CHJSON_TEST_Print_And_Compare(
        "{}{i1:&~}{i2:~,i3:~&5}",
        "CURLY_BRACE_OPEN[0,1] CURLY_BRACE_CLOSE[1,1] CURLY_BRACE_OPEN[2,1] ID[3,2](i1) COLON[5,1] MERGE[6,1] REVERSE[7,1] CURLY_BRACE_CLOSE[8,1] CURLY_BRACE_OPEN[9,1] ID[10,2](i2) COLON[12,1] REVERSE[13,1] COMMA[14,1] ID[15,2](i3) COLON[17,1] REVERSE[18,1] MERGE[19,1] NUMBER[20,1](INT:5) CURLY_BRACE_CLOSE[21,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid merge operator without value */
    CHJSON_TEST_Print_And_Compare(
        "[&,1,]",
        "BRACKET_OPEN[0,1] MERGE[1,1] INVALID[2,2,1](UC) NUMBER[3,1](INT:1) COMMA[4,1] BRACKET_CLOSE[5,1] INVALID[6,6,0](IL)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid sequence of merge-reverse-value */
    CHJSON_TEST_Print_And_Compare(
        "[&1,&~5]",
        "BRACKET_OPEN[0,1] MERGE[1,1] NUMBER[2,1](INT:1) COMMA[3,1] MERGE[4,1] REVERSE[5,1] INVALID[6,6,1](UC) BRACKET_CLOSE[7,1]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* ------------------- CTBL -------------------*/

    /* basic element tag syntax forms */
    CHJSON_TEST_Print_And_Compare(
        "[] [id|] [tag] [?index] [id|tag] [id|?index] [id|tag?index]",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_ELEMENT_OPEN[3,1] CTBL_ID[4,2](id) CTBL_BAR[6,1] CTBL_ELEMENT_CLOSE[7,1] CTBL_ELEMENT_OPEN[9,1] CTBL_ID[10,3](tag) CTBL_ELEMENT_CLOSE[13,1] CTBL_ELEMENT_OPEN[15,1] CTBL_QM[16,1] CTBL_ID[17,5](index) CTBL_ELEMENT_CLOSE[22,1] CTBL_ELEMENT_OPEN[24,1] CTBL_ID[25,2](id) CTBL_BAR[27,1] CTBL_ID[28,3](tag) CTBL_ELEMENT_CLOSE[31,1] CTBL_ELEMENT_OPEN[33,1] CTBL_ID[34,2](id) CTBL_BAR[36,1] CTBL_QM[37,1] CTBL_ID[38,5](index) CTBL_ELEMENT_CLOSE[43,1] CTBL_ELEMENT_OPEN[45,1] CTBL_ID[46,2](id) CTBL_BAR[48,1] CTBL_ID[49,3](tag) CTBL_QM[52,1] CTBL_ID[53,5](index) CTBL_ELEMENT_CLOSE[58,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "[id| t1:t2?i1 i2]",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,2](id) CTBL_BAR[3,1] CTBL_ID[5,2](t1) CTBL_COLON[7,1] CTBL_ID[8,2](t2) CTBL_QM[10,1] CTBL_ID[11,2](i1) CTBL_ID[14,2](i2) CTBL_ELEMENT_CLOSE[16,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "[[a]]([<~?:6~>t1:t2?i1 i2])",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_ELEMENT_OPEN[6,1] CTBL_LT[7,1] CTBL_REVERSE[8,1] CTBL_QM[9,1] CTBL_COLON[10,1] CTBL_NUMBER[11,1](6) CTBL_REVERSE[12,1] CTBL_GT[13,1] CTBL_ID[14,2](t1) CTBL_COLON[16,1] CTBL_ID[17,2](t2) CTBL_QM[19,1] CTBL_ID[20,2](i1) CTBL_ID[23,2](i2) CTBL_ELEMENT_CLOSE[25,1] CTBL_PAREN_CLOSE[26,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "[asd:ds : ds?id]{i:5}([i]{}([y]))",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,3](asd) CTBL_COLON[4,1] CTBL_ID[5,2](ds) CTBL_COLON[8,1] CTBL_ID[10,2](ds) CTBL_QM[12,1] CTBL_ID[13,2](id) CTBL_ELEMENT_CLOSE[15,1] CURLY_BRACE_OPEN[16,1] ID[17,1](i) COLON[18,1] NUMBER[19,1](INT:5) CURLY_BRACE_CLOSE[20,1] CTBL_PAREN_OPEN[21,1] CTBL_ELEMENT_OPEN[22,1] CTBL_ID[23,1](i) CTBL_ELEMENT_CLOSE[24,1] CURLY_BRACE_OPEN[25,1] CURLY_BRACE_CLOSE[26,1] CTBL_PAREN_OPEN[27,1] CTBL_ELEMENT_OPEN[28,1] CTBL_ID[29,1](y) CTBL_ELEMENT_CLOSE[30,1] CTBL_PAREN_CLOSE[31,1] CTBL_PAREN_CLOSE[32,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* element tag variations */
    CHJSON_TEST_Print_And_Compare(
        "[[a]]([][<>][a-b:c-d][ a : b ? c d][<>a:b ? c])",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_ELEMENT_OPEN[6,1] CTBL_ELEMENT_CLOSE[7,1] CTBL_ELEMENT_OPEN[8,1] CTBL_LT[9,1] CTBL_GT[10,1] CTBL_ELEMENT_CLOSE[11,1] CTBL_ELEMENT_OPEN[12,1] CTBL_ID[13,3](a-b) CTBL_COLON[16,1] CTBL_ID[17,3](c-d) CTBL_ELEMENT_CLOSE[20,1] CTBL_ELEMENT_OPEN[21,1] CTBL_ID[23,1](a) CTBL_COLON[25,1] CTBL_ID[27,1](b) CTBL_QM[29,1] CTBL_ID[31,1](c) CTBL_ID[33,1](d) CTBL_ELEMENT_CLOSE[34,1] CTBL_ELEMENT_OPEN[35,1] CTBL_LT[36,1] CTBL_GT[37,1] CTBL_ID[38,1](a) CTBL_COLON[39,1] CTBL_ID[40,1](b) CTBL_QM[42,1] CTBL_ID[44,1](c) CTBL_ELEMENT_CLOSE[45,1] CTBL_PAREN_CLOSE[46,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* element definition tag variations */
    CHJSON_TEST_Print_And_Compare(
        "[[ a ]] [[a:b ? c]]",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[3,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[5,2] CTBL_ELEMENT_DEFINITION_OPEN[8,2] CTBL_ID[10,1](a) CTBL_COLON[11,1] CTBL_ID[12,1](b) CTBL_QM[14,1] CTBL_ID[16,1](c) CTBL_ELEMENT_DEFINITION_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid empty element definition tag */
    CHJSON_TEST_Print_And_Compare(
        "[[]]",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] INVALID[2,2,1](UC) INVALID[3,3,1](UC) INVALID[4,4,0](IDT)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid seperated brackets element definition tag */
    CHJSON_TEST_Print_And_Compare(
        "[[a] ]",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) INVALID[3,4,1](ITC) INVALID[5,6,1](ITC) INVALID[6,6,0](IDT)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "[ [a]]",
        "CTBL_ELEMENT_OPEN[0,1] INVALID[2,2,1](UC) CTBL_ID[3,1](a) CTBL_ELEMENT_CLOSE[4,1] INVALID[5,5,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* -------- placeholders --------- */
    /* valid stand-alone placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<><~><1><~2><1:2><~1:2><1:2~><~1:2~><!><!1><!~2><!1:2><!~1:2>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_GT[7,1] CTBL_LT[8,1] CTBL_REVERSE[9,1] CTBL_GT[10,1] CTBL_LT[11,1] CTBL_NUMBER[12,1](1) CTBL_GT[13,1] CTBL_LT[14,1] CTBL_REVERSE[15,1] CTBL_NUMBER[16,1](2) CTBL_GT[17,1] CTBL_LT[18,1] CTBL_NUMBER[19,1](1) CTBL_COLON[20,1] CTBL_NUMBER[21,1](2) CTBL_GT[22,1] CTBL_LT[23,1] CTBL_REVERSE[24,1] CTBL_NUMBER[25,1](1) CTBL_COLON[26,1] CTBL_NUMBER[27,1](2) CTBL_GT[28,1] CTBL_LT[29,1] CTBL_NUMBER[30,1](1) CTBL_COLON[31,1] CTBL_NUMBER[32,1](2) CTBL_REVERSE[33,1] CTBL_GT[34,1] CTBL_LT[35,1] CTBL_REVERSE[36,1] CTBL_NUMBER[37,1](1) CTBL_COLON[38,1] CTBL_NUMBER[39,1](2) CTBL_REVERSE[40,1] CTBL_GT[41,1] CTBL_LT[42,1] CTBL_EXCLUDE[43,1] CTBL_GT[44,1] CTBL_LT[45,1] CTBL_EXCLUDE[46,1] CTBL_NUMBER[47,1](1) CTBL_GT[48,1] CTBL_LT[49,1] CTBL_EXCLUDE[50,1] CTBL_REVERSE[51,1] CTBL_NUMBER[52,1](2) CTBL_GT[53,1] CTBL_LT[54,1] CTBL_EXCLUDE[55,1] CTBL_NUMBER[56,1](1) CTBL_COLON[57,1] CTBL_NUMBER[58,1](2) CTBL_GT[59,1] CTBL_LT[60,1] CTBL_EXCLUDE[61,1] CTBL_REVERSE[62,1] CTBL_NUMBER[63,1](1) CTBL_COLON[64,1] CTBL_NUMBER[65,1](2) CTBL_GT[66,1] CTBL_PAREN_CLOSE[67,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* more valid stand-alone placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<-1><-1:-2><?:4><5:?><~?:?~>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_NUMBER[7,2](-1) CTBL_GT[9,1] CTBL_LT[10,1] CTBL_NUMBER[11,2](-1) CTBL_COLON[13,1] CTBL_NUMBER[14,2](-2) CTBL_GT[16,1] CTBL_LT[17,1] CTBL_QM[18,1] CTBL_COLON[19,1] CTBL_NUMBER[20,1](4) CTBL_GT[21,1] CTBL_LT[22,1] CTBL_NUMBER[23,1](5) CTBL_COLON[24,1] CTBL_QM[25,1] CTBL_GT[26,1] CTBL_LT[27,1] CTBL_REVERSE[28,1] CTBL_QM[29,1] CTBL_COLON[30,1] CTBL_QM[31,1] CTBL_REVERSE[32,1] CTBL_GT[33,1] CTBL_PAREN_CLOSE[34,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* valid element placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[[a]]([<~1:2~>a][<>a])",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_ELEMENT_OPEN[6,1] CTBL_LT[7,1] CTBL_REVERSE[8,1] CTBL_NUMBER[9,1](1) CTBL_COLON[10,1] CTBL_NUMBER[11,1](2) CTBL_REVERSE[12,1] CTBL_GT[13,1] CTBL_ID[14,1](a) CTBL_ELEMENT_CLOSE[15,1] CTBL_ELEMENT_OPEN[16,1] CTBL_LT[17,1] CTBL_GT[18,1] CTBL_ID[19,1](a) CTBL_ELEMENT_CLOSE[20,1] CTBL_PAREN_CLOSE[21,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incorrectly specified placeholder in element definition */
    CHJSON_TEST_Print_And_Compare(
        "[[<>a]]",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] INVALID[2,2,1](UC) INVALID[3,3,1](UC) CTBL_ID[4,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[5,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid exclude symbol in element placeholder */
    CHJSON_TEST_Print_And_Compare(
        "[[a]]([<!5>])",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_ELEMENT_OPEN[6,1] CTBL_LT[7,1] INVALID[8,8,1](UC) CTBL_NUMBER[9,1](5) CTBL_GT[10,1] CTBL_ELEMENT_CLOSE[11,1] CTBL_PAREN_CLOSE[12,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid reverse and exclude */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<~!5>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_REVERSE[7,1] INVALID[8,8,1](UC) CTBL_NUMBER[9,1](5) CTBL_GT[10,1] CTBL_PAREN_CLOSE[11,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid exclude and reverse */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<!1:2~>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_EXCLUDE[7,1] CTBL_NUMBER[8,1](1) CTBL_COLON[9,1] CTBL_NUMBER[10,1](2) INVALID[11,11,1](UC) CTBL_GT[12,1] CTBL_PAREN_CLOSE[13,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid colon before number */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<:5>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] INVALID[7,7,1](UC) CTBL_NUMBER[8,1](5) CTBL_GT[9,1] CTBL_PAREN_CLOSE[10,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid colon without follow-up */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<5:>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_NUMBER[7,1](5) CTBL_COLON[8,1] INVALID[9,9,1](UC) INVALID[10,10,1](UC) INVALID[11,11,0](IP)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid double reverse on single index */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<~1~>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_REVERSE[7,1] CTBL_NUMBER[8,1](1) INVALID[9,9,1](UC) CTBL_GT[10,1] CTBL_PAREN_CLOSE[11,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid double reverse */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<~~>)",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_REVERSE[7,1] INVALID[8,8,1](UC) CTBL_GT[9,1] CTBL_PAREN_CLOSE[10,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* -------------- placeholders and IDs on instances and under definitions --------------- */
    /* valid element placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[[a]](<>[<>] (<>[<>] (<>[<>])))",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[5,1] CTBL_LT[6,1] CTBL_GT[7,1] CTBL_ELEMENT_OPEN[8,1] CTBL_LT[9,1] CTBL_GT[10,1] CTBL_ELEMENT_CLOSE[11,1] CTBL_PAREN_OPEN[13,1] CTBL_LT[14,1] CTBL_GT[15,1] CTBL_ELEMENT_OPEN[16,1] CTBL_LT[17,1] CTBL_GT[18,1] CTBL_ELEMENT_CLOSE[19,1] CTBL_PAREN_OPEN[21,1] CTBL_LT[22,1] CTBL_GT[23,1] CTBL_ELEMENT_OPEN[24,1] CTBL_LT[25,1] CTBL_GT[26,1] CTBL_ELEMENT_CLOSE[27,1] CTBL_PAREN_CLOSE[28,1] CTBL_PAREN_CLOSE[29,1] CTBL_PAREN_CLOSE[30,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid placeholder under instance element */
    CHJSON_TEST_Print_And_Compare(
        "[] ([] ([] (<>)))",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[3,1] CTBL_ELEMENT_OPEN[4,1] CTBL_ELEMENT_CLOSE[5,1] CTBL_PAREN_OPEN[7,1] CTBL_ELEMENT_OPEN[8,1] CTBL_ELEMENT_CLOSE[9,1] CTBL_PAREN_OPEN[11,1] INVALID[12,12,1](UC) INVALID[13,13,1](UC) CTBL_PAREN_CLOSE[14,1] CTBL_PAREN_CLOSE[15,1] CTBL_PAREN_CLOSE[16,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* element with ID deep in instance */
    CHJSON_TEST_Print_And_Compare(
        "[] ([] ([] ([a|i])))",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[3,1] CTBL_ELEMENT_OPEN[4,1] CTBL_ELEMENT_CLOSE[5,1] CTBL_PAREN_OPEN[7,1] CTBL_ELEMENT_OPEN[8,1] CTBL_ELEMENT_CLOSE[9,1] CTBL_PAREN_OPEN[11,1] CTBL_ELEMENT_OPEN[12,1] CTBL_ID[13,1](a) CTBL_BAR[14,1] CTBL_ID[15,1](i) CTBL_ELEMENT_CLOSE[16,1] CTBL_PAREN_CLOSE[17,1] CTBL_PAREN_CLOSE[18,1] CTBL_PAREN_CLOSE[19,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* element with ID deep in definition */
    CHJSON_TEST_Print_And_Compare(
        "[[a]] ([] ([] ([a|i])))",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[6,1] CTBL_ELEMENT_OPEN[7,1] CTBL_ELEMENT_CLOSE[8,1] CTBL_PAREN_OPEN[10,1] CTBL_ELEMENT_OPEN[11,1] CTBL_ELEMENT_CLOSE[12,1] CTBL_PAREN_OPEN[14,1] CTBL_ELEMENT_OPEN[15,1] CTBL_ID[16,1](a) INVALID[17,17,1](UC) INVALID[18,18,1](UC) CTBL_ELEMENT_CLOSE[19,1] CTBL_PAREN_CLOSE[20,1] CTBL_PAREN_CLOSE[21,1] CTBL_PAREN_CLOSE[22,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* element with definition with placeholder, but ID deep in instance */
    CHJSON_TEST_Print_And_Compare(
        "[] ([[a]](<>) [] ([] ([a|i])))",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[3,1] CTBL_ELEMENT_DEFINITION_OPEN[4,2] CTBL_ID[6,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[7,2] CTBL_PAREN_OPEN[9,1] CTBL_LT[10,1] CTBL_GT[11,1] CTBL_PAREN_CLOSE[12,1] CTBL_ELEMENT_OPEN[14,1] CTBL_ELEMENT_CLOSE[15,1] CTBL_PAREN_OPEN[17,1] CTBL_ELEMENT_OPEN[18,1] CTBL_ELEMENT_CLOSE[19,1] CTBL_PAREN_OPEN[21,1] CTBL_ELEMENT_OPEN[22,1] CTBL_ID[23,1](a) CTBL_BAR[24,1] CTBL_ID[25,1](i) CTBL_ELEMENT_CLOSE[26,1] CTBL_PAREN_CLOSE[27,1] CTBL_PAREN_CLOSE[28,1] CTBL_PAREN_CLOSE[29,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid element with definition with ID, and placeholder deep in instance */
    CHJSON_TEST_Print_And_Compare(
        "[] ([[a]]([b|c]) [] ([] ([<>i])))",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[3,1] CTBL_ELEMENT_DEFINITION_OPEN[4,2] CTBL_ID[6,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[7,2] CTBL_PAREN_OPEN[9,1] CTBL_ELEMENT_OPEN[10,1] CTBL_ID[11,1](b) INVALID[12,12,1](UC) INVALID[13,13,1](UC) CTBL_ELEMENT_CLOSE[14,1] CTBL_PAREN_CLOSE[15,1] CTBL_ELEMENT_OPEN[17,1] CTBL_ELEMENT_CLOSE[18,1] CTBL_PAREN_OPEN[20,1] CTBL_ELEMENT_OPEN[21,1] CTBL_ELEMENT_CLOSE[22,1] CTBL_PAREN_OPEN[24,1] CTBL_ELEMENT_OPEN[25,1] INVALID[26,26,1](UC) INVALID[27,27,1](UC) CTBL_ID[28,1](i) CTBL_ELEMENT_CLOSE[29,1] CTBL_PAREN_CLOSE[30,1] CTBL_PAREN_CLOSE[31,1] CTBL_PAREN_CLOSE[32,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* -------------- text segments --------------- */
    /* text segment, placement of tildes */
    CHJSON_TEST_Print_And_Compare(
        "(~ab~cd ef~gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,2](61,62) CTBL_TILDE[4,1] CTBL_WORD_PART_EW[5,2](63,64) CTBL_WORD_PART_SW[8,2](65,66) CTBL_TILDE[10,1] CTBL_WORD_PART_EW[11,2](67,68) CTBL_TEXT_CLOSE[13,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ab~cd ef~gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,2](61,62) CTBL_TILDE[4,1] CTBL_WORD_PART_EW[5,2](63,64) CTBL_TEXT_SPACE[7,1] CTBL_WORD_PART_SW[8,2](65,66) CTBL_TILDE[10,1] CTBL_WORD_PART_EW[11,2](67,68) CTBL_TEXT_CLOSE[13,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, placement of tildes */
    CHJSON_TEST_Print_And_Compare(
        "(~hi a~b a~b~c ~ ~h i~ ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[2,2](68,69) CTBL_WORD_PART_SW[5,1](61) CTBL_TILDE[6,1] CTBL_WORD_PART_EW[7,1](62) CTBL_WORD_PART_SW[9,1](61) CTBL_TILDE[10,1] CTBL_WORD_PART[11,1](62) CTBL_TILDE[12,1] CTBL_WORD_PART_EW[13,1](63) CTBL_TILDE_SW_EW[15,1] CTBL_TILDE_SW[17,1] CTBL_WORD_PART_EW[18,1](68) CTBL_WORD_PART_SW[20,1](69) CTBL_TILDE_EW[21,1] CTBL_TEXT_CLOSE[23,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~hi a~b a~b~c ~ ~h i~ ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[2,2](68,69) CTBL_TEXT_SPACE[4,1] CTBL_WORD_PART_SW[5,1](61) CTBL_TILDE[6,1] CTBL_WORD_PART_EW[7,1](62) CTBL_TEXT_SPACE[8,1] CTBL_WORD_PART_SW[9,1](61) CTBL_TILDE[10,1] CTBL_WORD_PART[11,1](62) CTBL_TILDE[12,1] CTBL_WORD_PART_EW[13,1](63) CTBL_TEXT_SPACE[14,1] CTBL_TILDE_SW_EW[15,1] CTBL_TEXT_SPACE[16,1] CTBL_TILDE_SW[17,1] CTBL_WORD_PART_EW[18,1](68) CTBL_TEXT_SPACE[19,1] CTBL_WORD_PART_SW[20,1](69) CTBL_TILDE_EW[21,1] CTBL_TEXT_CLOSE[23,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all , compare_all
    );

    /* text segment, placement of tildes */
    CHJSON_TEST_Print_And_Compare(
        "(~ ~ ~~ ~abc def~ ghi~lmn op~~qr ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[3,1] CTBL_TILDE_SW[5,1] CTBL_TILDE_EW[6,1] CTBL_TILDE_SW[8,1] CTBL_WORD_PART_EW[9,3](61,62,63) CTBL_WORD_PART_SW[13,3](64,65,66) CTBL_TILDE_EW[16,1] CTBL_WORD_PART_SW[18,3](67,68,69) CTBL_TILDE[21,1] CTBL_WORD_PART_EW[22,3](6c,6d,6e) CTBL_WORD_PART_SW[26,2](6f,70) CTBL_TILDE[28,1] CTBL_TILDE[29,1] CTBL_WORD_PART_EW[30,2](71,72) CTBL_TEXT_CLOSE[33,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ ~ ~~ ~abc def~ ghi~lmn op~~qr ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[3,1] CTBL_TEXT_SPACE[4,1] CTBL_TILDE_SW[5,1] CTBL_TILDE_EW[6,1] CTBL_TEXT_SPACE[7,1] CTBL_TILDE_SW[8,1] CTBL_WORD_PART_EW[9,3](61,62,63) CTBL_TEXT_SPACE[12,1] CTBL_WORD_PART_SW[13,3](64,65,66) CTBL_TILDE_EW[16,1] CTBL_TEXT_SPACE[17,1] CTBL_WORD_PART_SW[18,3](67,68,69) CTBL_TILDE[21,1] CTBL_WORD_PART_EW[22,3](6c,6d,6e) CTBL_TEXT_SPACE[25,1] CTBL_WORD_PART_SW[26,2](6f,70) CTBL_TILDE[28,1] CTBL_TILDE[29,1] CTBL_WORD_PART_EW[30,2](71,72) CTBL_TEXT_CLOSE[33,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, placement of tildes */
    CHJSON_TEST_Print_And_Compare(
        "(~~ ~ ~~ ~~~ ~~~~ ~~)(~~~ ~~~)(~~~~ ~~~~)(~a~~ ~~b~)(~~a~ ~b~~)(~~~a b~~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[2,1] CTBL_TILDE_SW_EW[4,1] CTBL_TILDE_SW[6,1] CTBL_TILDE_EW[7,1] CTBL_TILDE_SW[9,1] CTBL_TILDE[10,1] CTBL_TILDE_EW[11,1] CTBL_TILDE_SW[13,1] CTBL_TILDE[14,1] CTBL_TILDE[15,1] CTBL_TILDE_EW[16,1] CTBL_TILDE_SW_EW[18,1] CTBL_TEXT_CLOSE[19,2] CTBL_TEXT_OPEN[21,2] CTBL_TILDE_SW[23,1] CTBL_TILDE_EW[24,1] CTBL_TILDE_SW[26,1] CTBL_TILDE_EW[27,1] CTBL_TEXT_CLOSE[28,2] CTBL_TEXT_OPEN[30,2] CTBL_TILDE_SW[32,1] CTBL_TILDE[33,1] CTBL_TILDE_EW[34,1] CTBL_TILDE_SW[36,1] CTBL_TILDE[37,1] CTBL_TILDE_EW[38,1] CTBL_TEXT_CLOSE[39,2] CTBL_TEXT_OPEN[41,2] CTBL_WORD_PART_SW[43,1](61) CTBL_TILDE[44,1] CTBL_TILDE_EW[45,1] CTBL_TILDE_SW[47,1] CTBL_TILDE[48,1] CTBL_WORD_PART_EW[49,1](62) CTBL_TEXT_CLOSE[50,2] CTBL_TEXT_OPEN[52,2] CTBL_TILDE_SW[54,1] CTBL_WORD_PART[55,1](61) CTBL_TILDE_EW[56,1] CTBL_TILDE_SW[58,1] CTBL_WORD_PART[59,1](62) CTBL_TILDE_EW[60,1] CTBL_TEXT_CLOSE[61,2] CTBL_TEXT_OPEN[63,2] CTBL_TILDE_SW[65,1] CTBL_TILDE[66,1] CTBL_WORD_PART_EW[67,1](61) CTBL_WORD_PART_SW[69,1](62) CTBL_TILDE[70,1] CTBL_TILDE_EW[71,1] CTBL_TEXT_CLOSE[72,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~~ ~ ~~ ~~~ ~~~~ ~~)(~~~ ~~~)(~~~~ ~~~~)(~a~~ ~~b~)(~~a~ ~b~~)(~~~a b~~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[2,1] CTBL_TEXT_SPACE[3,1] CTBL_TILDE_SW_EW[4,1] CTBL_TEXT_SPACE[5,1] CTBL_TILDE_SW[6,1] CTBL_TILDE_EW[7,1] CTBL_TEXT_SPACE[8,1] CTBL_TILDE_SW[9,1] CTBL_TILDE[10,1] CTBL_TILDE_EW[11,1] CTBL_TEXT_SPACE[12,1] CTBL_TILDE_SW[13,1] CTBL_TILDE[14,1] CTBL_TILDE[15,1] CTBL_TILDE_EW[16,1] CTBL_TEXT_SPACE[17,1] CTBL_TILDE_SW_EW[18,1] CTBL_TEXT_CLOSE[19,2] CTBL_TEXT_OPEN[21,2] CTBL_TILDE_SW[23,1] CTBL_TILDE_EW[24,1] CTBL_TEXT_SPACE[25,1] CTBL_TILDE_SW[26,1] CTBL_TILDE_EW[27,1] CTBL_TEXT_CLOSE[28,2] CTBL_TEXT_OPEN[30,2] CTBL_TILDE_SW[32,1] CTBL_TILDE[33,1] CTBL_TILDE_EW[34,1] CTBL_TEXT_SPACE[35,1] CTBL_TILDE_SW[36,1] CTBL_TILDE[37,1] CTBL_TILDE_EW[38,1] CTBL_TEXT_CLOSE[39,2] CTBL_TEXT_OPEN[41,2] CTBL_WORD_PART_SW[43,1](61) CTBL_TILDE[44,1] CTBL_TILDE_EW[45,1] CTBL_TEXT_SPACE[46,1] CTBL_TILDE_SW[47,1] CTBL_TILDE[48,1] CTBL_WORD_PART_EW[49,1](62) CTBL_TEXT_CLOSE[50,2] CTBL_TEXT_OPEN[52,2] CTBL_TILDE_SW[54,1] CTBL_WORD_PART[55,1](61) CTBL_TILDE_EW[56,1] CTBL_TEXT_SPACE[57,1] CTBL_TILDE_SW[58,1] CTBL_WORD_PART[59,1](62) CTBL_TILDE_EW[60,1] CTBL_TEXT_CLOSE[61,2] CTBL_TEXT_OPEN[63,2] CTBL_TILDE_SW[65,1] CTBL_TILDE[66,1] CTBL_WORD_PART_EW[67,1](61) CTBL_TEXT_SPACE[68,1] CTBL_WORD_PART_SW[69,1](62) CTBL_TILDE[70,1] CTBL_TILDE_EW[71,1] CTBL_TEXT_CLOSE[72,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: valid whitespace: at start, before and after part, before and after tilde, between parts, between tildes, after text tilde, after mid part, at end */
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x80W\xE1\x9A\x80 \xE1\x9A\x80~\xE1\x9A\x80 W\xE1\x9A\x80W ~\xE1\x9A\x80~ W~\xE1\x9A\x80~ ~W\xE1\x9A\x80W \xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[5,1](57) CTBL_TILDE_SW_EW[13,1] CTBL_WORD_PART_SW_EW[18,1](57) CTBL_WORD_PART_SW_EW[22,1](57) CTBL_TILDE_SW_EW[24,1] CTBL_TILDE_SW_EW[28,1] CTBL_WORD_PART_SW[30,1](57) CTBL_TILDE_EW[31,1] CTBL_TILDE_SW_EW[35,1] CTBL_TILDE_SW[37,1] CTBL_WORD_PART_EW[38,1](57) CTBL_WORD_PART_SW_EW[42,1](57) CTBL_TEXT_CLOSE[47,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x80W\xE1\x9A\x80 \xE1\x9A\x80~\xE1\x9A\x80 W\xE1\x9A\x80W ~\xE1\x9A\x80~ W~\xE1\x9A\x80~ ~W\xE1\x9A\x80W \xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[5,1](57) CTBL_TEXT_SPACE[6,7] CTBL_TILDE_SW_EW[13,1] CTBL_TEXT_SPACE[14,4] CTBL_WORD_PART_SW_EW[18,1](57) CTBL_TEXT_SPACE[19,3] CTBL_WORD_PART_SW_EW[22,1](57) CTBL_TEXT_SPACE[23,1] CTBL_TILDE_SW_EW[24,1] CTBL_TEXT_SPACE[25,3] CTBL_TILDE_SW_EW[28,1] CTBL_TEXT_SPACE[29,1] CTBL_WORD_PART_SW[30,1](57) CTBL_TILDE_EW[31,1] CTBL_TEXT_SPACE[32,3] CTBL_TILDE_SW_EW[35,1] CTBL_TEXT_SPACE[36,1] CTBL_TILDE_SW[37,1] CTBL_WORD_PART_EW[38,1](57) CTBL_TEXT_SPACE[39,3] CTBL_WORD_PART_SW_EW[42,1](57) CTBL_TEXT_CLOSE[47,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: broken whitespace: at start, before and after part, before and after tilde, between parts, between tildes, after text tilde, after mid part, at end */
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x87W\xE1\x9A\x87 \xE1\x9A\x87~\xE1\x9A\x87 W\xE1\x9A\x87W ~\xE1\x9A\x87~ W~\xE1\x9A\x87~ ~W\xE1\x9A\x87W \xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[2,7](e1,9a,87,57,e1,9a,87) CTBL_WORD_PART_SW[10,3](e1,9a,87) CTBL_TILDE[13,1] CTBL_WORD_PART_EW[14,3](e1,9a,87) CTBL_WORD_PART_SW_EW[18,5](57,e1,9a,87,57) CTBL_TILDE_SW[24,1] CTBL_WORD_PART[25,3](e1,9a,87) CTBL_TILDE_EW[28,1] CTBL_WORD_PART_SW[30,1](57) CTBL_TILDE[31,1] CTBL_WORD_PART[32,3](e1,9a,87) CTBL_TILDE_EW[35,1] CTBL_TILDE_SW[37,1] CTBL_WORD_PART_EW[38,5](57,e1,9a,87,57) CTBL_WORD_PART_SW_EW[44,3](e1,9a,87) CTBL_TEXT_CLOSE[47,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x87W\xE1\x9A\x87 \xE1\x9A\x87~\xE1\x9A\x87 W\xE1\x9A\x87W ~\xE1\x9A\x87~ W~\xE1\x9A\x87~ ~W\xE1\x9A\x87W \xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[2,7](e1,9a,87,57,e1,9a,87) CTBL_TEXT_SPACE[9,1] CTBL_WORD_PART_SW[10,3](e1,9a,87) CTBL_TILDE[13,1] CTBL_WORD_PART_EW[14,3](e1,9a,87) CTBL_TEXT_SPACE[17,1] CTBL_WORD_PART_SW_EW[18,5](57,e1,9a,87,57) CTBL_TEXT_SPACE[23,1] CTBL_TILDE_SW[24,1] CTBL_WORD_PART[25,3](e1,9a,87) CTBL_TILDE_EW[28,1] CTBL_TEXT_SPACE[29,1] CTBL_WORD_PART_SW[30,1](57) CTBL_TILDE[31,1] CTBL_WORD_PART[32,3](e1,9a,87) CTBL_TILDE_EW[35,1] CTBL_TEXT_SPACE[36,1] CTBL_TILDE_SW[37,1] CTBL_WORD_PART_EW[38,5](57,e1,9a,87,57) CTBL_TEXT_SPACE[43,1] CTBL_WORD_PART_SW_EW[44,3](e1,9a,87) CTBL_TEXT_CLOSE[47,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: valid whitespace between word tilde and end, valid whitespace between 2 word tildes and end */
    CHJSON_TEST_Print_And_Compare(
        "(~W~\xE1\x9A\x80~)(~W~~\xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,1](57) CTBL_TILDE_EW[3,1] CTBL_TEXT_CLOSE[7,2] CTBL_TEXT_OPEN[9,2] CTBL_WORD_PART_SW[11,1](57) CTBL_TILDE[12,1] CTBL_TILDE_EW[13,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~W~\xE1\x9A\x80~)(~W~~\xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,1](57) CTBL_TILDE_EW[3,1] CTBL_TEXT_CLOSE[7,2] CTBL_TEXT_OPEN[9,2] CTBL_WORD_PART_SW[11,1](57) CTBL_TILDE[12,1] CTBL_TILDE_EW[13,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: broken whitespace between word tilde and end, broken whitespace between 2 word tildes and end */
    CHJSON_TEST_Print_And_Compare(
        "(~W~\xE1\x9A\x87~)(~W~~\xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,1](57) CTBL_TILDE[3,1] CTBL_WORD_PART_EW[4,3](e1,9a,87) CTBL_TEXT_CLOSE[7,2] CTBL_TEXT_OPEN[9,2] CTBL_WORD_PART_SW[11,1](57) CTBL_TILDE[12,1] CTBL_TILDE[13,1] CTBL_WORD_PART_EW[14,3](e1,9a,87) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~W~\xE1\x9A\x87~)(~W~~\xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,1](57) CTBL_TILDE[3,1] CTBL_WORD_PART_EW[4,3](e1,9a,87) CTBL_TEXT_CLOSE[7,2] CTBL_TEXT_OPEN[9,2] CTBL_WORD_PART_SW[11,1](57) CTBL_TILDE[12,1] CTBL_TILDE[13,1] CTBL_WORD_PART_EW[14,3](e1,9a,87) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: valid whitespace after end text tilde, broken whitespace after text tilde */
    CHJSON_TEST_Print_And_Compare(
        "(~ab~\xE1\x9A\x80 cd~\xE1\x9A\x87gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,2](61,62) CTBL_TILDE_EW[4,1] CTBL_WORD_PART_SW[9,2](63,64) CTBL_TILDE[11,1] CTBL_WORD_PART_EW[12,5](e1,9a,87,67,68) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ab~\xE1\x9A\x80 cd~\xE1\x9A\x87gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,2](61,62) CTBL_TILDE_EW[4,1] CTBL_TEXT_SPACE[5,4] CTBL_WORD_PART_SW[9,2](63,64) CTBL_TILDE[11,1] CTBL_WORD_PART_EW[12,5](e1,9a,87,67,68) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: broken whitespace between part and tilde, valid whitespace between text tilde and part */
    CHJSON_TEST_Print_And_Compare(
        "(~ab\xE1\x9A\x87~ cd~\xE1\x9A\x80gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](61,62,e1,9a,87) CTBL_TILDE_EW[7,1] CTBL_WORD_PART_SW[9,2](63,64) CTBL_TILDE_EW[11,1] CTBL_WORD_PART_SW_EW[15,2](67,68) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ab\xE1\x9A\x87~ cd~\xE1\x9A\x80gh~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](61,62,e1,9a,87) CTBL_TILDE_EW[7,1] CTBL_TEXT_SPACE[8,1] CTBL_WORD_PART_SW[9,2](63,64) CTBL_TILDE_EW[11,1] CTBL_TEXT_SPACE[12,3] CTBL_WORD_PART_SW_EW[15,2](67,68) CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: broken whitespace at start before part, valid whitespace after text tilde, broken whitespace before part, broken whitespace after text tidle and before end */
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x87gh~\xE1\x9A\x80 \xE1\x9A\x87ij~\xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](e1,9a,87,67,68) CTBL_TILDE_EW[7,1] CTBL_WORD_PART_SW[12,5](e1,9a,87,69,6a) CTBL_TILDE[17,1] CTBL_WORD_PART_EW[18,3](e1,9a,87) CTBL_TEXT_CLOSE[21,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~\xE1\x9A\x87gh~\xE1\x9A\x80 \xE1\x9A\x87ij~\xE1\x9A\x87~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](e1,9a,87,67,68) CTBL_TILDE_EW[7,1] CTBL_TEXT_SPACE[8,4] CTBL_WORD_PART_SW[12,5](e1,9a,87,69,6a) CTBL_TILDE[17,1] CTBL_WORD_PART_EW[18,3](e1,9a,87) CTBL_TEXT_CLOSE[21,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: valid whitespace after tidle, between tidles, between text tidle and end */
    CHJSON_TEST_Print_And_Compare(
        "(~~\xE1\x9A\x80~ ~\xE1\x9A\x80~ij~\xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[2,1] CTBL_TILDE_SW_EW[6,1] CTBL_TILDE_SW_EW[8,1] CTBL_TILDE_SW[12,1] CTBL_WORD_PART[13,2](69,6a) CTBL_TILDE_EW[15,1] CTBL_TEXT_CLOSE[19,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~~\xE1\x9A\x80~ ~\xE1\x9A\x80~ij~\xE1\x9A\x80~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[2,1] CTBL_TEXT_SPACE[3,3] CTBL_TILDE_SW_EW[6,1] CTBL_TEXT_SPACE[7,1] CTBL_TILDE_SW_EW[8,1] CTBL_TEXT_SPACE[9,3] CTBL_TILDE_SW[12,1] CTBL_WORD_PART[13,2](69,6a) CTBL_TILDE_EW[15,1] CTBL_TEXT_CLOSE[19,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, valid and broken whitespaces: broken whitespace after between strings, between string and end tilde */
    CHJSON_TEST_Print_And_Compare(
        "(~'ab'\xE1\x9A\x87'cd'\xE1\x9A\x87~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,14](61,62,e1,9a,87,63,64,e1,9a,87) CTBL_TILDE_EW[16,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~'ab'\xE1\x9A\x87'cd'\xE1\x9A\x87~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,14](61,62,e1,9a,87,63,64,e1,9a,87) CTBL_TILDE_EW[16,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, strings: string at start, string between part and end */
    CHJSON_TEST_Print_And_Compare(
        "(~'ab'c~ ~d\"ef\"~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](61,62,63) CTBL_TILDE_EW[7,1] CTBL_TILDE_SW[9,1] CTBL_WORD_PART_EW[10,5](64,65,66) CTBL_TEXT_CLOSE[15,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~'ab'c~ ~d\"ef\"~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[2,5](61,62,63) CTBL_TILDE_EW[7,1] CTBL_TEXT_SPACE[8,1] CTBL_TILDE_SW[9,1] CTBL_WORD_PART_EW[10,5](64,65,66) CTBL_TEXT_CLOSE[15,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, strings: consecutive strings, single character strings, empty string */
    CHJSON_TEST_Print_And_Compare(
        "(~ ~ ~abc\"hi\"\"rt\" 'a'de'\"'f~ a~''~b ghi~lmn ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[3,1] CTBL_TILDE_SW[5,1] CTBL_WORD_PART_EW[6,11](61,62,63,68,69,72,74) CTBL_WORD_PART_SW[18,9](61,64,65,22,66) CTBL_TILDE_EW[27,1] CTBL_WORD_PART_SW[29,1](61) CTBL_TILDE[30,1] CTBL_WORD_PART[31,2]() CTBL_TILDE[33,1] CTBL_WORD_PART_EW[34,1](62) CTBL_WORD_PART_SW[36,3](67,68,69) CTBL_TILDE[39,1] CTBL_WORD_PART_EW[40,3](6c,6d,6e) CTBL_TEXT_CLOSE[44,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ ~ ~abc\"hi\"\"rt\" 'a'de'\"'f~ a~''~b ghi~lmn ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[3,1] CTBL_TEXT_SPACE[4,1] CTBL_TILDE_SW[5,1] CTBL_WORD_PART_EW[6,11](61,62,63,68,69,72,74) CTBL_TEXT_SPACE[17,1] CTBL_WORD_PART_SW[18,9](61,64,65,22,66) CTBL_TILDE_EW[27,1] CTBL_TEXT_SPACE[28,1] CTBL_WORD_PART_SW[29,1](61) CTBL_TILDE[30,1] CTBL_WORD_PART[31,2]() CTBL_TILDE[33,1] CTBL_WORD_PART_EW[34,1](62) CTBL_TEXT_SPACE[35,1] CTBL_WORD_PART_SW[36,3](67,68,69) CTBL_TILDE[39,1] CTBL_WORD_PART_EW[40,3](6c,6d,6e) CTBL_TEXT_CLOSE[44,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, strings: multi-tildes and strings */
    CHJSON_TEST_Print_And_Compare(
        "(~ ~~'hi'~~ 'hi'~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW[3,1] CTBL_TILDE[4,1] CTBL_WORD_PART[5,4](68,69) CTBL_TILDE[9,1] CTBL_TILDE_EW[10,1] CTBL_WORD_PART_SW[12,4](68,69) CTBL_TILDE_EW[16,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ ~~'hi'~~ 'hi'~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW[3,1] CTBL_TILDE[4,1] CTBL_WORD_PART[5,4](68,69) CTBL_TILDE[9,1] CTBL_TILDE_EW[10,1] CTBL_TEXT_SPACE[11,1] CTBL_WORD_PART_SW[12,4](68,69) CTBL_TILDE_EW[16,1] CTBL_TEXT_CLOSE[17,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment, strings: invalid string */
    CHJSON_TEST_Print_And_Compare(
        "(~ abc\"\\u00rt\"~)",
        "CTBL_TEXT_OPEN[0,2] INVALID[3,11,8](IVS) CTBL_WORD_PART_SW_EW[11,3](72,74) CTBL_TEXT_CLOSE[14,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );
    CHJSON_TEST_Print_And_Compare(
        "(~ abc\"\\u00rt\"~)",
        "CTBL_TEXT_OPEN[0,2] INVALID[3,11,8](IVS) CTBL_WORD_PART_SW_EW[11,3](72,74) CTBL_TEXT_CLOSE[14,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: start and end spaces */
    CHJSON_TEST_Print_And_Compare(
        "(~ a ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](61) CTBL_TEXT_CLOSE[5,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: single character space */
    CHJSON_TEST_Print_And_Compare(
        "(~ a b ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](61) CTBL_TEXT_SPACE[4,1] CTBL_WORD_PART_SW_EW[5,1](62) CTBL_TEXT_CLOSE[7,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: 2 single character spaces */
    CHJSON_TEST_Print_And_Compare(
        "(~ a  b ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](61) CTBL_TEXT_SPACE[4,2] CTBL_WORD_PART_SW_EW[6,1](62) CTBL_TEXT_CLOSE[8,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: multi-byte space */
    CHJSON_TEST_Print_And_Compare(
        "(~ t\xE1\x9A\x80t ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](74) CTBL_TEXT_SPACE[4,3] CTBL_WORD_PART_SW_EW[7,1](74) CTBL_TEXT_CLOSE[9,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: multi-byte space before broken space */
    CHJSON_TEST_Print_And_Compare(
        "(~ t\xE1\x9A\x80\xE1\x9A\x87t ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](74) CTBL_TEXT_SPACE[4,3] CTBL_WORD_PART_SW_EW[7,4](e1,9a,87,74) CTBL_TEXT_CLOSE[12,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: spaces and strings */
    CHJSON_TEST_Print_And_Compare(
        "(~'h' a b 'h'~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[2,3](68) CTBL_TEXT_SPACE[5,1] CTBL_WORD_PART_SW_EW[6,1](61) CTBL_TEXT_SPACE[7,1] CTBL_WORD_PART_SW_EW[8,1](62) CTBL_TEXT_SPACE[9,1] CTBL_WORD_PART_SW_EW[10,3](68) CTBL_TEXT_CLOSE[13,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: double tildes at start and end */
    CHJSON_TEST_Print_And_Compare(
        "(~~ 'h' ~~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[2,1] CTBL_TEXT_SPACE[3,1] CTBL_WORD_PART_SW_EW[4,3](68) CTBL_TEXT_SPACE[7,1] CTBL_TILDE_SW_EW[8,1] CTBL_TEXT_CLOSE[9,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* text segment emitting space: spaces and tildes: space at start before tilde, double tilde before space tilde and end, double tilde before space and end */
    CHJSON_TEST_Print_And_Compare(
        "(~ ~ ~ ~)(~ ~ ~~ ~~)(~ ~ ~~ ~)",
        "CTBL_TEXT_OPEN[0,2] CTBL_TILDE_SW_EW[3,1] CTBL_TEXT_SPACE[4,1] CTBL_TILDE_SW_EW[5,1] CTBL_TEXT_CLOSE[7,2] CTBL_TEXT_OPEN[9,2] CTBL_TILDE_SW_EW[12,1] CTBL_TEXT_SPACE[13,1] CTBL_TILDE_SW[14,1] CTBL_TILDE_EW[15,1] CTBL_TEXT_SPACE[16,1] CTBL_TILDE_SW_EW[17,1] CTBL_TEXT_CLOSE[18,2] CTBL_TEXT_OPEN[20,2] CTBL_TILDE_SW_EW[23,1] CTBL_TEXT_SPACE[24,1] CTBL_TILDE_SW[25,1] CTBL_TILDE_EW[26,1] CTBL_TEXT_CLOSE[28,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid CTBL element children with text enabled; single ( is invalid */
    CHJSON_TEST_Print_And_Compare(
        "[](( [])",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] INVALID[3,3,1](ITS) CTBL_ELEMENT_OPEN[5,1] CTBL_ELEMENT_CLOSE[6,1] CTBL_PAREN_CLOSE[7,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid CTBL element children with text enabled; single ( is invalid */
    CHJSON_TEST_Print_And_Compare(
        "( (~~)",
        "INVALID[0,0,1](ITS) CTBL_TEXT_OPEN[2,2] CTBL_TEXT_CLOSE[4,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );


    /* ------- incomplete input stream ------- */

    /* incomplete string */
    CHJSON_TEST_Print_And_Compare(
        "\"this",
        "INVALID[0,5,5](IS)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete number */
    CHJSON_TEST_Print_And_Compare(
        "5.",
        "INVALID[0,2,2](IN)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete keyword */
    CHJSON_TEST_Print_And_Compare(
        "fal",
        "INVALID[0,3,3](IT)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete list */
    CHJSON_TEST_Print_And_Compare(
        "[1",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:1) INVALID[2,2,0](IL)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete list after comma */
    CHJSON_TEST_Print_And_Compare(
        "[1,",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:1) COMMA[2,1] INVALID[3,3,0](IL)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete object */
    CHJSON_TEST_Print_And_Compare(
        "{",
        "CURLY_BRACE_OPEN[0,1] INVALID[1,1,0](ID)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete object after key */
    CHJSON_TEST_Print_And_Compare(
        "{\"t\"",
        "CURLY_BRACE_OPEN[0,1] STRING[1,3](74) INVALID[4,4,0](ID)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete object after colon */
    CHJSON_TEST_Print_And_Compare(
        "{\"t\":",
        "CURLY_BRACE_OPEN[0,1] STRING[1,3](74) COLON[4,1] INVALID[5,5,0](ID)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete object after value */
    CHJSON_TEST_Print_And_Compare(
        "{\"t\":2",
        "CURLY_BRACE_OPEN[0,1] STRING[1,3](74) COLON[4,1] NUMBER[5,1](INT:2) INVALID[6,6,0](ID)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete number and open list */
    CHJSON_TEST_Print_And_Compare(
        "[1,2,1e",
        "BRACKET_OPEN[0,1] NUMBER[1,1](INT:1) COMMA[2,1] NUMBER[3,1](INT:2) COMMA[4,1] INVALID[5,7,2](IN) INVALID[7,7,0](IL)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on text */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW_EW[6,4](68,65,6c,6c) INVALID[10,10,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on tilde */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell~",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW[6,4](68,65,6c,6c) CTBL_TILDE_EW[10,1] INVALID[11,11,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on whitespace */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell~ ",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW[6,4](68,65,6c,6c) CTBL_TILDE_EW[10,1] INVALID[12,12,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on string */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell~ 'hi",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW[6,4](68,65,6c,6c) CTBL_TILDE_EW[10,1] INVALID[12,15,3](IS) INVALID[15,15,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on whitespace; don't emit spaces */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell~ ",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW[6,4](68,65,6c,6c) CTBL_TILDE_EW[10,1] INVALID[12,12,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL text on whitespace; emit spaces */
    CHJSON_TEST_Print_And_Compare(
        "[]( (~hell~ ",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_TEXT_OPEN[4,2] CTBL_WORD_PART_SW[6,4](68,65,6c,6c) CTBL_TILDE_EW[10,1] INVALID[12,12,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL element tag */
    CHJSON_TEST_Print_And_Compare(
        "[id|r",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,2](id) CTBL_BAR[3,1] CTBL_ID[4,1](r) INVALID[5,5,0](IET)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL element definition tag */
    CHJSON_TEST_Print_And_Compare(
        "[[id",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,2](id) INVALID[4,4,0](IDT)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL empty element tag */
    CHJSON_TEST_Print_And_Compare(
        "[",
        "CTBL_ELEMENT_OPEN[0,1] INVALID[1,1,0](IET)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL empty element definition tag */
    CHJSON_TEST_Print_And_Compare(
        "[[",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] INVALID[2,2,0](IDT)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid incomplete CTBL closing element tag */
    CHJSON_TEST_Print_And_Compare(
        "[[a]",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) INVALID[3,4,1](ITC) INVALID[4,4,0](IDT)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL element children */
    CHJSON_TEST_Print_And_Compare(
        "[]([]",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_ELEMENT_OPEN[3,1] CTBL_ELEMENT_CLOSE[4,1] INVALID[5,5,0](IEC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL element children with text enabled; single ( is invalid */
    CHJSON_TEST_Print_And_Compare(
        "[]((",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] INVALID[3,4,1](ITS) INVALID[4,4,0](IEC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete CTBL element children with text enabled; single ( is valid */
    CHJSON_TEST_Print_And_Compare(
        "[]([] (",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ELEMENT_CLOSE[1,1] CTBL_PAREN_OPEN[2,1] CTBL_ELEMENT_OPEN[3,1] CTBL_ELEMENT_CLOSE[4,1] CTBL_PAREN_OPEN[6,1] INVALID[7,7,0](IEC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid single ( outside with text disabled */
    CHJSON_TEST_Print_And_Compare(
        "(",
        "INVALID[0,0,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* invalid single ( outside with text enabled */
    CHJSON_TEST_Print_And_Compare(
        "(",
        "INVALID[0,1,1](ITS)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment only start */
    CHJSON_TEST_Print_And_Compare(
        "(~",
        "CTBL_TEXT_OPEN[0,2] INVALID[2,2,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment only start */
    CHJSON_TEST_Print_And_Compare(
        "(~",
        "CTBL_TEXT_OPEN[0,2] INVALID[2,2,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment only start and space */
    CHJSON_TEST_Print_And_Compare(
        "(~ ",
        "CTBL_TEXT_OPEN[0,2] INVALID[3,3,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment only start and space */
    CHJSON_TEST_Print_And_Compare(
        "(~ ",
        "CTBL_TEXT_OPEN[0,2] INVALID[3,3,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends in text */
    CHJSON_TEST_Print_And_Compare(
        "(~ h",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](68) INVALID[4,4,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends in text */
    CHJSON_TEST_Print_And_Compare(
        "(~ h",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,1](68) INVALID[4,4,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on tidle */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi~",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[3,2](68,69) CTBL_TILDE_EW[5,1] INVALID[6,6,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on tidle */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi~",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW[3,2](68,69) CTBL_TILDE_EW[5,1] INVALID[6,6,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space and text */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi a",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_WORD_PART_SW_EW[6,1](61) INVALID[7,7,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space and text */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi a",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_TEXT_SPACE[5,1] CTBL_WORD_PART_SW_EW[6,1](61) INVALID[7,7,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space and tidle */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi ~",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_TILDE_SW_EW[6,1] INVALID[7,7,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space and tidle */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi ~",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_TEXT_SPACE[5,1] CTBL_TILDE_SW_EW[6,1] INVALID[7,7,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space, tidle and space */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi ~ ",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_TILDE_SW_EW[6,1] INVALID[8,8,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete text segment ends on space and tidle and space */
    CHJSON_TEST_Print_And_Compare(
        "(~ hi ~ ",
        "CTBL_TEXT_OPEN[0,2] CTBL_WORD_PART_SW_EW[3,2](68,69) CTBL_TEXT_SPACE[5,1] CTBL_TILDE_SW_EW[6,1] INVALID[8,8,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT_SPACES, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete scope */
    CHJSON_TEST_Print_And_Compare(
        "(| [a]",
        "CTBL_SCOPE_OPEN[0,2] CTBL_ELEMENT_OPEN[3,1] CTBL_ID[4,1](a) CTBL_ELEMENT_CLOSE[5,1] INVALID[6,6,0](INC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete scope under element */
    CHJSON_TEST_Print_And_Compare(
        "[a] ( (| [a]",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,1](a) CTBL_ELEMENT_CLOSE[2,1] CTBL_PAREN_OPEN[4,1] CTBL_SCOPE_OPEN[6,2] CTBL_ELEMENT_OPEN[9,1] CTBL_ID[10,1](a) CTBL_ELEMENT_CLOSE[11,1] INVALID[12,12,0](INC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete scope end */
    CHJSON_TEST_Print_And_Compare(
        "(| [a] |",
        "CTBL_SCOPE_OPEN[0,2] CTBL_ELEMENT_OPEN[3,1] CTBL_ID[4,1](a) CTBL_ELEMENT_CLOSE[5,1] INVALID[7,8,1](ISC) INVALID[8,8,0](INC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* incomplete scope end under element */
    CHJSON_TEST_Print_And_Compare(
        "[a] ( (| [a] |",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,1](a) CTBL_ELEMENT_CLOSE[2,1] CTBL_PAREN_OPEN[4,1] CTBL_SCOPE_OPEN[6,2] CTBL_ELEMENT_OPEN[9,1] CTBL_ID[10,1](a) CTBL_ELEMENT_CLOSE[11,1] INVALID[13,14,1](ISC) INVALID[14,14,0](INC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* ------- tokenizer breaks ------- */

    /* multiple json elements, stop on every value */
    CHJSON_TEST_Print_And_Compare(
        " [5 , 6]     6 9",
        "BRACKET_OPEN[1,1] NUMBER[2,1](INT:5) COMMA[4,1] NUMBER[6,1](INT:6) BRACKET_CLOSE[7,1] BREAK[8,0] NUMBER[13,1](INT:6) BREAK[14,0] NUMBER[15,1](INT:9) BREAK[16,0]",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_MANY, print_all, compare_all
    );

    /* multiple json elements, stop on the first */
    CHJSON_TEST_Print_And_Compare(
        " [5 , 6]     6 9",
        "BRACKET_OPEN[1,1] NUMBER[2,1](INT:5) COMMA[4,1] NUMBER[6,1](INT:6) BRACKET_CLOSE[7,1] BREAK[8,0] INVALID[13,13,1](NET) INVALID[15,15,1](NET)",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_ONE, print_all, compare_all
    );

    /* multiple elements and a text segment, stop on every element */
    CHJSON_TEST_Print_And_Compare(
        " [t] (~ text ~) [t]",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](t) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_TEXT_OPEN[5,2] CTBL_WORD_PART_SW_EW[8,4](74,65,78,74) CTBL_TEXT_CLOSE[13,2] CTBL_ELEMENT_OPEN[16,1] CTBL_ID[17,1](t) CTBL_ELEMENT_CLOSE[18,1] BREAK[19,0]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* multiple elements and a text segment, stop on the first */
    CHJSON_TEST_Print_And_Compare(
        " [t] (~ text ~) [t]",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](t) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_TEXT_OPEN[5,2] CTBL_WORD_PART_SW_EW[8,4](74,65,78,74) CTBL_TEXT_CLOSE[13,2] INVALID[16,16,1](NET) INVALID[17,17,1](NET) INVALID[18,18,1](NET)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_ONE, print_all, compare_all
    );

    /* ------- CTBL scopes ------- */

    /* simple scope with items */
    CHJSON_TEST_Print_And_Compare(
        " (| [[a]] [a] |)",
        "CTBL_SCOPE_OPEN[1,2] CTBL_ELEMENT_DEFINITION_OPEN[4,2] CTBL_ID[6,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[7,2] CTBL_ELEMENT_OPEN[10,1] CTBL_ID[11,1](a) CTBL_ELEMENT_CLOSE[12,1] CTBL_SCOPE_CLOSE[14,2]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* scope under element definition with placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[[a]] ( (| <> [a] |) <~> )",
        "CTBL_ELEMENT_DEFINITION_OPEN[0,2] CTBL_ID[2,1](a) CTBL_ELEMENT_DEFINITION_CLOSE[3,2] CTBL_PAREN_OPEN[6,1] CTBL_SCOPE_OPEN[8,2] CTBL_LT[11,1] CTBL_GT[12,1] CTBL_ELEMENT_OPEN[14,1] CTBL_ID[15,1](a) CTBL_ELEMENT_CLOSE[16,1] CTBL_SCOPE_CLOSE[18,2] CTBL_LT[21,1] CTBL_REVERSE[22,1] CTBL_GT[23,1] CTBL_PAREN_CLOSE[25,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* scope under element with placeholders */
    CHJSON_TEST_Print_And_Compare(
        "[a] ( (| <> [a] |) )",
        "CTBL_ELEMENT_OPEN[0,1] CTBL_ID[1,1](a) CTBL_ELEMENT_CLOSE[2,1] CTBL_PAREN_OPEN[4,1] CTBL_SCOPE_OPEN[6,2] INVALID[9,9,1](UC) INVALID[10,10,1](UC) CTBL_ELEMENT_OPEN[12,1] CTBL_ID[13,1](a) CTBL_ELEMENT_CLOSE[14,1] CTBL_SCOPE_CLOSE[16,2] CTBL_PAREN_CLOSE[19,1]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all, compare_all
    );

    /* multiple elements and a text segment, stop on every element */
    CHJSON_TEST_Print_And_Compare(
        " [t] (~ hi man ~) [t]",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](t) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_TEXT_OPEN[5,2] CTBL_WORD_PART_SW_EW[8,2](68,69) CTBL_WORD_PART_SW_EW[11,3](6d,61,6e) CTBL_TEXT_CLOSE[15,2] CTBL_ELEMENT_OPEN[18,1] CTBL_ID[19,1](t) CTBL_ELEMENT_CLOSE[20,1] BREAK[21,0]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* multiple elements and a text segment, stop on every element */
    CHJSON_TEST_Print_And_Compare(
        " [t] (| [a] |) [t]",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](t) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_SCOPE_OPEN[5,2] CTBL_ELEMENT_OPEN[8,1] CTBL_ID[9,1](a) CTBL_ELEMENT_CLOSE[10,1] BREAK[12,0] CTBL_SCOPE_CLOSE[12,2] CTBL_ELEMENT_OPEN[15,1] CTBL_ID[16,1](t) CTBL_ELEMENT_CLOSE[17,1] BREAK[18,0]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, initiate scope segment */
    CHJSON_TEST_Print_And_Compare(
        " (| [i] |)",
        "INVALID[1,1,2](SNA) CTBL_ELEMENT_OPEN[4,1] CTBL_ID[5,1](i) CTBL_ELEMENT_CLOSE[6,1] BREAK[7,0] INVALID[8,8,1](UC) INVALID[9,9,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, initiate scope segment after element */
    CHJSON_TEST_Print_And_Compare(
        " [i] (| [i] |)",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](SNA) CTBL_ELEMENT_OPEN[8,1] CTBL_ID[9,1](i) CTBL_ELEMENT_CLOSE[10,1] BREAK[11,0] INVALID[12,12,1](UC) INVALID[13,13,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, initiate scope segment under element */
    CHJSON_TEST_Print_And_Compare(
        " [i] ((| [i] |))",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] CTBL_PAREN_OPEN[5,1] INVALID[6,6,2](SNA) CTBL_ELEMENT_OPEN[9,1] CTBL_ID[10,1](i) CTBL_ELEMENT_CLOSE[11,1] INVALID[13,13,1](UC) CTBL_PAREN_CLOSE[14,1] BREAK[15,0] INVALID[15,15,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, scope start between element and its children */
    CHJSON_TEST_Print_And_Compare(
        " [i] (| ( [o] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](SNA) INVALID[8,8,1](ITS) CTBL_ELEMENT_OPEN[10,1] CTBL_ID[11,1](o) CTBL_ELEMENT_CLOSE[12,1] BREAK[13,0] INVALID[14,14,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, scope around element that is between another element and its children*/
    CHJSON_TEST_Print_And_Compare(
        " [i] (| [i]|) ( [t] [[ed]] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](SNA) CTBL_ELEMENT_OPEN[8,1] CTBL_ID[9,1](i) CTBL_ELEMENT_CLOSE[10,1] BREAK[10,0] INVALID[11,11,1](UC) INVALID[12,12,1](UC) INVALID[14,14,1](ITS) CTBL_ELEMENT_OPEN[16,1] CTBL_ID[17,1](t) CTBL_ELEMENT_CLOSE[18,1] BREAK[20,0] INVALID[20,20,2](DNA) INVALID[22,22,1](UC) INVALID[23,23,1](UC) INVALID[24,24,1](UC) INVALID[25,25,1](UC) INVALID[27,27,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, element definition */
    CHJSON_TEST_Print_And_Compare(
        " [[ed]] [i]",
        "INVALID[1,1,2](DNA) INVALID[3,3,1](UC) INVALID[4,4,1](UC) INVALID[5,5,1](UC) INVALID[6,6,1](UC) CTBL_ELEMENT_OPEN[8,1] CTBL_ID[9,1](i) CTBL_ELEMENT_CLOSE[10,1] BREAK[11,0]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );


    /* allow only elements, element definition under element, before other element */
    CHJSON_TEST_Print_And_Compare(
        " [i] ( [t] [[ed]] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] CTBL_PAREN_OPEN[5,1] CTBL_ELEMENT_OPEN[7,1] CTBL_ID[8,1](t) CTBL_ELEMENT_CLOSE[9,1] INVALID[11,11,2](DNA) INVALID[13,13,1](UC) INVALID[14,14,1](UC) INVALID[15,15,1](UC) INVALID[16,16,1](UC) CTBL_PAREN_CLOSE[18,1] BREAK[19,0]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, element definition between element and its children; children contain element definition */
    CHJSON_TEST_Print_And_Compare(
        " [i] [[t]] ( [t] [[ed]] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](DNA) INVALID[7,7,1](UC) INVALID[8,8,1](UC) INVALID[9,9,1](UC) INVALID[11,11,1](ITS) CTBL_ELEMENT_OPEN[13,1] CTBL_ID[14,1](t) CTBL_ELEMENT_CLOSE[15,1] BREAK[17,0] INVALID[17,17,2](DNA) INVALID[19,19,1](UC) INVALID[20,20,1](UC) INVALID[21,21,1](UC) INVALID[22,22,1](UC) INVALID[24,24,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, element definition between element and its children; children contain text */
    CHJSON_TEST_Print_And_Compare(
        " [i] [[t]] ( (~ hi ~) )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](DNA) INVALID[7,7,1](UC) INVALID[8,8,1](UC) INVALID[9,9,1](UC) INVALID[11,11,1](ITS) CTBL_TEXT_OPEN[13,2] CTBL_WORD_PART_SW_EW[16,2](68,69) CTBL_TEXT_CLOSE[19,2] INVALID[22,22,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, after element, open element tag at the end */
    CHJSON_TEST_Print_And_Compare(
        " [i] [",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_ELEMENT_OPEN[5,1] INVALID[6,6,0](IET)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, after element, open element definition tag at the end */
    CHJSON_TEST_Print_And_Compare(
        " [i] [[",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](DNA)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, after element, open parenthesis at the end */
    CHJSON_TEST_Print_And_Compare(
        " [i] (",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_PAREN_OPEN[5,1] INVALID[6,6,0](IEC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, after element, open text segment at the end */
    CHJSON_TEST_Print_And_Compare(
        " [i] (~",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] CTBL_TEXT_OPEN[5,2] INVALID[7,7,0](ITX)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements, after element, open scope segment at the end */
    CHJSON_TEST_Print_And_Compare(
        " [i] (|",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](SNA)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements at the top level, element definition on top level and among element children */
    CHJSON_TEST_Print_And_Compare(
        " [i] [[t]] ([[i]][a] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](DNA) INVALID[7,7,1](UC) INVALID[8,8,1](UC) INVALID[9,9,1](UC) INVALID[11,11,1](ITS) INVALID[12,12,2](DNA) INVALID[14,14,1](UC) INVALID[15,15,1](UC) INVALID[16,16,1](UC) CTBL_ELEMENT_OPEN[17,1] CTBL_ID[18,1](a) CTBL_ELEMENT_CLOSE[19,1] BREAK[20,0] INVALID[21,21,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS_ON_TOP_LEVEL, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );

    /* allow only elements at the top level, scope on top level and among element children that contains definition */
    CHJSON_TEST_Print_And_Compare(
        " [i] (| [[e]] |) ( (| [[i]] |) [a] )",
        "CTBL_ELEMENT_OPEN[1,1] CTBL_ID[2,1](i) CTBL_ELEMENT_CLOSE[3,1] BREAK[5,0] INVALID[5,5,2](SNA) INVALID[8,8,2](DNA) INVALID[10,10,1](UC) INVALID[11,11,1](UC) INVALID[12,12,1](UC) INVALID[14,14,1](UC) INVALID[15,15,1](UC) INVALID[17,17,1](ITS) INVALID[19,19,2](SNA) INVALID[22,22,2](DNA) INVALID[24,24,1](UC) INVALID[25,25,1](UC) INVALID[26,26,1](UC) INVALID[28,28,1](UC) INVALID[29,29,1](UC) CTBL_ELEMENT_OPEN[31,1] CTBL_ID[32,1](a) CTBL_ELEMENT_CLOSE[33,1] BREAK[34,0] INVALID[35,35,1](UC)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_ONLY_ELEMENTS_ON_TOP_LEVEL, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_MANY, print_all, compare_all
    );
}

void CHJSON_TEST_Tokenizer_Errors(){
    int print_all = 0;

    CHJSON_TEST_Print(
        "[t] (~ text ~) [t]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_CTBL_ELEMENT_ONE, print_all
    );

    CHJSON_TEST_Print(
        "1 2true3null [4, 5] {id:6} ${ext}",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_JSON_VALUE_ONE, print_all
    );

    CHJSON_TEST_Print(
        "{key1:'prop1',key2:~${}}",
        CHJSON_TEST_TOKENIZING_MODE_JSON_COMPOSITIONAL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "{\"t\":",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[]( (~hell~",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        " []( r)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "     [\"his\\uthere\"] ",
        CHJSON_TEST_TOKENIZING_MODE_JSON_STRICT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "<1>",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[<1>]",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[] (<1>)",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[] ([<1>])",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[[i]] (<1>[<2>])",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );

    CHJSON_TEST_Print(
        "[] ([[a]]([b]) [] ([] ([<>i])))",
        CHJSON_TEST_TOKENIZING_MODE_CTBL_TEXT, CHJSON_TEST_BREAK_CONDITION_NONE, print_all
    );
}
