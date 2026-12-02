/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CPPHJSON_JSON_HPP
#define CHJSON_CPPHJSON_JSON_HPP

#include "cpphjson.hpp"

namespace cpphjson{

    /* -------------------- CPPHJSON JSON Parsing Token Consumer ------------------------- */

    /*
        Parser template that facilitates building a JSON value parser based on your definition of JSON value objects and structures.
        It has no internal state, so it can be instantiated right before it's used, and disposed of immediately after, unless you specialize it and add internal state.

        To use it, you have to define four important types:
        JSON_Value_Type : a base class of all JSON values
        JSON_ValueList_Type : a container type that can store a list of JSON value objects
        JSON_PropertyStore_Type : a dictionary container type that can store a set of JSON object properties
        JSON_Property_Key_Type : a the type that represents a key on a JSON_PropertyStore_Type object, usually a type of string

        You have to define a ParsingProcessor type that has the form of the provided CPPHJSON_JSON_Parsing_Processor type.
        To facilitate handling the types involved, you can use a TypeBundle, which is a collection of the relevant types.
    */


    /*
        A ParsingProcessor type is a collection of the four important types, as well as functions you have to define,
        in order to make the parser work with your JSON value types.

        You can define the types and functions by inheriting from CPPHJSON_JSON_Parsing_Processor, or simply recreating it with the same structure.
        Simply specializing this template is only recommended if you plan to build only one parser with this behavior in your application,
        as you can't specialize it multiple times for the same template parameters but different code in the functions.
    */
    template<typename V, typename VL=void, typename PS=void, typename K=void>
    class CPPHJSON_JSON_Parsing_Processor {
    public:
        typedef V JSON_Value_Type;
        typedef VL JSON_ValueList_Type;
        typedef PS JSON_PropertyStore_Type;
        typedef K JSON_Property_Key_Type;

        void prepare_for_parsing() {}

        JSON_Value_Type convert_token_to_JSON_string_value(CHJSON_Token* token){return JSON_Value_Type();}

        JSON_Value_Type convert_token_to_JSON_numeric_value(CHJSON_Token* token){return JSON_Value_Type();}

        JSON_Value_Type convert_token_to_JSON_null_value(CHJSON_Token* token){return JSON_Value_Type();}

        JSON_Value_Type convert_token_to_JSON_boolean_value(CHJSON_Token* token){return JSON_Value_Type();}

        JSON_Value_Type convert_token_to_JSON_extension_value(CHJSON_Token* token){return JSON_Value_Type();}

        JSON_Value_Type convert_JSON_value_list_to_JSON_list_value(JSON_ValueList_Type&& value_list){return JSON_Value_Type();}

        JSON_Value_Type convert_JSON_property_store_to_JSON_object_value(JSON_PropertyStore_Type&& property_store){return JSON_Value_Type();}

        void insert_JSON_value_to_JSON_value_list(JSON_ValueList_Type& value_list, JSON_Value_Type&& value){}

        JSON_Property_Key_Type convert_token_to_JSON_property_key(CHJSON_Token* token){return JSON_Property_Key_Type();}

        bool does_JSON_property_key_exist_in_JSON_property_store(const JSON_PropertyStore_Type& property_store, const JSON_Property_Key_Type& key) {return false;}

        void insert_JSON_property_to_JSON_property_store(JSON_PropertyStore_Type& property_store, JSON_Property_Key_Type&& key, JSON_Value_Type&& value){}
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_JSON_Parsing_Processor<B, void, void, void>: public CPPHJSON_JSON_Parsing_Processor<typename B::JSON_Value_Type, typename B::JSON_ValueList_Type, typename B::JSON_PropertyStore_Type, typename B::JSON_Property_Key_Type> {};


    /*
        Type bundles are useful types that package a collection of types together.
        The CPPHJSON_JSON_Parsing_Processor template can be instantiated using the four types as template parameters,
        but it can also be instantiated using this type bundle as a single template parameter.

        To make a type bundle for your parser, you can use the CPPHJSON_JSON_Parsing_Processor_Type_Bundle directly by instantiation,
        by creating a subtype of it, or by simply creating one from scratch with the same type structure.
    */
    template<typename V, typename VL, typename PS, typename K>
    struct CPPHJSON_JSON_Parsing_Processor_Type_Bundle{
        typedef V JSON_Value_Type;
        typedef VL JSON_ValueList_Type;
        typedef PS JSON_PropertyStore_Type;
        typedef K JSON_Property_Key_Type;
    };


    /*
        A simple JSON parser that utilizes an implemented JSON ParsingProcessor.
        It acts as a consumer function for a CPPHJSON_Tokenizer.
        It works for strict, relaxed, and extended JSON.
        If paired with a tokenizer for compositional JSON, it still works,
        but it ignores the combination symbols.
    */
    template<typename ParsingProcessor>
    struct CPPHJSON_JSON_Parsing_Token_Consumer{
        enum class Space{
            Open,
            List,
            Dict
        };
        enum class ObjectExpects{
            Key,
            Value
        };
        struct ParsingStateItem{
            ParsingStateItem() : space(Space::Open), object_expects(ObjectExpects::Key){}
            ParsingStateItem(Space space) : space(space), object_expects(ObjectExpects::Key){}
            ParsingStateItem(ParsingStateItem&& src) : space(src.space), object_expects(src.object_expects), values(std::move(src.values)), property_key(std::move(src.property_key)), properties(std::move(src.properties)){}
            Space space;
            ObjectExpects object_expects;

