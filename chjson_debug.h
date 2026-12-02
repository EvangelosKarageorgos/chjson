/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CHJSON_DEBUG_H
#define CHJSON_CHJSON_DEBUG_H
#ifdef __cplusplus
extern "C" {
#endif

#include "chjson.h"

/*
    Debug function that prints a short representation of a token
*/
void CHJSON_Tokenizer_Debug_Print_Token(CHJSON_Token* token);

/*
    Debug function that constructs a token based on a string representation produced by CHJSON_Tokenizer_Debug_Print_Token().
    The string representation is expected to be correct.
*/
void CHJSON_Tokenizer_Debug_Scan_Token(CHJSON_Tokenizer_State *state, CHJSON_Token* token, const char* definition);

/*
    Function to get an abbreviated short error message based on an error code of an invalid token.
    The messages are '0'-terminated static read-only strings.
*/
const char* CHJSON_Tokenizer_Debug_Get_Short_Error_Msg(int error_code);

/*
    Function to convert short error messages to error codes.
*/
int CHJSON_Tokenizer_Debug_Get_Error_Code(const char* short_error_msg);

#ifdef __cplusplus
}
#endif

#endif
