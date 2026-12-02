/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_JSON_PARSER_HPP
#define CPPHJSON_SAMPLE_JSON_PARSER_HPP
#include "cpphjson_json.hpp"
#include "sample_json_value.hpp"

namespace cpphjson{
    /*
        A basic JSON parser implementation
    */



    /*
        different ways to define a type bundle for these JSON value types:


        Directly use CPPHJSON_JSON_Parsing_Processor_Type_Bundle and typedef:

        typedef CPPHJSON_JSON_Parsing_Processor_Type_Bundle<std::unique_ptr<JsonValue>, std::vector<std::unique_ptr<JsonValue>>, std::unordered_map<std::string, std::unique_ptr<JsonValue>>, std::string> JsonParsingProcessorTypeBundle;


        inherit from CPPHJSON_JSON_Parsing_Processor_Type_Bundle:

        struct JsonParsingProcessorTypeBundle : public CPPHJSON_JSON_Parsing_Processor_Type_Bundle<std::unique_ptr<JsonValue>, std::vector<std::unique_ptr<JsonValue>>, std::unordered_map<std::string, std::unique_ptr<JsonValue>>, std::string> {
            ... add extra types ...
        };


        Define a type with the exact type specifications:

        struct JsonParsingProcessorTypeBundle {
            typedef std::unique_ptr<JsonValue> JSON_Value_Type;
            typedef std::vector<std::unique_ptr<JsonValue>> JSON_ValueList_Type;
            typedef std::unordered_map<std::string, std::unique_ptr<JsonValue>> JSON_PropertyStore_Type;
            typedef std::string JSON_Property_Key_Type;

            ... add extra types ...
        };
    */

    struct JsonParsingProcessorTypeBundle : public CPPHJSON_JSON_Parsing_Processor_Type_Bundle<std::unique_ptr<JsonValue>, std::vector<std::unique_ptr<JsonValue>>, std::unordered_map<std::string, std::unique_ptr<JsonValue>>, std::string> {};


    /*
        Different ways to implement a CPPHJSON_JSON_Parsing_Processor for these JSON value types:


        You can inherit from a simple template specialization:

        struct MyTypeConverter : public CPPHJSON_JSON_Parsing_Processor<std::unique_ptr<JsonValue>, std::vector<std::unique_ptr<JsonValue>>, std::unordered_map<std::string, std::unique_ptr<JsonValue>>, std::string>{
            ... implement all functions ...
        };


        You can inherit from a template specialization that uses a type bundle:

        struct JsonParsingProcessor : public CPPHJSON_JSON_Parsing_Processor<JsonParsingProcessorTypeBundle>{
            ... implement all functions ...
        };


        You can create it from scratch with the exact type specifications:

        struct JsonParsingProcessor {
            typedef std::unique_ptr<JsonValue> JSON_Value_Type;
            typedef std::vector<std::unique_ptr<JsonValue>> JSON_ValueList_Type;
            typedef std::unordered_map<std::string, std::unique_ptr<JsonValue>> JSON_PropertyStore_Type;
            typedef std::string JSON_Property_Key_Type;
            ... implement all functions ...
        }
    */
    struct JsonParsingProcessor : public CPPHJSON_JSON_Parsing_Processor<JsonParsingProcessorTypeBundle>{

        void prepare_for_parsing() {}

        JSON_Value_Type convert_token_to_JSON_string_value(CHJSON_Token* token){
            return std::unique_ptr<JsonString>(new JsonString(std::string((char*) token->char_buffer, token->char_buffer_size)));
        }

        JSON_Value_Type convert_token_to_JSON_numeric_value(CHJSON_Token* token){
            return std::unique_ptr<JsonNumber>(new JsonNumber(std::string((char*) token->char_buffer, token->char_buffer_size), token->number_flags));
        }

        JSON_Value_Type convert_token_to_JSON_null_value(CHJSON_Token* token){
            return std::unique_ptr<JsonNull>(new JsonNull());
        }

        JSON_Value_Type convert_token_to_JSON_boolean_value(CHJSON_Token* token){
            return std::unique_ptr<JsonBoolean>(new JsonBoolean(token->boolean_value != 0));
        }

        JSON_Value_Type convert_token_to_JSON_extension_value(CHJSON_Token* token){
            return std::unique_ptr<JsonExtension>(new JsonExtension(std::string((char*) token->char_buffer, token->char_buffer_size)));
        }

