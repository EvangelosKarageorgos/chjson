/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CPPHJSON_CJSON_HPP
#define CHJSON_CPPHJSON_CJSON_HPP

#include "cpphjson.hpp"

namespace cpphjson{

    /* -------------------- CPPHJSON CJSON Parsing Token Consumer ------------------------- */

    /*
        Parser template that facilitates building a JSON value parser based on your definition of JSON value objects and structures.
        It has no internal state, so it can be instantiated right before it's used and disposed of immediately after, unless you specialize it and add internal state.

        To use it, you have to define six important types:
        CJSON_Value_Type : a base class of all JSON values
        CJSON_ValueList_Type : a container type that can store a list of JSON value objects
        CJSON_PropertyStore_Type : a dictionary container type that can store a set of JSON object properties
        CJSON_Property_Key_Type : a the type that represents a key on a JSON_PropertyStore_Type object, usually a type of string
        CJSON_CombineSymbols_Type : an enumeration type that represents the combination symbols
        CJSON_ReferenceValueList_Type : a container type that stores references (usually pointers) to CJSON values
        CJSON_ReferencePropertyStore_Type : a dictionary container that maps pairs of CJSON values and combination symbols to keys (CJSON_Property_Key_Type)

        You have to define a ParsingProcessor type that has the form of the provided CPPHJSON_CJSON_Parsing_Processor type.
        To facilitate handling the types involved, you can use a TypeBundle, which is a collection of the relevant types.
    */


    /*
        A ParsingProcessor type is a collection of the seven important types, as well as functions you have to define,
        in order to make the parser work with your CJSON value types.

        You can define the types and functions by inheriting from it, or simply recreating it with the same structure.
        Simply specializing this template is only recommended if you plan to build only one parser with this behavior in your application,
        as you can't specialize it multiple times for the same template parameters but different code in the functions.
    */
    template<typename V, typename VL=void, typename PS=void, typename K=void, typename CS=void, typename RVL=void, typename RPS=void>
    class CPPHJSON_CJSON_Parsing_Processor {
    public:
        typedef V CJSON_Value_Type;
        typedef VL CJSON_ValueList_Type;
        typedef PS CJSON_PropertyStore_Type;
        typedef K CJSON_Property_Key_Type;
        typedef CS CJSON_CombineSymbols_Type;
        typedef RVL CJSON_ReferenceValueList_Type;
        typedef RPS CJSON_ReferencePropertyStore_Type;

        void prepare_for_parsing() {}

