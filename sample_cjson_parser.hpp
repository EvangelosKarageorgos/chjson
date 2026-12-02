/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CJSON_PARSER_HPP
#define CPPHJSON_SAMPLE_CJSON_PARSER_HPP
#include "cpphjson_cjson.hpp"
#include "sample_cjson_value.hpp"

namespace cpphjson{
    /*
        A basic CJSON parser implementation
    */


    struct CJsonParsingProcessorTypeBundle : public CPPHJSON_CJSON_Parsing_Processor_Type_Bundle<CJsonValue, std::vector<CJsonValue>, std::unordered_map<std::string, CJsonValue>, std::string, CJsonCombineSymbols, std::vector<std::pair<CJsonValue*, CJsonCombineSymbols>>, std::unordered_map<std::string, std::pair<CJsonValue*, CJsonCombineSymbols>>> {};

    struct CJsonParsingProcessor : public CPPHJSON_CJSON_Parsing_Processor<CJsonParsingProcessorTypeBundle>{

        void prepare_for_parsing() {}

        CJSON_Value_Type convert_empty_value_to_JSON_value(CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonValue>(), combine_symbols);
        }

        CJSON_Value_Type convert_token_to_JSON_string_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonString>(new JsonString(std::string((char*) token->char_buffer, token->char_buffer_size))), combine_symbols);
        }

        CJSON_Value_Type convert_token_to_JSON_numeric_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonNumber>(new JsonNumber(std::string((char*) token->char_buffer, token->char_buffer_size), token->number_flags)), combine_symbols);
        }

        CJSON_Value_Type convert_token_to_JSON_null_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonNull>(new JsonNull()), combine_symbols);
        }

        CJSON_Value_Type convert_token_to_JSON_boolean_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonBoolean>(new JsonBoolean(token->boolean_value != 0)), combine_symbols);
        }

        CJSON_Value_Type convert_token_to_JSON_extension_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){
            return CJsonValue(std::unique_ptr<JsonExtension>(new JsonExtension(std::string((char*) token->char_buffer, token->char_buffer_size))), combine_symbols);
        }

        CJSON_Value_Type convert_JSON_value_list_to_JSON_list_value(CJSON_ValueList_Type&& value_list, CJSON_CombineSymbols_Type combine_symbols){
            auto val = std::unique_ptr<CJsonList>(new CJsonList());
            val->values = std::move(value_list);
            std::unique_ptr<JsonValue> val2 = std::move(val);
            return CJsonValue(std::move(val2), combine_symbols);
        }

        CJSON_Value_Type convert_JSON_property_store_to_JSON_object_value(CJSON_PropertyStore_Type&& property_store, CJSON_CombineSymbols_Type combine_symbols){
            auto val = std::unique_ptr<CJsonObject>(new CJsonObject());
            val->properties = std::move(property_store);
            std::unique_ptr<JsonValue> val2 = std::move(val);
            return CJsonValue(std::move(val2), combine_symbols);
        }

        void insert_JSON_value_to_JSON_value_list(CJSON_ValueList_Type& value_list, CJSON_Value_Type&& value){
            value_list.push_back(std::move(value));
        }

        CJSON_Property_Key_Type convert_token_to_JSON_property_key(CHJSON_Token* token){
            return std::string((char*) token->char_buffer, token->char_buffer_size);
        }

        bool does_JSON_property_key_exist_in_JSON_property_store(const CJSON_PropertyStore_Type& property_store, const CJSON_Property_Key_Type& key) {
            return property_store.find(key) != property_store.end();
        }

        void insert_JSON_property_to_JSON_property_store(CJSON_PropertyStore_Type& property_store, CJSON_Property_Key_Type&& key, CJSON_Value_Type&& value){
            property_store.insert(std::pair<std::string,CJsonValue>(std::move(key), std::move(value)));
        }

        void insert_JSON_property_to_JSON_property_store(CJSON_PropertyStore_Type& property_store, const CJSON_Property_Key_Type& key, CJSON_Value_Type&& value){
            property_store.insert(std::pair<std::string,CJsonValue>(key, std::move(value)));
        }

        /* ------- */

        CJSON_CombineSymbols_Type get_combine_symbols_from_JSON_value(const CJSON_Value_Type& value){
            return value.combine_symbols;
        }

        bool is_CJSON_value_list(const CJSON_Value_Type& value){
            return value.value->type == JsonValueType::List;
        }

        bool is_CJSON_value_object(const CJSON_Value_Type& value){
            return value.value->type == JsonValueType::Object;
        }

        CJSON_Value_Type copy_JSON_value(const CJSON_Value_Type& value){
            return CJSON_Value_Type(value);
        }

        CJSON_Value_Type copy_JSON_value(const CJSON_Value_Type& value, CJSON_CombineSymbols_Type combine_symbols){
            return CJSON_Value_Type(value, combine_symbols);
        }

        CJSON_ValueList_Type& get_value_list_from_JSON_list_value(const CJSON_Value_Type& value){
            return static_cast<CJsonList&>(*value.value).values;
        }

        CJSON_PropertyStore_Type& get_property_store_from_JSON_object_value(const CJSON_Value_Type& value){
            return static_cast<CJsonObject&>(*value.value).properties;
        }

        void insert_value_reference_to_reference_value_list(CJSON_ReferenceValueList_Type& value_list, CJSON_Value_Type* value_ref, CJSON_CombineSymbols_Type combine_symbols){
            value_list.push_back(std::pair<CJSON_Value_Type*, CJSON_CombineSymbols_Type>(value_ref, combine_symbols));
        }

        void insert_property_reference_to_reference_property_store(CJSON_ReferencePropertyStore_Type& property_store, const CJSON_Property_Key_Type& key, CJSON_Value_Type* value_ref, CJSON_CombineSymbols_Type combine_symbols){
            property_store.insert(std::pair<CJSON_Property_Key_Type, std::pair<CJSON_Value_Type*, CJSON_CombineSymbols_Type>>(key, std::pair<CJSON_Value_Type*, CJSON_CombineSymbols_Type>(value_ref, combine_symbols)));
        }
    };


    /* Encapsulated tokenizer and CPPHJSON_CJSON_Parsing_Token_Consumer on a single object that fully parses an input stream and produces a JSON value object */
    class CJsonSingleValueParser{
    public:
        template<typename I>
        CJsonValue parse(I& input){
            token_consumer.prepare_for_parsing();
            if(!tokenizer.tokenize(input, token_consumer)){
                throw std::runtime_error(token_consumer.error_msg);
            }
            if(token_consumer.values.size() == 0){
                throw std::runtime_error("No CJSON value");
            }
            return std::move(token_consumer.values[0]);
        }
    private:
        /* CJSON syntax token consumer */
        class TokenConsumer : public CPPHJSON_CJSON_Parsing_Token_Consumer<CJsonParsingProcessor>{
        public:
            void handle_error(size_t offset, const char* error_msg){
                this->error_msg = std::string("CJSON parsing error (") + std::to_string(offset) + std::string(") : ") + std::string(error_msg);
            }
            std::string error_msg;
        } token_consumer;

        /* Custom JSON tokenizer */
        class CJsonTokenizer : public CPPHJSON_Tokenizer<256, 64>{
        public:
            CJsonTokenizer() : CPPHJSON_Tokenizer(CPPHJSON_Tokenizing_Mode::JSON_Compositional) {}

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
        } tokenizer;
    };

    struct CJsonCombiner : public CPPHJSON_CJSON_Combiner<CJsonParsingProcessor> {};

    inline CJsonValue create_CJSON_value(const std::string& input){
        ArrayInputStream input_str(input.c_str());
        CJsonSingleValueParser jparser;
        return jparser.parse(input_str);
    }

}
#endif