        JSON_Value_Type convert_JSON_value_list_to_JSON_list_value(JSON_ValueList_Type&& value_list){
            auto val = std::unique_ptr<JsonList>(new JsonList());
            val->values = std::move(value_list);
            return val;
        }

        JSON_Value_Type convert_JSON_property_store_to_JSON_object_value(JSON_PropertyStore_Type&& property_store){
            auto val = std::unique_ptr<JsonObject>(new JsonObject());
            val->properties = std::move(property_store);
            return val;
        }

        void insert_JSON_value_to_JSON_value_list(JSON_ValueList_Type& value_list, JSON_Value_Type&& value){
            value_list.push_back(std::move(value));
        }

        JSON_Property_Key_Type convert_token_to_JSON_property_key(CHJSON_Token* token){
            return std::string((char*) token->char_buffer, token->char_buffer_size);
        }

        bool does_JSON_property_key_exist_in_JSON_property_store(const JSON_PropertyStore_Type& property_store, const JSON_Property_Key_Type& key) {
            return property_store.find(key) != property_store.end();
        }

        void insert_JSON_property_to_JSON_property_store(JSON_PropertyStore_Type& property_store, JSON_Property_Key_Type&& key, JSON_Value_Type&& value){
            property_store.emplace(std::move(key), std::move(value));
        }
    };


    /* Encapsulated tokenizer and CPPHJSON_JSON_Parsing_Token_Consumer on a single object that fully parses an input stream and produces a JSON value object */
    class JsonSingleValueParser{
    public:
        JsonSingleValueParser() {}
        JsonSingleValueParser(JsonMode json_mode) {set_json_mode(json_mode);}
        void set_json_mode(JsonMode json_mode) {
            switch(json_mode){
            case JsonMode::Strict:
                tokenizer.tokenizing_mode = CPPHJSON_Tokenizing_Mode::JSON_Strict;
                break;
            case JsonMode::Relaxed:
                tokenizer.tokenizing_mode = CPPHJSON_Tokenizing_Mode::JSON_Relaxed;
                break;
            case JsonMode::Extended:
                tokenizer.tokenizing_mode = CPPHJSON_Tokenizing_Mode::JSON_Extended;
                break;
            case JsonMode::Compositional:
                throw std::runtime_error("Compositional JSON is unsupported");
            default:
                throw std::runtime_error("Unknown JSON mode");
            }
        }

        template<typename I>
        std::unique_ptr<JsonValue> parse(I& input){
            token_consumer.prepare_for_parsing();
            if(!tokenizer.tokenize(input, token_consumer)){
                throw std::runtime_error(token_consumer.error_msg);
            }
            if(token_consumer.values.size() == 0){
                throw std::runtime_error("No JSON value");
            }
            return std::move(token_consumer.values[0]);
        }

    private:
        /* JSON syntax token consumer */
        class TokenConsumer : public CPPHJSON_JSON_Parsing_Token_Consumer<JsonParsingProcessor>{
        public:
            void handle_error(size_t offset, const char* error_msg){
                this->error_msg = std::string("JSON parsing error (") + std::to_string(offset) + std::string(") : ") + std::string(error_msg);
            }
            std::string error_msg;
        } token_consumer;

        /* Custom JSON tokenizer */
        class JsonTokenizer : public CPPHJSON_Tokenizer<256, 64>{
        public:
            JsonTokenizer() : CPPHJSON_Tokenizer(CPPHJSON_Tokenizing_Mode::JSON_Extended) {}

            /* CHJSON_Tokenizer_Error_Func implementation */;
            static void JsonTokenizerErrorHandler(void* param, struct CHJSON_Tokenizer_State* state, int error_code){
                throw std::runtime_error(CHJSON_Tokenizer_Get_Error_Msg_For_Code(error_code));
            }

            void apply_tokenizer_settings(CHJSON_Tokenizer_State* state){
                /* set custom error handler to throw C++ exception */
                CHJSON_Tokenizer_Set_Error_Function(state, &JsonTokenizerErrorHandler, NULL);

                /* pause tokenizing after every root JSON value */
                CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_JSON_VALUE);

                /* set that the input should be empty after the first root JSON value it encounters */
                CHJSON_Tokenizer_Set_Invalid_After_Break(state, 1);
            }
        }tokenizer;
    };

}
#endif