        CJSON_Value_Type convert_empty_value_to_JSON_value(CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_token_to_JSON_string_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_token_to_JSON_numeric_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_token_to_JSON_null_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_token_to_JSON_boolean_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_token_to_JSON_extension_value(CHJSON_Token* token, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_JSON_value_list_to_JSON_list_value(CJSON_ValueList_Type&& value_list, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        CJSON_Value_Type convert_JSON_property_store_to_JSON_object_value(CJSON_PropertyStore_Type&& property_store, CJSON_CombineSymbols_Type combine_symbols){return CJSON_Value_Type();}

        void insert_JSON_value_to_JSON_value_list(CJSON_ValueList_Type& value_list, CJSON_Value_Type&& value){}

        CJSON_Property_Key_Type convert_token_to_JSON_property_key(CHJSON_Token* token){return CJSON_Property_Key_Type();}

        bool does_JSON_property_key_exist_in_JSON_property_store(const CJSON_PropertyStore_Type& property_store, const CJSON_Property_Key_Type& key) {return false;}

        void insert_JSON_property_to_JSON_property_store(CJSON_PropertyStore_Type& property_store, CJSON_Property_Key_Type&& key, CJSON_Value_Type&& value){}

        void insert_JSON_property_to_JSON_property_store(CJSON_PropertyStore_Type& property_store, const CJSON_Property_Key_Type& key, CJSON_Value_Type&& value){}

        /* ------ */
        CJSON_CombineSymbols_Type get_combine_symbols_from_JSON_value(const CJSON_Value_Type& value);

        bool is_CJSON_value_list(const CJSON_Value_Type& value);

        bool is_CJSON_value_object(const CJSON_Value_Type& value);

        CJSON_Value_Type copy_JSON_value(const CJSON_Value_Type& value);

        CJSON_Value_Type copy_JSON_value(const CJSON_Value_Type& value, CJSON_CombineSymbols_Type combine_symbols);

        CJSON_ValueList_Type& get_value_list_from_JSON_list_value(const CJSON_Value_Type& value);

        CJSON_PropertyStore_Type& get_property_store_from_JSON_object_value(const CJSON_Value_Type& value);

        void insert_value_reference_to_reference_value_list(CJSON_ReferenceValueList_Type& value_list, CJSON_Value_Type* value_ref, CJSON_CombineSymbols_Type combine_symbols);

        void insert_property_reference_to_reference_property_store(CJSON_ReferencePropertyStore_Type& property_store, const CJSON_Property_Key_Type& key, CJSON_Value_Type* value_ref, CJSON_CombineSymbols_Type combine_symbols);
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_CJSON_Parsing_Processor<B, void, void, void, void, void, void>: public CPPHJSON_CJSON_Parsing_Processor<typename B::CJSON_Value_Type, typename B::CJSON_ValueList_Type, typename B::CJSON_PropertyStore_Type, typename B::CJSON_Property_Key_Type, typename B::CJSON_CombineSymbols_Type, typename B::CJSON_ReferenceValueList_Type, typename B::CJSON_ReferencePropertyStore_Type> {};


    /*
        Type bundles are useful types that package a collection of types together.
        The CPPHJSON_CJSON_Parsing_Processor template can be instantiated using the seven types as template parameters,
        but it can also be instantiated using this type bundle as a single template parameter.

        To make a type bundle for your parser, you can use the CPPHJSON_CJSON_Parsing_Processor_Type_Bundle directly by instantiation,
        by creating a subtype of it, or by simply creating one from scratch with the same type structure.
    */
    template<typename V, typename VL, typename PS, typename K, typename CS, typename RVL, typename RPS>
    struct CPPHJSON_CJSON_Parsing_Processor_Type_Bundle{
        typedef V CJSON_Value_Type;
        typedef VL CJSON_ValueList_Type;
        typedef PS CJSON_PropertyStore_Type;
        typedef K CJSON_Property_Key_Type;
        typedef CS CJSON_CombineSymbols_Type;
        typedef RVL CJSON_ReferenceValueList_Type;
        typedef RPS CJSON_ReferencePropertyStore_Type;
    };


    /*
        A simple JSON parser that utilizes an implemented CJSON ParsingProcessor.
        It acts as a consumer function for a CPPHJSON_Tokenizer.
    */
    template<typename ParsingProcessor>
    struct CPPHJSON_CJSON_Parsing_Token_Consumer{
        typedef typename ParsingProcessor::CJSON_CombineSymbols_Type CJSON_CombineSymbols_Type;
        enum class Space{
            Open,
            List,
            Dict
        };
        enum class ObjectExpects{
            Key,
            Value
        };
        struct CombinationFlags{
            enum {
                None=0,
                Override=1,
                Merge=2,
                Insert=4,
                Reverse=8,
                Delete=16
            };
        };

        struct ParsingStateItem{
            ParsingStateItem() : space(Space::Open), object_expects(ObjectExpects::Key), combination_flags(CombinationFlags::None){}
            ParsingStateItem(Space space) : space(space), object_expects(ObjectExpects::Key), combination_flags(CombinationFlags::None){}
            ParsingStateItem(ParsingStateItem&& src) : space(src.space), object_expects(src.object_expects), combination_flags(CombinationFlags::None), values(std::move(src.values)), property_key(std::move(src.property_key)), properties(std::move(src.properties)){}
            Space space;
            ObjectExpects object_expects;
            int combination_flags;

            typename ParsingProcessor::CJSON_ValueList_Type values;
            typename ParsingProcessor::CJSON_Property_Key_Type property_key;
            typename ParsingProcessor::CJSON_PropertyStore_Type properties;
        };

        virtual void handle_error(size_t offset, const char* error_msg) {}

        CPPHJSON_CJSON_Parsing_Token_Consumer(const ParsingProcessor& parsing_processor) : parsing_processor(parsing_processor){}
        CPPHJSON_CJSON_Parsing_Token_Consumer(ParsingProcessor&& parsing_processor = ParsingProcessor()) : parsing_processor(std::move(parsing_processor)){}

		bool stop_after_break = false;

        void prepare_for_parsing(){
            values.resize(0);
            item_stack.resize(0);
            item_stack.emplace_back();
            parsing_processor.prepare_for_parsing();
        }

        ParsingProcessor parsing_processor;
        std::vector<ParsingStateItem> item_stack;
        typename ParsingProcessor::CJSON_ValueList_Type values;

        CJSON_CombineSymbols_Type convert_combination_flags_to_combine_symbols(int combination_flags, bool has_value){
            switch(combination_flags){
            case CombinationFlags::None:
                return has_value ? CJSON_CombineSymbols_Type::Default : CJSON_CombineSymbols_Type::None;
            case CombinationFlags::Override:
                return CJSON_CombineSymbols_Type::Override;
            case CombinationFlags::Merge:
                return CJSON_CombineSymbols_Type::Merge;
            case CombinationFlags::Insert:
                return CJSON_CombineSymbols_Type::Insert;
            case CombinationFlags::Reverse:
                return has_value ? CJSON_CombineSymbols_Type::ReverseDefault : CJSON_CombineSymbols_Type::Reverse;
            case CombinationFlags::Delete:
                return CJSON_CombineSymbols_Type::Delete;
            case CombinationFlags::Reverse | CombinationFlags::Override:
                return CJSON_CombineSymbols_Type::ReverseOverride;
            case CombinationFlags::Reverse | CombinationFlags::Merge:
                return CJSON_CombineSymbols_Type::ReverseMerge;
            case CombinationFlags::Reverse | CombinationFlags::Insert:
                return CJSON_CombineSymbols_Type::ReverseInsert;
            default:
                return CJSON_CombineSymbols_Type::None;
            }
        }

        void handle_value(ParsingStateItem *state_item, typename ParsingProcessor::CJSON_Value_Type&& value){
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

        void handle_value_seperator(ParsingStateItem *state_item){
            if(state_item->combination_flags != CombinationFlags::None){
                handle_value(state_item, parsing_processor.convert_empty_value_to_JSON_value(convert_combination_flags_to_combine_symbols(state_item->combination_flags, false)));
                state_item->combination_flags = CombinationFlags::None;
            }
        }

        bool operator()(CHJSON_Token* results, size_t n_results){
            if(n_results > 0){
                for(size_t i=0; i<n_results; i++){
                    ParsingStateItem *state_item = &item_stack[item_stack.size()-1];
                    CHJSON_Token* token = &results[i];
                    typename ParsingProcessor::CJSON_Value_Type v;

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
                            handle_value(state_item, parsing_processor.convert_token_to_JSON_string_value(token, convert_combination_flags_to_combine_symbols(state_item->combination_flags, true)));
                            state_item->combination_flags = CombinationFlags::None;
                        }
                        break;
                    case CHJSON_TOKEN_JSON_BOOLEAN:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_boolean_value(token, convert_combination_flags_to_combine_symbols(state_item->combination_flags, true)));
                        state_item->combination_flags = CombinationFlags::None;
                    break;
                    case CHJSON_TOKEN_JSON_NULL:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_null_value(token, convert_combination_flags_to_combine_symbols(state_item->combination_flags, true)));
                        state_item->combination_flags = CombinationFlags::None;
                    break;
                    case CHJSON_TOKEN_JSON_NUMBER:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_numeric_value(token, convert_combination_flags_to_combine_symbols(state_item->combination_flags, true)));
                        state_item->combination_flags = CombinationFlags::None;
                    break;
                    case CHJSON_TOKEN_JSON_EXTENSION:
                        handle_value(state_item, parsing_processor.convert_token_to_JSON_extension_value(token, convert_combination_flags_to_combine_symbols(state_item->combination_flags, true)));
                        state_item->combination_flags = CombinationFlags::None;
                    break;
                    case CHJSON_TOKEN_JSON_BRACKET_OPEN:
                        item_stack.emplace_back(Space::List);
                        state_item = &(*std::prev(item_stack.end()));
                        break;
                    case CHJSON_TOKEN_JSON_BRACKET_CLOSE:{
                        handle_value_seperator(state_item);
                        ParsingStateItem *parent_state_item = &item_stack[item_stack.size()-2];
                        handle_value(parent_state_item, parsing_processor.convert_JSON_value_list_to_JSON_list_value(std::move(state_item->values), convert_combination_flags_to_combine_symbols(parent_state_item->combination_flags, true)));
                        parent_state_item->combination_flags = CombinationFlags::None;
                        item_stack.resize(item_stack.size()-1);
                        state_item = &item_stack[item_stack.size()-1];
                    } break;
                    case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN:
                        item_stack.emplace_back(Space::Dict);
                        state_item = &(*std::prev(item_stack.end()));
                        break;
                    case CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE:{
                        handle_value_seperator(state_item);
                        ParsingStateItem *parent_state_item = &item_stack[item_stack.size()-2];
                        handle_value(&item_stack[item_stack.size()-2], parsing_processor.convert_JSON_property_store_to_JSON_object_value(std::move(state_item->properties), convert_combination_flags_to_combine_symbols(parent_state_item->combination_flags, true)));
                        parent_state_item->combination_flags = CombinationFlags::None;
                        item_stack.resize(item_stack.size()-1);
                        state_item = &item_stack[item_stack.size()-1];
                    } break;
                    case CHJSON_TOKEN_JSON_COMMA:
                        handle_value_seperator(state_item);
                        break;
                    case CHJSON_TOKEN_JSON_OVERRIDE:
                        state_item->combination_flags |= CombinationFlags::Override;
                        break;
                    case CHJSON_TOKEN_JSON_MERGE:
                        state_item->combination_flags |= CombinationFlags::Merge;
                        break;
                    case CHJSON_TOKEN_JSON_INSERT:
                        state_item->combination_flags |= CombinationFlags::Insert;
                        break;
                    case CHJSON_TOKEN_JSON_REVERSE:
                        state_item->combination_flags |= CombinationFlags::Reverse;
                        break;
                    case CHJSON_TOKEN_JSON_DELETE:
                        state_item->combination_flags |= CombinationFlags::Delete;
                        break;
                    default:
                        break;
                    }
                }
            }
            return true;
        }
    };