            typename ParsingProcessor::JSON_ValueList_Type values;
            typename ParsingProcessor::JSON_Property_Key_Type property_key;
            typename ParsingProcessor::JSON_PropertyStore_Type properties;
        };

        virtual void handle_error(size_t offset, const char* error_msg) {}

        CPPHJSON_JSON_Parsing_Token_Consumer(const ParsingProcessor& parsing_processor) : parsing_processor(parsing_processor){prepare_for_parsing();}
        CPPHJSON_JSON_Parsing_Token_Consumer(ParsingProcessor&& parsing_processor = ParsingProcessor()) : parsing_processor(std::move(parsing_processor)){prepare_for_parsing();}

		bool stop_after_break = false;

        void prepare_for_parsing(){
            values.resize(0);
            item_stack.resize(0);
            item_stack.emplace_back();
            parsing_processor.prepare_for_parsing();
        }

        ParsingProcessor parsing_processor;
        std::vector<ParsingStateItem> item_stack;
        typename ParsingProcessor::JSON_ValueList_Type values;

        void handle_value(ParsingStateItem *state_item, typename ParsingProcessor::JSON_Value_Type&& value){
            switch(state_item->space){
            case Space::Open:{
                parsing_processor.insert_JSON_value_to_JSON_value_list(values, std::move(value));
            } break;
            case Space::List:{
                parsing_processor.insert_JSON_value_to_JSON_value_list(state_item->values, std::move(value));
            } break;
            case Space::Dict:{
                parsing_processor.insert_JSON_property_to_JSON_property_store(state_item->properties, std::move(state_item->property_key), std::move(value));
                state_item->object_expects = ObjectExpects::Key;
            } break;
            default:
                break;
            }
        }

        bool operator()(CHJSON_Token* results, size_t n_results){
            if(n_results > 0){
                for(size_t i=0; i<n_results; i++){
                    ParsingStateItem *state_item = &item_stack[item_stack.size()-1];
                    CHJSON_Token* token = &results[i];

                    switch(token->token_type){
                    case CHJSON_TOKEN_INVALID:
                        handle_error(token->invalid_offset, CHJSON_Tokenizer_Get_Error_Msg(token));
                        /* stop tokenizing after error*/
                        return false;
                    case CHJSON_TOKEN_BREAK:
                        if(stop_after_break)
                            return false;
                    case CHJSON_TOKEN_JSON_STRING: case CHJSON_TOKEN_JSON_IDENTIFIER:
                        if(state_item->space == Space::Dict && state_item->object_expects == ObjectExpects::Key){
                            state_item->property_key = parsing_processor.convert_token_to_JSON_property_key(token);
                            if(parsing_processor.does_JSON_property_key_exist_in_JSON_property_store(state_item->properties, state_item->property_key)){
                                handle_error(token->offset, "Property already exists");
                                /* stop tokenizing after error*/
                                return false;
                            }
                            state_item->object_expects = ObjectExpects::Value;
                        } else {
                            handle_value(state_item, parsing_processor.convert_token_to_JSON_string_value(token));
                        }
                        break;
                    case CHJSON_TOKEN_JSON_BOOLEAN:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_boolean_value(token));
                    break;
                    case CHJSON_TOKEN_JSON_NULL:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_null_value(token));
                    break;
                    case CHJSON_TOKEN_JSON_NUMBER:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_numeric_value(token));
                    break;
                    case CHJSON_TOKEN_JSON_EXTENSION:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_extension_value(token));
                    break;
                    case CHJSON_TOKEN_JSON_BRACKET_OPEN:
                        item_stack.emplace_back(Space::List);
                        state_item = &(*std::prev(item_stack.end()));
                        break;
                    case CHJSON_TOKEN_JSON_BRACKET_CLOSE:{
                        handle_value(&item_stack[item_stack.size()-2], parsing_processor.convert_JSON_value_list_to_JSON_list_value(std::move(state_item->values)));
                        item_stack.resize(item_stack.size()-1);
                        state_item = &item_stack[item_stack.size()-1];
                    } break;
                    case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN:
                        item_stack.emplace_back(Space::Dict);
                        state_item = &(*std::prev(item_stack.end()));
                        break;
                    case CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE:{
                        handle_value(&item_stack[item_stack.size()-2], parsing_processor.convert_JSON_property_store_to_JSON_object_value(std::move(state_item->properties)));
                        item_stack.resize(item_stack.size()-1);
                        state_item = &item_stack[item_stack.size()-1];
                    } break;
                    default:
                        break;
                    }
                }
            }
            return true;
        }
    };

}


#endif
