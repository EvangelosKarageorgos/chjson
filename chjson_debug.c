/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include "chjson_debug.h"

#include "stdio.h"

#include "stdlib.h"

#include "string.h"

/* functions from json.c */
void CHJSON_Token_Reset(CHJSON_Token * result);
void CHJSON_Token_Reset_With_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * result);
void CHJSON_Token_Expand_Buffer(CHJSON_Tokenizer_State *state, CHJSON_Token * result, size_t extra_bytes);

void CHJSON_Tokenizer_Debug_Print_Token(CHJSON_Token* token){
    size_t i;
    switch(token->token_type){
    case CHJSON_TOKEN_INVALID:
        printf("INVALID[%u,%u,%u]", token->offset, token->invalid_offset, token->n_bytes);
        printf("(%s)", CHJSON_Tokenizer_Debug_Get_Short_Error_Msg(token->error_code));
        /*printf("(%s)", CHJSON_Tokenizer_Get_Error_Msg(token));*/
        break;
    case CHJSON_TOKEN_BREAK:
        printf("BREAK[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_COMMA:
        printf("COMMA[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_COLON:
        printf("COLON[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_BOOLEAN:
        if(token->boolean_value == 0){
            printf("BOOLEAN[%u,%u](FALSE)", token->offset, token->n_bytes);
        } else {
            printf("BOOLEAN[%u,%u](TRUE)", token->offset, token->n_bytes);
        }
        break;
    case CHJSON_TOKEN_JSON_NULL:
        printf("NULL[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_BRACKET_OPEN:
        printf("BRACKET_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_BRACKET_CLOSE:
        printf("BRACKET_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN:
        printf("CURLY_BRACE_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE:
        printf("CURLY_BRACE_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_NUMBER: {
            printf("NUMBER[%u,%u](", token->offset, token->n_bytes);
            int multiple = 0;
            if((token->number_flags & CHJSON_NUMBER_FLAGS_INTEGER) !=0){
                if(multiple!=0){printf(",");}
                printf("INT");
                multiple = 1;
            }
            if((token->number_flags & CHJSON_NUMBER_FLAGS_DECIMAL) !=0){
                if(multiple!=0){printf(",");}
                printf("DEC");
                multiple = 1;
            }
            if((token->number_flags & CHJSON_NUMBER_FLAGS_SCIENTIFIC) !=0){
                if(multiple!=0){printf(",");}
                printf("SCI");
                multiple = 1;
            }
            if((token->number_flags & CHJSON_NUMBER_FLAGS_NAN) !=0){
                if(multiple!=0){printf(",");}
                printf("NAN");
                multiple = 1;
            }
            if((token->number_flags & CHJSON_NUMBER_FLAGS_INF) !=0){
                if(multiple!=0){printf(",");}
                printf("INF");
                multiple = 1;
            }
            if((token->number_flags & CHJSON_NUMBER_FLAGS_HEX) !=0){
                if(multiple!=0){printf(",");}
                printf("HEX");
                multiple = 1;
            }
            if(token->char_buffer_size > 0){
                printf(":");
                for(i=0; i<token->char_buffer_size; i++){
                    printf("%c", token->char_buffer[i]);
                }
            }
            printf(")");
        } break;
    case CHJSON_TOKEN_JSON_STRING:
        printf("STRING[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            if(i>0){
                printf(",");
            }
            printf("%x", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_JSON_KEYWORD:
        printf("KEYWORD[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_IDENTIFIER:
        printf("ID[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            printf("%c", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_JSON_EXTENSION:
        printf("EXTENSION[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            printf("%c", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_JSON_OVERRIDE:
        printf("OVERRIDE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_MERGE:
        printf("MERGE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_INSERT:
        printf("INSERT[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_REVERSE:
        printf("REVERSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_JSON_DELETE:
        printf("DELETE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_ELEMENT_OPEN:
        printf("CTBL_ELEMENT_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_ELEMENT_CLOSE:
        printf("CTBL_ELEMENT_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN:
        printf("CTBL_ELEMENT_DEFINITION_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE:
        printf("CTBL_ELEMENT_DEFINITION_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_IDENTIFIER:
        printf("CTBL_ID[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            printf("%c", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_CTBL_LT:
        printf("CTBL_LT[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_GT:
        printf("CTBL_GT[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_NUMBER: {
            printf("CTBL_NUMBER[%u,%u](", token->offset, token->n_bytes);
            if(token->char_buffer_size > 0){
                for(i=0; i<token->char_buffer_size; i++){
                    printf("%c", token->char_buffer[i]);
                }
            }
            printf(")");
        } break;
    case CHJSON_TOKEN_CTBL_COLON:
        printf("CTBL_COLON[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_EXCLUDE:
        printf("CTBL_EXCLUDE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_QM:
        printf("CTBL_QM[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_BAR:
        printf("CTBL_BAR[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_REVERSE:
        printf("CTBL_REVERSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_PAREN_OPEN:
        printf("CTBL_PAREN_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_PAREN_CLOSE:
        printf("CTBL_PAREN_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_SCOPE_OPEN:
        printf("CTBL_SCOPE_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_SCOPE_CLOSE:
        printf("CTBL_SCOPE_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_TEXT_OPEN:
        printf("CTBL_TEXT_OPEN[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_TEXT_CLOSE:
        printf("CTBL_TEXT_CLOSE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_WORD_PART:
        printf("CTBL_WORD_PART[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            if(i>0){
                printf(",");
            }
            printf("%x", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_CTBL_TILDE:
        printf("CTBL_TILDE[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_WORD_PART_SW:
        printf("CTBL_WORD_PART_SW[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            if(i>0){
                printf(",");
            }
            printf("%x", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_CTBL_TILDE_SW:
        printf("CTBL_TILDE_SW[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_WORD_PART_EW:
        printf("CTBL_WORD_PART_EW[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            if(i>0){
                printf(",");
            }
            printf("%x", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_CTBL_TILDE_EW:
        printf("CTBL_TILDE_EW[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_WORD_PART_SW_EW:
        printf("CTBL_WORD_PART_SW_EW[%u,%u](", token->offset, token->n_bytes);
        for(i=0; i<token->char_buffer_size; i++){
            if(i>0){
                printf(",");
            }
            printf("%x", token->char_buffer[i]);
        }
        printf(")");
        break;
    case CHJSON_TOKEN_CTBL_TILDE_SW_EW:
        printf("CTBL_TILDE_SW_EW[%u,%u]", token->offset, token->n_bytes);
        break;
    case CHJSON_TOKEN_CTBL_TEXT_SPACE:
        printf("CTBL_TEXT_SPACE[%u,%u]", token->offset, token->n_bytes);
        break;
    default:
        break;
    }
}

void CHJSON_Tokenizer_Debug_Scan_Token(CHJSON_Tokenizer_State *state, CHJSON_Token* token, const char* definition){
    char* obr_str = strstr(definition, "[");
    char* cbr_str = strstr(definition, "]");
    if(obr_str == NULL || cbr_str == NULL){
        printf("ERROR: Malformed token representation\n");
        exit(1);
    }
    char props[100];
    strncpy(props, &(obr_str[1]), cbr_str-obr_str);
    props[cbr_str-obr_str-1] = '\0';
    char* first_comma = strstr(props, ",");
    char* second_comma = strstr(first_comma+1, ",");
    if(second_comma == NULL){
        sscanf(props, "%i,%i", &(token->offset), &(token->n_bytes));
    } else {
        sscanf(props, "%i,%i,%i", &(token->offset), &(token->invalid_offset), &(token->n_bytes));
    }
    char* op_str = strstr(definition, "(");
    /* char* cp_str = strstr(definition, ")"); */
    char* content = NULL;
    if(op_str != NULL){
        content = &(op_str[1]);
    }

    if(strstr(definition, "INVALID") == definition) {
        token->token_type = CHJSON_TOKEN_INVALID;
        token->error_code = CHJSON_Tokenizer_Debug_Get_Error_Code(content);
    } else if(strstr(definition, "BREAK") == definition){
        token->token_type = CHJSON_TOKEN_BREAK;
    } else if(strstr(definition, "NUMBER") == definition){
        token->token_type = CHJSON_TOKEN_JSON_NUMBER;
        char* colon_str = strstr(content, ":");
        char atts[100];
        if(colon_str != NULL){
            strncpy(atts, content, colon_str-content);
            atts[colon_str-content] = '\0';
        } else {
            strncpy(atts, content, strlen(content)-1);
            atts[strlen(content)-1] = '\0';
        }
        token->number_flags = 0;
        char*curr_atts = atts;
        char* curr_att = strstr(curr_atts, ",");
        while(1){
            if(strncmp(curr_atts, "INT", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_INTEGER;
            } else if(strncmp(curr_atts, "DEC", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_DECIMAL;
            } else if(strncmp(curr_atts, "SCI", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_SCIENTIFIC;
            } else if(strncmp(curr_atts, "NAN", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_NAN;
            } else if(strncmp(curr_atts, "INF", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_INF;
            } else if(strncmp(curr_atts, "HEX", 3) == 0){
                token->number_flags |= CHJSON_NUMBER_FLAGS_HEX;
            }
            if(curr_att == NULL){
                break;
            }
            curr_atts = curr_att + 1;
            curr_att = strstr(curr_atts, ",");
        }
        if(colon_str != NULL){
            content = &(colon_str[1]);
            if(strlen(content) > 1){
                CHJSON_Token_Reset_With_Buffer(state, token);
                CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);
                strncpy((char*)token->char_buffer, content, strlen(content)-1);
                token->char_buffer_size = strlen(content)-1;
            }
        }
    } else if(strstr(definition, "BOOLEAN") == definition){
        token->token_type = CHJSON_TOKEN_JSON_BOOLEAN;
        if(strncmp(content, "TRUE", 4) == 0){
            token->boolean_value = 1;
        } else {
            token->boolean_value = 0;
        }
    } else if(strstr(definition, "STRING") == definition){
        token->token_type = CHJSON_TOKEN_JSON_STRING;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);

        char *next_char;
        while(strlen(content) > 1){
            char hex[3];
            strncpy(hex, content, 2);
            hex[2] = '\0';
            unsigned int c;
            sscanf(hex, "%x", &c);
            token->char_buffer[token->char_buffer_size++] = (unsigned char)(c);
            next_char = strstr(content+1, ",");
            if(next_char == NULL){
                break;
            }
            content = &(next_char[1]);
        }
    } else if(strstr(definition, "ID") == definition){
        token->token_type = CHJSON_TOKEN_JSON_IDENTIFIER;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);
        strncpy((char*)token->char_buffer, content, strlen(content)-1);
        token->char_buffer_size = strlen(content)-1;
    } else if(strstr(definition, "EXTENSION") == definition){
        token->token_type = CHJSON_TOKEN_JSON_EXTENSION;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);
        strncpy((char*)token->char_buffer, content, strlen(content)-1);
        token->char_buffer_size = strlen(content)-1;
    } else if(strstr(definition, "KEYWORD") == definition){
        token->token_type = CHJSON_TOKEN_JSON_KEYWORD;
    } else if(strstr(definition, "NULL") == definition){
        token->token_type = CHJSON_TOKEN_JSON_NULL;
    } else if(strstr(definition, "COMMA") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_COMMA;
    } else if(strstr(definition, "COLON") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_COLON;
    } else if(strstr(definition, "BRACKET_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_BRACKET_OPEN;
    } else if(strstr(definition, "BRACKET_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_BRACKET_CLOSE;
    } else if(strstr(definition, "CURLY_BRACE_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN;
    } else if(strstr(definition, "CURLY_BRACE_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE;
    } else if(strstr(definition, "OVERRIDE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_OVERRIDE;
    } else if(strstr(definition, "MERGE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_MERGE;
    } else if(strstr(definition, "INSERT") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_INSERT;
    } else if(strstr(definition, "REVERSE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_REVERSE;
    } else if(strstr(definition, "DELETE") == definition) {
        token->token_type = CHJSON_TOKEN_JSON_DELETE;

    } else if(strstr(definition, "CTBL_ELEMENT_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_ELEMENT_OPEN;
    } else if(strstr(definition, "CTBL_ELEMENT_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_ELEMENT_CLOSE;
    } else if(strstr(definition, "CTBL_ELEMENT_DEFINITION_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN;
    } else if(strstr(definition, "CTBL_ELEMENT_DEFINITION_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE;
    } else if(strstr(definition, "CTBL_ID") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_IDENTIFIER;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);
        strncpy((char*)token->char_buffer, content, strlen(content)-1);
        token->char_buffer_size = strlen(content)-1;
    } else if(strstr(definition, "CTBL_LT") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_LT;
    } else if(strstr(definition, "CTBL_GT") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_GT;
    } else if(strstr(definition, "CTBL_NUMBER") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_NUMBER;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);
        token->number_flags = CHJSON_NUMBER_FLAGS_INTEGER;
        strncpy((char*)token->char_buffer, content, strlen(content)-1);
        token->char_buffer_size = strlen(content)-1;
    } else if(strstr(definition, "CTBL_COLON") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_COLON;
    } else if(strstr(definition, "CTBL_EXCLUDE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_EXCLUDE;
    } else if(strstr(definition, "CTBL_QM") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_QM;
    } else if(strstr(definition, "CTBL_BAR") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_BAR;
    } else if(strstr(definition, "CTBL_REVERSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_REVERSE;
    } else if(strstr(definition, "CTBL_PAREN_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_PAREN_OPEN;
    } else if(strstr(definition, "CTBL_PAREN_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_PAREN_CLOSE;
    } else if(strstr(definition, "CTBL_SCOPE_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_SCOPE_OPEN;
    } else if(strstr(definition, "CTBL_SCOPE_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_SCOPE_CLOSE;
    } else if(strstr(definition, "CTBL_TEXT_OPEN") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TEXT_OPEN;
    } else if(strstr(definition, "CTBL_TEXT_CLOSE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TEXT_CLOSE;
    } else if(strstr(definition, "CTBL_WORD_PART_SW_EW") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_WORD_PART_SW_EW;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);

        char *next_char;
        while(strlen(content) > 1){
            char hex[3];
            strncpy(hex, content, 2);
            hex[2] = '\0';
            unsigned int c;
            sscanf(hex, "%x", &c);
            token->char_buffer[token->char_buffer_size++] = (unsigned char)(c);
            next_char = strstr(content+1, ",");
            if(next_char == NULL){
                break;
            }
            content = &(next_char[1]);
        }
    } else if(strstr(definition, "CTBL_WORD_PART_SW") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_WORD_PART_SW;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);

        char *next_char;
        while(strlen(content) > 1){
            char hex[3];
            strncpy(hex, content, 2);
            hex[2] = '\0';
            unsigned int c;
            sscanf(hex, "%x", &c);
            token->char_buffer[token->char_buffer_size++] = (unsigned char)(c);
            next_char = strstr(content+1, ",");
            if(next_char == NULL){
                break;
            }
            content = &(next_char[1]);
        }
    } else if(strstr(definition, "CTBL_WORD_PART_EW") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_WORD_PART_EW;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);

        char *next_char;
        while(strlen(content) > 1){
            char hex[3];
            strncpy(hex, content, 2);
            hex[2] = '\0';
            unsigned int c;
            sscanf(hex, "%x", &c);
            token->char_buffer[token->char_buffer_size++] = (unsigned char)(c);
            next_char = strstr(content+1, ",");
            if(next_char == NULL){
                break;
            }
            content = &(next_char[1]);
        }
    } else if(strstr(definition, "CTBL_WORD_PART") == definition){
        token->token_type = CHJSON_TOKEN_CTBL_WORD_PART;
        CHJSON_Token_Reset_With_Buffer(state, token);
        CHJSON_Token_Expand_Buffer(state, token, strlen(content)-1);

        char *next_char;
        while(strlen(content) > 1){
            char hex[3];
            strncpy(hex, content, 2);
            hex[2] = '\0';
            unsigned int c;
            sscanf(hex, "%x", &c);
            token->char_buffer[token->char_buffer_size++] = (unsigned char)(c);
            next_char = strstr(content+1, ",");
            if(next_char == NULL){
                break;
            }
            content = &(next_char[1]);
        }
    } else if(strstr(definition, "CTBL_TILDE_SW_EW") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TILDE_SW_EW;
    } else if(strstr(definition, "CTBL_TILDE_SW") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TILDE_SW;
    } else if(strstr(definition, "CTBL_TILDE_EW") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TILDE_EW;
    } else if(strstr(definition, "CTBL_TILDE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TILDE;
    } else if(strstr(definition, "CTBL_TEXT_SPACE") == definition) {
        token->token_type = CHJSON_TOKEN_CTBL_TEXT_SPACE;
    }
}

const char* CHJSON_Tokenizer_Debug_Get_Short_Error_Msg(int error_code){
    switch(error_code){
    case CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_CREATE:
        return "USC";
    case CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_DESTROY:
        return "USD";
    case CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY:
        return "OOM";
    case CHJSON_ERROR_TOKENIZER_MAX_RECURSION_DEPTH_REACHED:
        return "MRD";
    case CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED:
        return "MBS";
    case CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER:
        return "UC";
    case CHJSON_ERROR_TOKEN_ANY_INVALID_STRING:
        return "IVS";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STRING:
        return "IS";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN:
        return "IT";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER:
        return "IN";
    case CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE:
        return "MXV";
    case CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STREAM:
        return "INC";
    case CHJSON_ERROR_TOKEN_ANY_NON_EMPTY_TAIL:
        return "NET";
    case CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_LIST:
        return "IL";
    case CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_DICTIONARY:
        return "ID";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TAG:
        return "IET";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_DEFINITION_TAG:
        return "IDT";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_PLACEHOLDER:
        return "IP";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_CHILDREN:
        return "IEC";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TEXT:
        return "ITX";
    case CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE:
        return "ITC";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START:
        return "ITS";
    case CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE:
        return "ISC";
    case CHJSON_ERROR_TOKEN_CTBL_SCOPE_NOT_ALLOWED:
        return "SNA";
    case CHJSON_ERROR_TOKEN_CTBL_ELEMENT_DEFINITION_NOT_ALLOWED:
        return "DNA";
    default:
        return "UE";
    }
}

int CHJSON_Tokenizer_Debug_Get_Error_Code(const char* short_error_msg){
    if(short_error_msg == NULL){
        return CHJSON_ERROR_TOKENIZER_UNSPECIFIED;
    }
    if(strstr(short_error_msg, "USC") == short_error_msg){
        return CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_CREATE;
    } else if(strstr(short_error_msg, "USD") == short_error_msg){
        return CHJSON_ERROR_TOKENIZER_UNINITIALIZED_STATE_DESTROY;
    } else if(strstr(short_error_msg, "OOM") == short_error_msg){
        return CHJSON_ERROR_TOKENIZER_OUT_OF_MEMORY;
    } else if(strstr(short_error_msg, "MRD") == short_error_msg){
        return CHJSON_ERROR_TOKENIZER_MAX_RECURSION_DEPTH_REACHED;
    } else if(strstr(short_error_msg, "MBS") == short_error_msg){
        return CHJSON_ERROR_TOKENIZER_MAX_CHARACTER_BUFFER_SIZE_EXCEEDED;
    } else if(strstr(short_error_msg, "IVS") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_INVALID_STRING;
    } else if(strstr(short_error_msg, "MXV") == short_error_msg){
        return CHJSON_ERROR_TOKEN_JSON_MALFORMED_EXTENSION_VALUE;
    } else if(strstr(short_error_msg, "INC") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STREAM;
    } else if(strstr(short_error_msg, "NET") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_NON_EMPTY_TAIL;
    } else if(strstr(short_error_msg, "IET") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TAG;
    } else if(strstr(short_error_msg, "IDT") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_DEFINITION_TAG;
    } else if(strstr(short_error_msg, "IEC") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_CHILDREN;
    } else if(strstr(short_error_msg, "ITX") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_ELEMENT_TEXT;
    } else if(strstr(short_error_msg, "ITC") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INVALID_ELEMENT_DEFINITION_TAG_CLOSE;
    } else if(strstr(short_error_msg, "ITS") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_TEXT_OR_SCOPE_SEGMENT_START;
    } else if(strstr(short_error_msg, "ISC") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_SCOPE_SEGMENT_CLOSE;
    } else if(strstr(short_error_msg, "SNA") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_SCOPE_NOT_ALLOWED;
    } else if(strstr(short_error_msg, "DNA") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_ELEMENT_DEFINITION_NOT_ALLOWED;
    } else if(strstr(short_error_msg, "UC") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_UNEXPECTED_CHARACTER;
    } else if(strstr(short_error_msg, "IS") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_STRING;
    } else if(strstr(short_error_msg, "IT") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_TOKEN;
    } else if(strstr(short_error_msg, "IN") == short_error_msg){
        return CHJSON_ERROR_TOKEN_ANY_INCOMPLETE_NUMBER;
    } else if(strstr(short_error_msg, "IL") == short_error_msg){
        return CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_LIST;
    } else if(strstr(short_error_msg, "ID") == short_error_msg){
        return CHJSON_ERROR_TOKEN_JSON_INCOMPLETE_DICTIONARY;
    } else if(strstr(short_error_msg, "IP") == short_error_msg){
        return CHJSON_ERROR_TOKEN_CTBL_INCOMPLETE_PLACEHOLDER;
    }

    return CHJSON_ERROR_TOKENIZER_UNSPECIFIED;
}