    /*
        A stateless class that combines CJSON values
    */

    template<typename ParsingProcessor>
    class CPPHJSON_CJSON_Combiner{
    public:
        typedef typename ParsingProcessor::CJSON_Value_Type CJSON_Value_Type;
        typedef typename ParsingProcessor::CJSON_CombineSymbols_Type CJSON_CombineSymbols_Type;
        typedef typename ParsingProcessor::CJSON_ValueList_Type CJSON_ValueList_Type;
        typedef typename ParsingProcessor::CJSON_PropertyStore_Type CJSON_PropertyStore_Type;
        typedef typename ParsingProcessor::CJSON_Property_Key_Type CJSON_Property_Key_Type;
        typedef typename ParsingProcessor::CJSON_ReferenceValueList_Type CJSON_ReferenceValueList_Type;
        typedef typename ParsingProcessor::CJSON_ReferencePropertyStore_Type CJSON_ReferencePropertyStore_Type;

        CPPHJSON_CJSON_Combiner(const ParsingProcessor& parsing_processor) : parsing_processor(parsing_processor){}
        CPPHJSON_CJSON_Combiner(ParsingProcessor&& parsing_processor = ParsingProcessor()) : parsing_processor(std::move(parsing_processor)){}

        ParsingProcessor parsing_processor;

        bool is_reverse(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::Reverse: case CJSON_CombineSymbols_Type::ReverseDefault: case CJSON_CombineSymbols_Type::ReverseOverride: case CJSON_CombineSymbols_Type::ReverseMerge: case CJSON_CombineSymbols_Type::ReverseInsert:
                return true;
            default:
                return false;
            }
        }

        bool has_value(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::None: case CJSON_CombineSymbols_Type::Reverse: case CJSON_CombineSymbols_Type::Delete:
                return false;
            default:
                return true;
            }
        }

        bool has_value(const CJSON_Value_Type &value){
            return has_value(parsing_processor.get_combine_symbols_from_JSON_value(value));
        }

        CJSON_CombineSymbols_Type no_reverse(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::Reverse:
                return CJSON_CombineSymbols_Type::None;
            case CJSON_CombineSymbols_Type::ReverseDefault:
                return CJSON_CombineSymbols_Type::Default;
            case CJSON_CombineSymbols_Type::ReverseOverride:
                return CJSON_CombineSymbols_Type::Override;
            case CJSON_CombineSymbols_Type::ReverseMerge:
                return CJSON_CombineSymbols_Type::Merge;
            case CJSON_CombineSymbols_Type::ReverseInsert:
                return CJSON_CombineSymbols_Type::Insert;
            default:
                return combine_symbols;
            }
        }

        CJSON_CombineSymbols_Type for_value(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::Reverse:
                return CJSON_CombineSymbols_Type::ReverseDefault;
            case CJSON_CombineSymbols_Type::None:
                return CJSON_CombineSymbols_Type::Default;
            case CJSON_CombineSymbols_Type::Delete:
                return CJSON_CombineSymbols_Type::Default;
            default:
                return combine_symbols;
            }
        }

        CJSON_CombineSymbols_Type for_no_value(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::Default: case CJSON_CombineSymbols_Type::Override: case CJSON_CombineSymbols_Type::Merge: case CJSON_CombineSymbols_Type::Insert:
                return CJSON_CombineSymbols_Type::None;
            case CJSON_CombineSymbols_Type::ReverseDefault: case CJSON_CombineSymbols_Type::ReverseOverride: case CJSON_CombineSymbols_Type::ReverseMerge: case CJSON_CombineSymbols_Type::ReverseInsert:
                return CJSON_CombineSymbols_Type::Reverse;
            default:
                return combine_symbols;
            }
        }

        CJSON_Value_Type combine_simple(const CJSON_Value_Type& LHS, CJSON_CombineSymbols_Type LHS_combine_symbols, const CJSON_Value_Type& RHS, CJSON_CombineSymbols_Type RHS_combine_symbols){
            if(!has_value(LHS)){
                if(!has_value(RHS))
                    return parsing_processor.copy_JSON_value(RHS, CJSON_CombineSymbols_Type::None);
                else
                    return parsing_processor.copy_JSON_value(RHS, CJSON_CombineSymbols_Type::Default);
            }
            if(!has_value(RHS)){
                return parsing_processor.copy_JSON_value(LHS, CJSON_CombineSymbols_Type::Default);
            }

            switch(RHS_combine_symbols){
            case CJSON_CombineSymbols_Type::Default: case CJSON_CombineSymbols_Type::Override: case CJSON_CombineSymbols_Type::Merge:
                return parsing_processor.copy_JSON_value(RHS, CJSON_CombineSymbols_Type::Default);
            case CJSON_CombineSymbols_Type::Insert:
                return parsing_processor.copy_JSON_value(RHS, CJSON_CombineSymbols_Type::Default);
            case CJSON_CombineSymbols_Type::ReverseDefault: case CJSON_CombineSymbols_Type::ReverseOverride: case CJSON_CombineSymbols_Type::ReverseMerge:
                return parsing_processor.copy_JSON_value(LHS, CJSON_CombineSymbols_Type::Default);
            case CJSON_CombineSymbols_Type::ReverseInsert:
                return parsing_processor.copy_JSON_value(LHS, CJSON_CombineSymbols_Type::Default);
            default:
                return parsing_processor.convert_empty_value_to_JSON_value(CJSON_CombineSymbols_Type::Default); /* should never happen */
            }
        }

        CJSON_Value_Type combine_lists(const CJSON_Value_Type& LHS, CJSON_CombineSymbols_Type LHS_combine_symbols, const CJSON_Value_Type& RHS, CJSON_CombineSymbols_Type RHS_combine_symbols){
            /* get pointers to both value lists and swap them if we have a reversed operator */
            auto list_LHS = &parsing_processor.get_value_list_from_JSON_list_value(LHS);
            auto list_RHS = &parsing_processor.get_value_list_from_JSON_list_value(RHS);
            if(is_reverse(RHS_combine_symbols)){
                std::swap(list_LHS, list_RHS);
                RHS_combine_symbols = no_reverse(RHS_combine_symbols);
            }

            /* handle reverse symbols on elements of both lists */
            auto olit = list_LHS->begin();
            auto olend = list_LHS->end();
            auto orit = list_RHS->begin();
            auto orend = list_RHS->end();
            CJSON_ReferenceValueList_Type llist;
            CJSON_ReferenceValueList_Type rlist;
            while(olit!=olend && orit!=orend){
                auto lsymbols = parsing_processor.get_combine_symbols_from_JSON_value(*olit);
                auto rsymbols = parsing_processor.get_combine_symbols_from_JSON_value(*orit);
                if(lsymbols == CJSON_CombineSymbols_Type::Reverse){
                    parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*orit), CJSON_CombineSymbols_Type::Default);
                    parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*orit), no_reverse(rsymbols));
                } else if(rsymbols == CJSON_CombineSymbols_Type::Reverse){
                    parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*olit), no_reverse(lsymbols));
                    parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*olit), CJSON_CombineSymbols_Type::Default);
                } else {
                    if(is_reverse(lsymbols) == is_reverse(rsymbols)){
                        parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*olit), no_reverse(lsymbols));
                        parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*orit), no_reverse(rsymbols));
                    } else {
                        if(has_value(*orit))
                            parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*orit), for_value(no_reverse(lsymbols)));
                        else
                            parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*olit), for_no_value(no_reverse(lsymbols)));
                        if(has_value(*olit))
                            parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*olit), for_value(no_reverse(rsymbols)));
                        else
                            parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*orit), for_no_value(no_reverse(rsymbols)));
                    }
                }
                olit++;
                orit++;
            }
            for(; olit!=olend; ++olit){
                parsing_processor.insert_value_reference_to_reference_value_list(llist, &(*olit), no_reverse(parsing_processor.get_combine_symbols_from_JSON_value(*olit)));
            }
            for(; orit!=orend; ++orit){
                parsing_processor.insert_value_reference_to_reference_value_list(rlist, &(*orit), no_reverse(parsing_processor.get_combine_symbols_from_JSON_value(*orit)));
            }

            /* perform the combination */
            auto lit = llist.begin();
            auto lend = llist.end();
            auto rit = rlist.begin();
            auto rend = rlist.end();
            CJSON_ValueList_Type result_values;
            switch(RHS_combine_symbols){
                case CJSON_CombineSymbols_Type::Default: case CJSON_CombineSymbols_Type::Merge:{
                    while(lit!=lend && rit!=rend){
                        if(lit->second != CJSON_CombineSymbols_Type::Delete && rit->second != CJSON_CombineSymbols_Type::Delete && (has_value(lit->second) || has_value(rit->second)))
                            parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, combine(*lit->first, lit->second, *rit->first, rit->second));
                        lit++;
                        rit++;
                    }
                    for(;lit!=lend; ++lit){
                        if(lit->second != CJSON_CombineSymbols_Type::Delete)
                            parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*lit->first, CJSON_CombineSymbols_Type::Default));

                    }
                    for(;rit!=rend; ++rit){
                        if(rit->second != CJSON_CombineSymbols_Type::Delete)
                            parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*rit->first, CJSON_CombineSymbols_Type::Default));
                    }
                } break;
                case CJSON_CombineSymbols_Type::Override:{
                    while(lit!=lend && rit!=rend){
                        if(lit->second != CJSON_CombineSymbols_Type::Delete && rit->second != CJSON_CombineSymbols_Type::Delete && has_value(rit->second))
                            parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*rit->first, CJSON_CombineSymbols_Type::Default));
                        lit++;
                        rit++;
                    }
                    for(;rit!=rend; ++rit){
                        if(rit->second != CJSON_CombineSymbols_Type::Delete && has_value(rit->second))
                            parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*rit->first, CJSON_CombineSymbols_Type::Default));
                    }
                } break;
                case CJSON_CombineSymbols_Type::Insert:{
                    int lhs_deletes = 0;
                    int rhs_deletes = 0;
                    int lhs_inserts = 0;

                    /* dry run */
                    for(;lit!=lend; ++lit){
                        if(parsing_processor.get_combine_symbols_from_JSON_value(*lit->first) != CJSON_CombineSymbols_Type::Delete && has_value(lit->second)){
                            lhs_inserts++;
                            lhs_deletes = 0;
                        } else
                            lhs_deletes++;
                    }
                    int total_lhs_deletes = lhs_deletes;
                    bool first_non_delete = false;
                    for(;rit!=rend; ++rit){
                        if(parsing_processor.get_combine_symbols_from_JSON_value(*rit->first) != CJSON_CombineSymbols_Type::Delete && has_value(rit->second)){
                            if(lhs_deletes==0){
                                first_non_delete = true;
                            } else {
                                lhs_deletes--;
                            }
                        } else if(!first_non_delete)
                            rhs_deletes++;
                    }

                    /* concatenation */
                    lit = llist.begin();
                    rit = rlist.begin();
                    lhs_deletes = total_lhs_deletes;
                    lhs_inserts = lhs_inserts - rhs_deletes;
                    for(;lit!=lend; ++lit){
                        if(parsing_processor.get_combine_symbols_from_JSON_value(*lit->first) != CJSON_CombineSymbols_Type::Delete && has_value(lit->second)){
                            if(lhs_inserts>0){
                                parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*lit->first, CJSON_CombineSymbols_Type::Default));
                                lhs_inserts--;
                            }
                        }
                    }
                    for(;rit!=rend; ++rit){
                        if(parsing_processor.get_combine_symbols_from_JSON_value(*rit->first) != CJSON_CombineSymbols_Type::Delete && has_value(rit->second)){
                            if(lhs_deletes == 0)
                                parsing_processor.insert_JSON_value_to_JSON_value_list(result_values, parsing_processor.copy_JSON_value(*rit->first, CJSON_CombineSymbols_Type::Default));
                            else
                                lhs_deletes--;
                        }
                    }
                } break;
                default:
                    break;
            }
            return parsing_processor.convert_JSON_value_list_to_JSON_list_value(std::move(result_values), CJSON_CombineSymbols_Type::Default);
        }

        CJSON_Value_Type combine_objects(const CJSON_Value_Type& LHS, CJSON_CombineSymbols_Type LHS_combine_symbols, const CJSON_Value_Type& RHS, CJSON_CombineSymbols_Type RHS_combine_symbols){
            /* get pointers to both objects' properties and swap them if we have a reversed operator */
            auto properties_LHS = &parsing_processor.get_property_store_from_JSON_object_value(LHS);
            auto properties_RHS = &parsing_processor.get_property_store_from_JSON_object_value(RHS);
            if(is_reverse(RHS_combine_symbols)){
                std::swap(properties_LHS, properties_RHS);
                RHS_combine_symbols = no_reverse(RHS_combine_symbols);
            }

            /* handle reverse symbols on properties of both objects */
            CJSON_ReferencePropertyStore_Type lprops;
            CJSON_ReferencePropertyStore_Type rprops;
            for(auto olit=properties_LHS->begin(); olit!=properties_LHS->end(); olit++){
                auto orit = properties_RHS->find(std::get<0>(*olit));
                if(orit != properties_RHS->end()){
                    auto lsymbols = parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*olit));
                    auto rsymbols = parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*orit));
                    if(lsymbols == CJSON_CombineSymbols_Type::Reverse){
                        parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*orit), CJSON_CombineSymbols_Type::Default);
                        parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*orit), no_reverse(rsymbols));
                    } else if(rsymbols == CJSON_CombineSymbols_Type::Reverse){
                        parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*olit), no_reverse(lsymbols));
                        parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*olit), CJSON_CombineSymbols_Type::Default);
                    } else {
                        if(is_reverse(lsymbols) == is_reverse(rsymbols)){
                            parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*olit), no_reverse(lsymbols));
                            parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*orit), no_reverse(rsymbols));
                        } else {
                            if(has_value(std::get<1>(*orit)))
                                parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*orit), for_value(no_reverse(lsymbols)));
                            else
                                parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*olit), for_no_value(no_reverse(lsymbols)));
                            if(has_value(std::get<1>(*olit)))
                                parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*olit), for_value(no_reverse(rsymbols)));
                            else
                                parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*orit), for_no_value(no_reverse(rsymbols)));
                        }
                    }
                } else {
                    auto lsymbols = parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*olit));
                    if(is_reverse(lsymbols))
                        parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*olit), &std::get<1>(*olit), no_reverse(lsymbols));
                    else
                        parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*olit), &std::get<1>(*olit), no_reverse(lsymbols));
                }
            }
            for(auto orit=properties_RHS->begin(); orit!=properties_RHS->end(); orit++){
                auto olit = properties_LHS->find(std::get<0>(*orit));
                if(olit == properties_LHS->end()){
                    if(is_reverse(parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*orit))))
                        parsing_processor.insert_property_reference_to_reference_property_store(lprops, std::get<0>(*orit), &std::get<1>(*orit), no_reverse(parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*orit))));
                    else
                        parsing_processor.insert_property_reference_to_reference_property_store(rprops, std::get<0>(*orit), &std::get<1>(*orit), no_reverse(parsing_processor.get_combine_symbols_from_JSON_value(std::get<1>(*orit))));
                }
            }

            /* perform the combination */
            CJSON_PropertyStore_Type result_properties;
            switch(RHS_combine_symbols){
                case CJSON_CombineSymbols_Type::Override:{
                    for(auto rit = rprops.begin(); rit!=rprops.end(); ++rit){
                        if(std::get<1>(*rit).second != CJSON_CombineSymbols_Type::Delete && has_value(*std::get<1>(*rit).first))
                            parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*rit), parsing_processor.copy_JSON_value(*std::get<1>(*rit).first, CJSON_CombineSymbols_Type::Default));
                    }
                } break;
                case CJSON_CombineSymbols_Type::Merge: case CJSON_CombineSymbols_Type::Default:{
                    for(auto lit = lprops.begin(); lit!=lprops.end(); ++lit){
                        auto rit = rprops.find(std::get<0>(*lit));
                        if(rit!=rprops.end()){
                            if(std::get<1>(*lit).second != CJSON_CombineSymbols_Type::Delete && std::get<1>(*rit).second != CJSON_CombineSymbols_Type::Delete && (has_value(*std::get<1>(*lit).first) || has_value(*std::get<1>(*rit).first)))
                                parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*rit), combine(*std::get<1>(*lit).first, std::get<1>(*lit).second, *std::get<1>(*rit).first, std::get<1>(*rit).second));
                        } else {
                            if(std::get<1>(*lit).second != CJSON_CombineSymbols_Type::Delete && has_value(*std::get<1>(*lit).first))
                                parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*lit), parsing_processor.copy_JSON_value(*std::get<1>(*lit).first, CJSON_CombineSymbols_Type::Default));
                        }
                    }
                    for(auto rit = rprops.begin(); rit!=rprops.end(); ++rit){
                        auto lit = lprops.find(std::get<0>(*rit));
                        if(lit==lprops.end()){
                            if(std::get<1>(*rit).second != CJSON_CombineSymbols_Type::Delete && has_value(*std::get<1>(*rit).first))
                                parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*rit), parsing_processor.copy_JSON_value(*std::get<1>(*rit).first, CJSON_CombineSymbols_Type::Default));
                        }
                    }
                } break;
                case CJSON_CombineSymbols_Type::Insert:{
                    for(auto lit = lprops.begin(); lit!=lprops.end(); ++lit){
                        if(std::get<1>(*lit).second != CJSON_CombineSymbols_Type::Delete && has_value(*std::get<1>(*lit).first))
                            parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*lit), parsing_processor.copy_JSON_value(*std::get<1>(*lit).first, CJSON_CombineSymbols_Type::Default));
                    }
                    for(auto rit = rprops.begin(); rit!=rprops.end(); ++rit){
                        auto lit = lprops.find(std::get<0>(*rit));
                        if(lit==lprops.end()){
                            if(std::get<1>(*rit).second != CJSON_CombineSymbols_Type::Delete && has_value(*std::get<1>(*rit).first))
                                parsing_processor.insert_JSON_property_to_JSON_property_store(result_properties, std::get<0>(*rit), parsing_processor.copy_JSON_value(*std::get<1>(*rit).first, CJSON_CombineSymbols_Type::Default));
                        }
                    }
                } break;
                default:
                    break;
            }
            return parsing_processor.convert_JSON_property_store_to_JSON_object_value(std::move(result_properties), CJSON_CombineSymbols_Type::Default);
        }

        CJSON_Value_Type combine(const CJSON_Value_Type& LHS, CJSON_CombineSymbols_Type LHS_combine_symbols, const CJSON_Value_Type& RHS, CJSON_CombineSymbols_Type RHS_combine_symbols){
            if((!has_value(LHS)) || (!has_value(RHS)))
                return combine_simple(LHS, LHS_combine_symbols, RHS, RHS_combine_symbols);
            else if(parsing_processor.is_CJSON_value_list(LHS) && parsing_processor.is_CJSON_value_list(RHS))
                return combine_lists(LHS, LHS_combine_symbols, RHS, RHS_combine_symbols);
            else if(parsing_processor.is_CJSON_value_object(LHS) && parsing_processor.is_CJSON_value_object(RHS))
                return combine_objects(LHS, LHS_combine_symbols, RHS, RHS_combine_symbols);
            else
                return combine_simple(LHS, LHS_combine_symbols, RHS, RHS_combine_symbols);
        }

        CJSON_Value_Type combine(const CJSON_Value_Type& LHS, const CJSON_Value_Type& RHS){
            return combine(LHS, parsing_processor.get_combine_symbols_from_JSON_value(LHS), RHS, parsing_processor.get_combine_symbols_from_JSON_value(RHS));
        }
    };

}


#endif
