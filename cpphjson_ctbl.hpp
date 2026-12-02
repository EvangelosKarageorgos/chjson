/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CHJSON_CPPHJSON_CTBL_HPP
#define CHJSON_CPPHJSON_CTBL_HPP

#include "cpphjson_cjson.hpp"

namespace cpphjson{

    struct CPPHJSON_CTBL_Placeholder{
        CPPHJSON_CTBL_Placeholder() : reverse_input(false), reverse_output(false), residual_elements(true), exclude(false), enable_range_from(false), range_from(0), enable_range_to(false), range_to(0){}
        bool reverse_input;     /* reverse the order of input elements */
        bool reverse_output;    /* reverse the order of output elements */
        bool residual_elements; /* for elements not referenced by any other placeholder */
        bool exclude;           /* exclude the element(s) */
        bool enable_range_from; /* range from is enabled */
        int range_from;         /* element from (0 is the question mark (from the first element), >0 is the n'th element starting from index 1, <0 is the n'th element from the end where -1 is the last element) */
        bool enable_range_to;   /* range to is enabled */
        int range_to;           /* element to   (0 is the question mark (to the last element), >0 is the n'th element starting from index 1, <0 is the n'th element from the end where -1 is the last element) */

        std::pair<int, int> get_element_range(size_t input_size) const{
            int element_from;
            int element_to;
            if(enable_range_from && !enable_range_to){
                element_from = range_from == 0 ? 0 : (range_from < 0 ? (int)input_size + range_from : range_from - 1);
                if(element_from < 0 || element_from >= (int)input_size)
                    return {-1, -1}; /* no element */
                if(reverse_input)
                    return {(int)input_size - 1 - element_from, (int)input_size - 1 - element_from};
                else
                    return {element_from, element_from};
            } else if(enable_range_from && enable_range_to){
                element_from = range_from == 0 ? 0 : (range_from < 0 ? (int)input_size + range_from : range_from - 1);
                element_to = range_to == 0 ? ((int)input_size - 1) : (range_to < 0 ? (int)input_size + range_to : range_to - 1);
                if(element_from >= (int)input_size)
                    element_from = (int)input_size - 1;
                if(element_to >= (int)input_size)
                    element_to = (int)input_size - 1;
                if(element_from < 0)
                    element_from = 0;
                if(element_to < 0)
                    element_to = 0;
                if(reverse_input)
                    return {(int)input_size - 1 - element_from, (int)input_size - 1 - element_to};
                else
                    return {element_from, element_to};
            } else {
                return {-1, -1}; /* no element */
            }
        }
    };

    enum class CPPHJSON_CTBL_ItemType{
        element_definition,     /* element definition e.g. [[tag]] */
        element_template,       /* element that is descendant of an element definition */
        element_placeholder,    /* stand-alone placeholder e.g. <1:2> */
        element_scope,          /* element scope e.g. (| ... |) */
        element                 /* element that is not a descendant of an element definition */
    };

    template<
        typename CP,            /* CJSON parsing processor class */
        typename EDI = void,    /* CTBL element definition type */
        typename ETI = void,    /* CTBL element template type */
        typename EPI = void,    /* CTBL element placeholder type */
        typename ESI = void,    /* CTBL element scope type */
        typename EI = void,     /* CTBL element type */

        typename ID = void,     /* identifier type, usually a type of string */
        typename S = void,      /* CTBL scope type */
        typename RL = void      /* CTBL result list type */
    >
    struct CPPHJSON_CTBL_Parsing_Processor{
        typedef CP CJSON_ParsingProcessor;
        typedef typename CJSON_ParsingProcessor::CJSON_Value_Type CJSON_Value_Type;

        typedef EDI CTBL_Element_Definition_Type;
        typedef ETI CTBL_Element_Template_Type;
        typedef EPI CTBL_Element_Placeholder_Type;
        typedef ESI CTBL_Element_Scope_Type;
        typedef EI CTBL_Element_Type;

        typedef ID CTBL_Identifier_Type;
        typedef S CTBL_Scope_Type;
        typedef RL CTBL_Result_List_Type;

        void prepare_for_parsing() {}

        CTBL_Element_Definition_Type create_element_definition(CTBL_Scope_Type& scope){return CTBL_Element_Definition_Type();}

        CTBL_Element_Template_Type create_element_template(CTBL_Scope_Type& scope){return CTBL_Element_Template_Type();}

        CTBL_Element_Placeholder_Type create_element_placeholder(CTBL_Scope_Type& scope){return CTBL_Element_Placeholder_Type();}

        CTBL_Element_Scope_Type create_element_scope(CTBL_Scope_Type& scope){return CTBL_Element_Scope_Type();}

        CTBL_Element_Type create_element(CTBL_Scope_Type& scope){return CTBL_Element_Type();}

        /* --------- tag processing ---------- */

        CTBL_Identifier_Type convert_token_to_identifier(CHJSON_Token *token){return CTBL_Identifier_Type();}

        CTBL_Identifier_Type convert_string_to_identifier(const char* identifier){return CTBL_Identifier_Type(identifier);}

        bool add_element_definition_inherits(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){return true;};

        bool add_element_template_inherits(CTBL_Scope_Type& scope, CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){return true;};

        bool add_element_inherits(CTBL_Scope_Type& scope, CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){return true;};

        void add_element_definition_index(CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){};

        void add_element_template_index(CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){};

        void add_element_index(CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){};

        bool set_element_id(CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){return true;};

        void set_element_definition_name(CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){};

        void set_element_template_placeholder(CTBL_Element_Template_Type& element_template, const CPPHJSON_CTBL_Placeholder& placeholder){};

        void set_element_placeholder_placeholder(CTBL_Element_Placeholder_Type& element_placeholder, const CPPHJSON_CTBL_Placeholder& placeholder){};

        /* --------- properties processing ---------- */

        void set_element_definition_properties(CTBL_Element_Definition_Type& element_definition, CJSON_Value_Type&& cjson_value){};

        void set_element_template_properties(CTBL_Element_Template_Type& element_template, CJSON_Value_Type&& cjson_value){};

        void set_element_properties(CTBL_Element_Type& element, CJSON_Value_Type&& cjson_value){};

        CJSON_Value_Type create_string_property(const char* property_key, CHJSON_Token *token){};

        /* --------- assemble children ---------- */

        void add_element_definition_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Definition_Type&& element_definition){};

        void add_element_template_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Template_Type&& element_template){};

        void add_element_placeholder_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Placeholder_Type&& element_placeholder){};

        void add_element_scope_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Scope_Type&& element_scope){};

        void add_element_definition_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Definition_Type&& element_definition){};

        void add_element_template_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Template_Type&& element_template){};

        void add_element_placeholder_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Placeholder_Type&& element_placeholder){};

        void add_element_scope_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Scope_Type&& element_scope){};

        void add_element_definition_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Definition_Type&& element_definition){};

        void add_element_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Type&& element){};

        void add_element_scope_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Scope_Type&& element_scope){};

        void add_element_definition_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Definition_Type&& element_definition){};

        void add_element_template_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Template_Type&& element_template){};

        void add_element_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Type&& element){};

        void add_element_placeholder_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Placeholder_Type&& element_placeholder){};

        void add_element_scope_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Scope_Type&& element_scope){};

        void add_element_definition_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Definition_Type&& element_definition){};

        void add_element_template_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Template_Type&& element_template){};

        void add_element_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Type&& element){};

        void add_element_scope_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Scope_Type&& element){};

        void add_element_placeholder_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Placeholder_Type&& element_placeholder){};

        /* ---------- scope management ---------- */

        CTBL_Scope_Type create_scope(){return CTBL_Scope_Type();};

        CTBL_Scope_Type clone_scope(CTBL_Scope_Type& scope){return CTBL_Scope_Type(scope);};

        CTBL_Scope_Type create_scope_reference(CTBL_Scope_Type& scope){return scope;};

        CTBL_Scope_Type insert_element_definition_into_scope(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, bool after_element_definition){};
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_CTBL_Parsing_Processor<B, void, void, void, void, void, void, void, void>: public CPPHJSON_CTBL_Parsing_Processor<typename B::CJSON_ParsingProcessor, typename B::CTBL_Element_Definition_Type, typename B::CTBL_Element_Template_Type, typename B::CTBL_Element_Placeholder_Type, typename B::CTBL_Element_Scope_Type, typename B::CTBL_Element_Type, typename B::CTBL_Identifier_Type, typename B::CTBL_Scope_Type, typename B::CTBL_Result_List_Type> {};

    template<typename CP, typename EDI, typename ETI, typename EPI, typename ESI, typename EI, typename ID, typename S, typename RL>
    struct CPPHJSON_CTBL_Parsing_Processor_Type_Bundle{
        typedef CP CJSON_ParsingProcessor;
        typedef EDI CTBL_Element_Definition_Type;
        typedef ETI CTBL_Element_Template_Type;
        typedef EPI CTBL_Element_Placeholder_Type;
        typedef ESI CTBL_Element_Scope_Type;
        typedef EI CTBL_Element_Type;
        typedef ID CTBL_Identifier_Type;
        typedef S CTBL_Scope_Type;
        typedef RL CTBL_Result_List_Type;
    };

    template<typename ParsingProcessor>
    struct CPPHJSON_CTBL_Parsing_Token_Consumer{
        typedef typename ParsingProcessor::CJSON_ParsingProcessor CJSON_ParsingProcessor;
        typedef typename CJSON_ParsingProcessor::CJSON_Value_Type CJSON_Value_Type;

        typedef typename ParsingProcessor::CTBL_Element_Definition_Type CTBL_Element_Definition_Type;
        typedef typename ParsingProcessor::CTBL_Element_Template_Type CTBL_Element_Template_Type;
        typedef typename ParsingProcessor::CTBL_Element_Placeholder_Type CTBL_Element_Placeholder_Type;
        typedef typename ParsingProcessor::CTBL_Element_Scope_Type CTBL_Element_Scope_Type;
        typedef typename ParsingProcessor::CTBL_Element_Type CTBL_Element_Type;

        typedef typename ParsingProcessor::CTBL_Identifier_Type CTBL_Identifier_Type;
        typedef typename ParsingProcessor::CTBL_Scope_Type CTBL_Scope_Type;
        typedef typename ParsingProcessor::CTBL_Result_List_Type CTBL_Result_List_Type;

        class CJsonCtblTokenConsumer : public CPPHJSON_CJSON_Parsing_Token_Consumer<CJSON_ParsingProcessor>{
        public:
            void handle_error(size_t offset, const char* error_msg){
                this->error_offset = offset;
                this->error_msg = error_msg;
            }
            size_t error_offset;
            const char* error_msg;
        } cjson_parser;

        enum class Space{
            Open,
            ElementTag,
            ElementDefinitionTag,
            ElementTemplateTag,
            GenericChildren,
            TextSegment,
            Placeholder,
            CJSON
        };
        enum class TagExpects{
            Open,
            Placeholder,
            Id,
            Inherits,
            Index
        };
        enum class ItemCreated{
            None,
            ElementDefinition,
            ElementTemplate,
            ElementPlaceholder,
            ElementScope,
            Element
        };

        struct ParsingStateItem{
            ParsingStateItem() : space(Space::Open), tag_expects(TagExpects::Open), previous_item_created(ItemCreated::None), item_created(ItemCreated::None), under_definition(false){}
            ParsingStateItem(Space space) : space(space), tag_expects(TagExpects::Open), previous_item_created(ItemCreated::None), item_created(ItemCreated::None), under_definition(false){}
            ParsingStateItem(Space space, bool under_definition) : space(space), tag_expects(TagExpects::Open), previous_item_created(ItemCreated::None), item_created(ItemCreated::None), under_definition(under_definition){}
            ParsingStateItem(ParsingStateItem&& src) : space(src.space), tag_expects(src.tag_expects), previous_item_created(src.previous_item_created), item_created(src.item_created), under_definition(src.under_definition), element_definition(std::move(src.element_definition)), element_template(std::move(src.element_template)), element_placeholder(std::move(src.element_placeholder)), element_scope(std::move(src.element_scope)), element(std::move(src.element)), scope(std::move(src.scope)){}
            Space space;
            TagExpects tag_expects;
            ItemCreated previous_item_created;
            ItemCreated item_created;
            bool under_definition;
            CTBL_Element_Definition_Type element_definition;
            CTBL_Element_Template_Type element_template;
            CTBL_Element_Placeholder_Type element_placeholder;
            CTBL_Element_Scope_Type element_scope;
            CTBL_Element_Type element;
            CTBL_Scope_Type scope;
        };

        virtual void handle_error(size_t offset, const char* error_msg) {}

        CPPHJSON_CTBL_Parsing_Token_Consumer(const ParsingProcessor& parsing_processor) : parsing_processor(parsing_processor) {}
        CPPHJSON_CTBL_Parsing_Token_Consumer(ParsingProcessor&& parsing_processor=ParsingProcessor()) : parsing_processor(std::move(parsing_processor)) {}

		bool stop_after_break = false;

        ParsingProcessor parsing_processor;

        void prepare_for_parsing(bool under_definition=false){
            in_json = false;
            c_braces = 0;
            result_list.clear();
            placeholder = CPPHJSON_CTBL_Placeholder();
            item_stack.resize(0);
            item_stack.emplace_back();
            item_stack[0].scope = parsing_processor.create_scope();
            item_stack[0].under_definition = under_definition;
            parsing_processor.prepare_for_parsing();
        }

        void prepare_for_parsing(const CTBL_Scope_Type& scope, bool under_definition=false){
            in_json = false;
            c_braces = 0;
            result_list.clear();
            placeholder = CPPHJSON_CTBL_Placeholder();
            item_stack.resize(0);
            item_stack.emplace_back();
            item_stack[0].scope = scope;
            if(!item_stack[0].scope)
                item_stack[0].scope = parsing_processor.create_scope();
            item_stack[0].under_definition = under_definition;
            parsing_processor.prepare_for_parsing();
        }

        void prepare_for_parsing(CTBL_Scope_Type&& scope, bool under_definition=false){
            in_json = false;
            c_braces = 0;
            result_list.clear();
            placeholder = CPPHJSON_CTBL_Placeholder();
            item_stack.resize(0);
            item_stack.emplace_back();
            item_stack[0].scope = std::move(scope);
            if(!item_stack[0].scope)
                item_stack[0].scope = parsing_processor.create_scope();
            item_stack[0].under_definition = under_definition;
            parsing_processor.prepare_for_parsing();
        }

        void set_under_definition(bool under_definition){
            item_stack[0].under_definition = under_definition;
        }

        bool in_json;
        size_t c_braces;
        CPPHJSON_CTBL_Placeholder placeholder;
        CTBL_Identifier_Type temp_identifier;
        bool read_temp_identifier;
        size_t temp_identifier_offset;

        CTBL_Result_List_Type result_list;

        std::vector<ParsingStateItem> item_stack;

        void start_handling_json(){
            cjson_parser.prepare_for_parsing();
            in_json = true;
            c_braces = 0;
        }

        void stop_handling_json(){
            ParsingStateItem *state_item = &item_stack[item_stack.size()-1];
            switch(state_item->item_created){
            case ItemCreated::ElementDefinition:
                parsing_processor.set_element_definition_properties(state_item->element_definition, std::move(cjson_parser.values[0]));
                break;
            case ItemCreated::ElementTemplate:
                parsing_processor.set_element_template_properties(state_item->element_template, std::move(cjson_parser.values[0]));
                break;
            case ItemCreated::Element:
                parsing_processor.set_element_properties(state_item->element, std::move(cjson_parser.values[0]));
                break;
            default:
                break;
            }
            in_json = false;
        }

        bool handle_json(size_t &i, CHJSON_Token* results, size_t n_results){
            size_t end_index = n_results-1;
            bool has_ended = false;
            for(size_t j=i; j<n_results; j++){
                if(results[j].token_type == CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN){
                    c_braces++;
                }
                else if(results[j].token_type == CHJSON_TOKEN_JSON_CURLY_BRACE_CLOSE){
                    c_braces--;
                    if(c_braces == 0){
                        end_index = j;
                        has_ended = true;
                        break;
                    }
                }
            }
            bool res = cjson_parser(&results[i], end_index+1-i);
            if(!res)
                return res;
            i = end_index;
            if(has_ended){
                stop_handling_json();
            }
            return res;
        }

        void complete_created_item(){
            ParsingStateItem *state_item = &item_stack[item_stack.size()-1];
            if(state_item->item_created != ItemCreated::None){
                switch(state_item->space){
                case Space::Open:
                    switch(state_item->item_created){
                    case ItemCreated::ElementDefinition:
                        state_item->scope = parsing_processor.insert_element_definition_into_scope(state_item->scope, state_item->element_definition, state_item->previous_item_created==ItemCreated::ElementDefinition);
                        parsing_processor.add_element_definition_to_result_list(result_list, std::move(state_item->element_definition));
                        break;
                    case ItemCreated::ElementTemplate:
                        parsing_processor.add_element_template_to_result_list(result_list, std::move(state_item->element_template));
                        break;
                    case ItemCreated::ElementPlaceholder:
                        parsing_processor.add_element_placeholder_to_result_list(result_list, std::move(state_item->element_placeholder));
                        break;
                    case ItemCreated::ElementScope:
                        parsing_processor.add_element_scope_to_result_list(result_list, std::move(state_item->element_scope));
                        break;
                    case ItemCreated::Element:
                        parsing_processor.add_element_to_result_list(result_list, std::move(state_item->element));
                        break;
                    default:
                        break;
                    }
                    break;
                case Space::GenericChildren:
                    switch(state_item->item_created){
                        case ItemCreated::ElementDefinition:
                            state_item->scope = parsing_processor.insert_element_definition_into_scope(state_item->scope, state_item->element_definition, state_item->previous_item_created==ItemCreated::ElementDefinition);
                            switch(item_stack[item_stack.size()-2].item_created){
                                case ItemCreated::ElementDefinition:
                                    parsing_processor.add_element_definition_to_element_definition_children(item_stack[item_stack.size()-2].element_definition, std::move(state_item->element_definition));
                                    break;
                                case ItemCreated::ElementTemplate:
                                    parsing_processor.add_element_definition_to_element_template_children(item_stack[item_stack.size()-2].element_template, std::move(state_item->element_definition));
                                    break;
                                case ItemCreated::ElementScope:
                                    parsing_processor.add_element_definition_to_element_scope_children(item_stack[item_stack.size()-2].element_scope, std::move(state_item->element_definition));
                                    break;
                                case ItemCreated::Element:
                                    parsing_processor.add_element_definition_to_element_children(item_stack[item_stack.size()-2].element, std::move(state_item->element_definition));
                                    break;
                                default:
                                    break;
                            }
                            break;
                        case ItemCreated::ElementTemplate:
                            switch(item_stack[item_stack.size()-2].item_created){
                                case ItemCreated::ElementDefinition:
                                    parsing_processor.add_element_template_to_element_definition_children(item_stack[item_stack.size()-2].element_definition, std::move(state_item->element_template));
                                    break;
                                case ItemCreated::ElementTemplate:
                                    parsing_processor.add_element_template_to_element_template_children(item_stack[item_stack.size()-2].element_template, std::move(state_item->element_template));
                                    break;
                                case ItemCreated::ElementScope:
                                    parsing_processor.add_element_template_to_element_scope_children(item_stack[item_stack.size()-2].element_scope, std::move(state_item->element_template));
                                    break;
                                case ItemCreated::Element:
                                    // invalid
                                    break;
                                default:
                                    break;
                            }
                            break;
                        case ItemCreated::ElementScope:
                            switch(item_stack[item_stack.size()-2].item_created){
                                case ItemCreated::ElementDefinition:
                                    parsing_processor.add_element_scope_to_element_definition_children(item_stack[item_stack.size()-2].element_definition, std::move(state_item->element_scope));
                                    break;
                                case ItemCreated::ElementTemplate:
                                    parsing_processor.add_element_scope_to_element_template_children(item_stack[item_stack.size()-2].element_template, std::move(state_item->element_scope));
                                    break;
                                case ItemCreated::ElementScope:
                                    parsing_processor.add_element_scope_to_element_scope_children(item_stack[item_stack.size()-2].element_scope, std::move(state_item->element_scope));
                                    break;
                                case ItemCreated::Element:
                                    parsing_processor.add_element_scope_to_element_children(item_stack[item_stack.size()-2].element, std::move(state_item->element_scope));
                                    break;
                                default:
                                    break;
                            }
                            break;
                        case ItemCreated::Element:
                            switch(item_stack[item_stack.size()-2].item_created){
                                case ItemCreated::ElementDefinition:
                                    // invalid
                                    break;
                                case ItemCreated::ElementTemplate:
                                    // invalid
                                    break;
                                case ItemCreated::ElementScope:
                                    parsing_processor.add_element_to_element_scope_children(item_stack[item_stack.size()-2].element_scope, std::move(state_item->element));
                                    break;
                                case ItemCreated::Element:
                                    parsing_processor.add_element_to_element_children(item_stack[item_stack.size()-2].element, std::move(state_item->element));
                                    break;
                                default:
                                    break;
                            }
                            break;
                        case ItemCreated::ElementPlaceholder:
                            switch(item_stack[item_stack.size()-2].item_created){
                                case ItemCreated::ElementDefinition:
                                    parsing_processor.add_element_placeholder_to_element_definition_children(item_stack[item_stack.size()-2].element_definition, std::move(state_item->element_placeholder));
                                    break;
                                case ItemCreated::ElementTemplate:
                                    parsing_processor.add_element_placeholder_to_element_template_children(item_stack[item_stack.size()-2].element_template, std::move(state_item->element_placeholder));
                                    break;
                                case ItemCreated::ElementScope:
                                    parsing_processor.add_element_placeholder_to_element_scope_children(item_stack[item_stack.size()-2].element_scope, std::move(state_item->element_placeholder));
                                    break;
                                case ItemCreated::Element:
                                    // invalid
                                    break;
                                default:
                                    break;
                            }
                            break;

                        default:
                            break;
                    }
                    break;
                case Space::TextSegment:
                    switch(item_stack[item_stack.size()-2].space){
                    case Space::Open:
                        switch(state_item->item_created){
                        case ItemCreated::ElementTemplate:
                            parsing_processor.add_element_template_to_result_list(result_list, std::move(state_item->element_template));
                            break;
                        case ItemCreated::Element:
                            parsing_processor.add_element_to_result_list(result_list, std::move(state_item->element));
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::GenericChildren:
                        switch(state_item->item_created){
                            case ItemCreated::ElementTemplate:
                                switch(item_stack[item_stack.size()-3].item_created){
                                    case ItemCreated::ElementDefinition:
                                        parsing_processor.add_element_template_to_element_definition_children(item_stack[item_stack.size()-3].element_definition, std::move(state_item->element_template));
                                        break;
                                    case ItemCreated::ElementTemplate:
                                        parsing_processor.add_element_template_to_element_template_children(item_stack[item_stack.size()-3].element_template, std::move(state_item->element_template));
                                        break;
                                    case ItemCreated::ElementScope:
                                        parsing_processor.add_element_template_to_element_scope_children(item_stack[item_stack.size()-3].element_scope, std::move(state_item->element_template));
                                        break;
                                    case ItemCreated::Element:
                                        // invalid
                                        break;
                                    default:
                                        break;
                                }
                                break;
                            case ItemCreated::Element:
                                switch(item_stack[item_stack.size()-3].item_created){
                                    case ItemCreated::ElementDefinition:
                                        // invalid
                                        break;
                                    case ItemCreated::ElementTemplate:
                                        // invalid
                                        break;
                                    case ItemCreated::ElementScope:
                                        parsing_processor.add_element_to_element_scope_children(item_stack[item_stack.size()-3].element_scope, std::move(state_item->element));
                                        break;
                                    case ItemCreated::Element:
                                        parsing_processor.add_element_to_element_children(item_stack[item_stack.size()-3].element, std::move(state_item->element));
                                        break;
                                    default:
                                        break;
                                }
                                break;
                            default:
                                break;
                        }
                        break;
                    default:
                        break;
                    }
                    break;
                default:
                    break;
                }
                state_item->previous_item_created = state_item->item_created;
                state_item->item_created = ItemCreated::None;
            }
        }

        int tok2num(CHJSON_Token *token){
            bool negative = token->char_buffer[0]=='-';
            size_t i = 0;
            if(token->char_buffer[0]=='-'){
                negative = true;
                i++;
            }
            int val=0;
            unsigned char *it = &token->char_buffer[i];
            for(;i<token->char_buffer_size; i++){
                int d = (*it++) - '0';
                val = val * 10 + d;
            }
            if(negative)
                return -val;
            return val;
        }


        bool operator()(CHJSON_Token* results, size_t n_results){
            size_t i = 0;
            if(in_json){
                if(!handle_json(i, results, n_results)){
                    handle_error(cjson_parser.error_offset, cjson_parser.error_msg);
                    return false;
                }
            }
            if(!in_json){
                for(; i<n_results; i++){
                    ParsingStateItem *state_item = &item_stack[item_stack.size()-1];
                    CHJSON_Token* token = &results[i];
                    if(token->token_type == CHJSON_TOKEN_INVALID){
                        handle_error(token->invalid_offset, CHJSON_Tokenizer_Get_Error_Msg(token));
                        /* stop tokenizing after error*/
                        return false;
                    }
                    switch(state_item->space){
                    case Space::Open:
                        switch(token->token_type){
                        case CHJSON_TOKEN_BREAK:
                            complete_created_item();
                            if(stop_after_break)
                                return false;
                            break;
                        case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN:
                            complete_created_item();
                            state_item->element_definition = parsing_processor.create_element_definition(state_item->scope);
                            state_item->item_created = ItemCreated::ElementDefinition;
                            item_stack.emplace_back(Space::ElementDefinitionTag);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->tag_expects = TagExpects::Inherits;
                            state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                            read_temp_identifier = false;
                            break;
                        case CHJSON_TOKEN_CTBL_ELEMENT_OPEN:
                            if(state_item->under_definition){
                                complete_created_item();
                                state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                state_item->item_created = ItemCreated::ElementTemplate;
                                item_stack.emplace_back(Space::ElementTemplateTag);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->tag_expects = TagExpects::Inherits;
                                state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                            } else {
                                complete_created_item();
                                state_item->element = parsing_processor.create_element(state_item->scope);
                                state_item->item_created = ItemCreated::Element;
                                item_stack.emplace_back(Space::ElementTag);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->tag_expects = TagExpects::Id;
                                state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                                read_temp_identifier = false;
                            }
                            break;
                        case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN:
                            start_handling_json();
                            if(!handle_json(i, results, n_results)){
                                handle_error(cjson_parser.error_offset, cjson_parser.error_msg);
                                return false;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_PAREN_OPEN:
                            switch(state_item->item_created){
                            case ItemCreated::ElementDefinition:
                                item_stack.emplace_back(Space::GenericChildren, true);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                                break;
                            default:
                                item_stack.emplace_back(Space::GenericChildren, state_item->under_definition);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                                break;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_SCOPE_OPEN:
                            complete_created_item();
                            state_item->element_scope = parsing_processor.create_element_scope(state_item->scope);
                            state_item->item_created = ItemCreated::ElementScope;
                            item_stack.emplace_back(Space::GenericChildren, state_item->under_definition);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                            break;
                        case CHJSON_TOKEN_CTBL_TEXT_OPEN:
                            complete_created_item();
                            item_stack.emplace_back(Space::TextSegment, state_item->under_definition);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                            break;
                        case CHJSON_TOKEN_CTBL_LT:
                            complete_created_item();
                            state_item->element_placeholder = parsing_processor.create_element_placeholder(state_item->scope);
                            placeholder = CPPHJSON_CTBL_Placeholder();
                            state_item->item_created = ItemCreated::ElementPlaceholder;
                            item_stack.emplace_back(Space::Placeholder, false);
                            state_item = &(*std::prev(item_stack.end()));
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::ElementDefinitionTag:
                        switch(token->token_type){
                        case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_CLOSE:{
                            if(read_temp_identifier){
                                parsing_processor.set_element_definition_name(item_stack[item_stack.size()-2].element_definition, std::move(temp_identifier));
                                read_temp_identifier = false;
                            }
                            item_stack.resize(item_stack.size()-1);
                            state_item = &item_stack[item_stack.size()-1];
                        } break;
                        case CHJSON_TOKEN_CTBL_IDENTIFIER:
                            switch(state_item->tag_expects){
                            case TagExpects::Inherits:
                                if(read_temp_identifier){
                                    if(!parsing_processor.add_element_definition_inherits(state_item->scope, item_stack[item_stack.size()-2].element_definition, std::move(temp_identifier))){
                                        handle_error(temp_identifier_offset, "unknown element definition");
                                        return false;
                                    }
                                    read_temp_identifier = false;
                                }
                                temp_identifier = parsing_processor.convert_token_to_identifier(token);
                                temp_identifier_offset = token->offset;
                                read_temp_identifier = true;
                                break;
                                break;
                            case TagExpects::Index:
                                parsing_processor.add_element_definition_index(item_stack[item_stack.size()-2].element_definition, parsing_processor.convert_token_to_identifier(token));
                                break;
                            default:
                                break;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_QM:
                            if(read_temp_identifier){
                                parsing_processor.set_element_definition_name(item_stack[item_stack.size()-2].element_definition, std::move(temp_identifier));
                                read_temp_identifier = false;
                            }
                            state_item->tag_expects = TagExpects::Index;
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::ElementTemplateTag:
                        switch(token->token_type){
                        case CHJSON_TOKEN_CTBL_ELEMENT_CLOSE:{
                            item_stack.resize(item_stack.size()-1);
                            state_item = &item_stack[item_stack.size()-1];
                        } break;
                        case CHJSON_TOKEN_CTBL_LT:
                            item_stack.emplace_back(Space::Placeholder, false);
                            state_item = &(*std::prev(item_stack.end()));
                            placeholder = CPPHJSON_CTBL_Placeholder();
                            break;
                        case CHJSON_TOKEN_CTBL_IDENTIFIER:
                            switch(state_item->tag_expects){
                            case TagExpects::Inherits:
                                if(!parsing_processor.add_element_template_inherits(state_item->scope, item_stack[item_stack.size()-2].element_template, parsing_processor.convert_token_to_identifier(token))){
                                    handle_error(token->offset, "unknown element definition");
                                    return false;
                                }
                                break;
                            case TagExpects::Index:
                                parsing_processor.add_element_template_index(item_stack[item_stack.size()-2].element_template, parsing_processor.convert_token_to_identifier(token));
                                break;
                            default:
                                break;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_QM:
                            state_item->tag_expects = TagExpects::Index;
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::ElementTag:
                        switch(token->token_type){
                        case CHJSON_TOKEN_CTBL_ELEMENT_CLOSE:{
                            if(read_temp_identifier){
                                if(!parsing_processor.add_element_inherits(state_item->scope, item_stack[item_stack.size()-2].element, std::move(temp_identifier))){
                                    handle_error(temp_identifier_offset, "unknown element definition");
                                    return false;
                                }
                                read_temp_identifier = false;
                            }
                            item_stack.resize(item_stack.size()-1);
                            state_item = &item_stack[item_stack.size()-1];
                        } break;
                        case CHJSON_TOKEN_CTBL_IDENTIFIER:
                            switch(state_item->tag_expects){
                            case TagExpects::Id:
                                temp_identifier = parsing_processor.convert_token_to_identifier(token);
                                read_temp_identifier = true;
                                temp_identifier_offset = token->offset;
                                state_item->tag_expects = TagExpects::Inherits;
                                break;
                            case TagExpects::Inherits:
                                if(read_temp_identifier){
                                    if(!parsing_processor.add_element_inherits(state_item->scope, item_stack[item_stack.size()-2].element, std::move(temp_identifier))){
                                        handle_error(temp_identifier_offset, "unknown element definition");
                                        return false;
                                    }
                                    read_temp_identifier = false;
                                }
                                if(!parsing_processor.add_element_inherits(state_item->scope, item_stack[item_stack.size()-2].element, parsing_processor.convert_token_to_identifier(token))){
                                    handle_error(handle_error(token->offset, "unknown element definition");, "unknown element definition");
                                    return false;
                                }
                                break;
                            case TagExpects::Index:
                                parsing_processor.add_element_index(item_stack[item_stack.size()-2].element, parsing_processor.convert_token_to_identifier(token));
                                break;
                            default:
                                break;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_BAR:
                            if(read_temp_identifier){
                                if(!parsing_processor.set_element_id(item_stack[item_stack.size()-2].element, std::move(temp_identifier))){
                                    handle_error(temp_identifier_offset, "element ID already exists");
                                    return false;
                                }
                                read_temp_identifier = false;
                            }
                            state_item->tag_expects = TagExpects::Inherits;
                            break;
                        case CHJSON_TOKEN_CTBL_QM:
                            state_item->tag_expects = TagExpects::Index;
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::GenericChildren:
                        switch(token->token_type){
                        case CHJSON_TOKEN_CTBL_PAREN_CLOSE: case CHJSON_TOKEN_CTBL_SCOPE_CLOSE:
                            complete_created_item();
                            item_stack.resize(item_stack.size()-1);
                            state_item = &item_stack[item_stack.size()-1];
                            break;
                        case CHJSON_TOKEN_CTBL_ELEMENT_DEFINITION_OPEN:
                            complete_created_item();
                            state_item->element_definition = parsing_processor.create_element_definition(state_item->scope);
                            state_item->item_created = ItemCreated::ElementDefinition;
                            item_stack.emplace_back(Space::ElementDefinitionTag);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->tag_expects = TagExpects::Inherits;
                            state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                            read_temp_identifier = false;
                            break;
                        case CHJSON_TOKEN_CTBL_ELEMENT_OPEN:
                            if(state_item->under_definition){
                                complete_created_item();
                                state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                state_item->item_created = ItemCreated::ElementTemplate;
                                item_stack.emplace_back(Space::ElementTemplateTag);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->tag_expects = TagExpects::Inherits;
                                state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                            } else {
                                complete_created_item();
                                state_item->element = parsing_processor.create_element(state_item->scope);
                                state_item->item_created = ItemCreated::Element;
                                item_stack.emplace_back(Space::ElementTag);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->tag_expects = TagExpects::Id;
                                state_item->scope = parsing_processor.create_scope_reference(item_stack[item_stack.size()-2].scope);
                                read_temp_identifier = false;
                            }
                            break;
                        case CHJSON_TOKEN_JSON_CURLY_BRACE_OPEN:
                            start_handling_json();
                            if(!handle_json(i, results, n_results)){
                                handle_error(cjson_parser.error_offset, cjson_parser.error_msg);
                                return false;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_PAREN_OPEN:
                            switch(state_item->item_created){
                            case ItemCreated::ElementDefinition:
                                item_stack.emplace_back(Space::GenericChildren, true);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                                break;
                            default:
                                item_stack.emplace_back(Space::GenericChildren, state_item->under_definition);
                                state_item = &(*std::prev(item_stack.end()));
                                state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                                break;
                            }
                            break;
                        case CHJSON_TOKEN_CTBL_SCOPE_OPEN:
                            complete_created_item();
                            state_item->element_scope = parsing_processor.create_element_scope(state_item->scope);
                            state_item->item_created = ItemCreated::ElementScope;
                            item_stack.emplace_back(Space::GenericChildren, state_item->under_definition);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                            break;
                        case CHJSON_TOKEN_CTBL_TEXT_OPEN:
                            complete_created_item();
                            item_stack.emplace_back(Space::TextSegment, state_item->under_definition);
                            state_item = &(*std::prev(item_stack.end()));
                            state_item->scope = parsing_processor.clone_scope(item_stack[item_stack.size()-2].scope);
                            break;
                        case CHJSON_TOKEN_CTBL_LT:
                            complete_created_item();
                            state_item->element_placeholder = parsing_processor.create_element_placeholder(state_item->scope);
                            placeholder = CPPHJSON_CTBL_Placeholder();
                            state_item->item_created = ItemCreated::ElementPlaceholder;
                            item_stack.emplace_back(Space::Placeholder, false);
                            state_item = &(*std::prev(item_stack.end()));
                            break;
                        default:
                            break;
                        }
                        break;
                    case Space::Placeholder:
                        switch(token->token_type){
                        case CHJSON_TOKEN_CTBL_GT:
                            if(item_stack.size() > 2 && item_stack[item_stack.size()-2].space == Space::ElementTemplateTag){
                                parsing_processor.set_element_template_placeholder(item_stack[item_stack.size()-3].element_template, placeholder);
                                item_stack.resize(item_stack.size()-1);
                                state_item = &item_stack[item_stack.size()-1];
                            } else {
                                parsing_processor.set_element_placeholder_placeholder(item_stack[item_stack.size()-2].element_placeholder, placeholder);
                                complete_created_item();
                                item_stack.resize(item_stack.size()-1);
                                state_item = &item_stack[item_stack.size()-1];
                            }
                            break;
                            case CHJSON_TOKEN_CTBL_REVERSE:
                                if(placeholder.enable_range_from || placeholder.enable_range_to){
                                    placeholder.reverse_output = true;
                                } else {
                                    placeholder.reverse_input = true;
                                }
                                break;
                            case CHJSON_TOKEN_CTBL_NUMBER:
                                placeholder.residual_elements = false;
                                if(!placeholder.enable_range_from){
                                    placeholder.enable_range_from = true;
                                    placeholder.range_from = tok2num(token);
                                } else{
                                    placeholder.enable_range_to = true;
                                    placeholder.range_to = tok2num(token);
                                }
                                break;
                            case CHJSON_TOKEN_CTBL_QM:
                                placeholder.residual_elements = false;
                                if(!placeholder.enable_range_from){
                                    placeholder.enable_range_from = true;
                                    placeholder.range_from = 0;
                                } else{
                                    placeholder.enable_range_to = true;
                                    placeholder.range_to = 0;
                                }
                                break;
                            case CHJSON_TOKEN_CTBL_EXCLUDE:
                                placeholder.exclude = true;
                                break;
                        default:
                            break;
                        }
                    case Space::TextSegment:{
                        switch(token->token_type){
                            case CHJSON_TOKEN_CTBL_TEXT_CLOSE:{
                                item_stack.resize(item_stack.size()-1);
                                state_item = &item_stack[item_stack.size()-1];
                            } break;
                            case CHJSON_TOKEN_CTBL_TEXT_SPACE:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_SPACE");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_SPACE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_SPACE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_WORD_PART:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_WM");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WM element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_template_properties(state_item->element_template, parsing_processor.create_string_property("text", token));
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WM element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_properties(state_item->element, parsing_processor.create_string_property("text", token));
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_WORD_PART_SW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_WS");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WS element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_template_properties(state_item->element_template, parsing_processor.create_string_property("text", token));
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WS element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_properties(state_item->element, parsing_processor.create_string_property("text", token));
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_WORD_PART_EW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_WE");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_template_properties(state_item->element_template, parsing_processor.create_string_property("text", token));
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_properties(state_item->element, parsing_processor.create_string_property("text", token));
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_WORD_PART_SW_EW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_WSE");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WSE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_template_properties(state_item->element_template, parsing_processor.create_string_property("text", token));
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_WSE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                    parsing_processor.set_element_properties(state_item->element, parsing_processor.create_string_property("text", token));
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_TILDE:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_TM");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TM element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TM element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_TILDE_SW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_TS");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TS element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TS element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_TILDE_EW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_TE");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                }
                                complete_created_item();
                            } break;
                            case CHJSON_TOKEN_CTBL_TILDE_SW_EW:{
                                CTBL_Identifier_Type identifier = parsing_processor.convert_string_to_identifier("TEXT_TSE");
                                if(state_item->under_definition){
                                    state_item->element_template = parsing_processor.create_element_template(state_item->scope);
                                    state_item->item_created = ItemCreated::ElementTemplate;
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TSE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_template_inherits(state_item->scope, state_item->element_template, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                } else {
                                    state_item->element = parsing_processor.create_element(state_item->scope);
                                    state_item->item_created = ItemCreated::Element;
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, std::move(identifier))){
                                        handle_error(token->offset, "undefined TEXT_TSE element definition");
                                        return false;
                                    }
                                    if(!parsing_processor.add_element_inherits(state_item->scope, state_item->element, parsing_processor.convert_string_to_identifier("TEXT"))){
                                        handle_error(token->offset, "undefined TEXT element definition");
                                        return false;
                                    }
                                }
                                complete_created_item();
                            } break;
                            default:
                                break;
                        }
                    } break;
                    default:
                        break;
                    }
                }
            }
            return true;
        }
    };


    /* ------------- CTBL element instance builder ------------- */

    template<
        typename I = void,      /* CTBL item type (a type that can be an element definition, an element template, an element placeholder, an element scope, or an element ) */
        typename ED = void,     /* CTBL element definition type */
        typename ET = void,     /* CTBL element template type */
        typename EP = void,     /* CTBL element placeholder type */
        typename ES = void,     /* CTBL element scope type */
        typename E = void       /* CTBL element type */
    >
    struct CPPHJSON_CTBL_Item_Types{
        typedef I CTBL_Item_Type;
        typedef ED CTBL_Element_Definition_Type;
        typedef ET CTBL_Element_Template_Type;
        typedef EP CTBL_Element_Placeholder_Type;
        typedef ES CTBL_Element_Scope_Type;
        typedef E CTBL_Element_Type;
    };

    template<
        typename IT,            /* bundle of item types */
        typename CJV = void,    /* CJSON value type */
        typename EID = void,    /* CTBL element id type, usually a type of string */
        typename EIND = void,   /* CTBL item index type, usually a type of list of identifiers */
        typename IL = void,     /* CTBL item list type */
        typename EDL = void,    /* CTBL element definition list type */
        typename ETK = void     /* CTBL element template key type, a type that uniquely identifies an instance of an element template, usually a raw pointer */
    >
    struct CPPHJSON_CTBL_Build_Processor_Items{
        typedef IT CTBL_Item_Types;
        typedef typename CTBL_Item_Types::CTBL_Item_Type CTBL_Item_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Definition_Type CTBL_Element_Definition_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Template_Type CTBL_Element_Template_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Placeholder_Type CTBL_Element_Placeholder_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Scope_Type CTBL_Element_Scope_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Type CTBL_Element_Type;

        typedef CJV CJSON_Value_Type;

        typedef EID CTBL_Element_Id_Type;
        typedef EIND CTBL_Item_Index_Type;
        typedef IL CTBL_Item_List_Type;
        typedef EDL CTBL_Element_Definition_List;
        typedef ETK CTBL_Element_Template_Key_Type;

        void reset() {}

        /* get the type of an item */
        CPPHJSON_CTBL_ItemType get_item_type(const CTBL_Item_Type& item) {return CPPHJSON_CTBL_ItemType();}

        /* cast generic item to specific item type */
        CTBL_Element_Definition_Type item_to_element_definition(const CTBL_Item_Type& item) {return CTBL_Element_Definition_Type{};}
        CTBL_Element_Template_Type item_to_element_template(const CTBL_Item_Type& item) {return CTBL_Element_Template_Type{};}
        CTBL_Element_Placeholder_Type item_to_element_placeholder(const CTBL_Item_Type& item) {return CTBL_Element_Placeholder_Type{};}
        CTBL_Element_Scope_Type item_to_element_scope(const CTBL_Item_Type& item) {return CTBL_Element_Scope_Type{};}
        CTBL_Element_Type item_to_element(const CTBL_Item_Type& item) {return CTBL_Element_Type{};}

        /* get ID */
        const CTBL_Element_Id_Type& get_element_id(const CTBL_Element_Type& element) {return CTBL_Element_Id_Type();}

        /* get keyword index */
        const CTBL_Item_Index_Type& get_element_definition_index(const CTBL_Element_Definition_Type& element_definition) {return CTBL_Item_Index_Type();}
        const CTBL_Item_Index_Type& get_element_template_index(const CTBL_Element_Template_Type& element_template) {return CTBL_Item_Index_Type();}
        const CTBL_Item_Index_Type& get_element_index(const CTBL_Element_Type& element) {return CTBL_Item_Index_Type();}

        /* get CJSON properties */
        const CJSON_Value_Type& get_element_definition_properties(const CTBL_Element_Definition_Type& element_definition) {return CJSON_Value_Type();}
        const CJSON_Value_Type& get_element_template_properties(const CTBL_Element_Template_Type& element_template) {return CJSON_Value_Type();}
        const CJSON_Value_Type& get_element_properties(const CTBL_Element_Type& element) {return CJSON_Value_Type();}

        /* get item children */
        const CTBL_Item_List_Type& get_element_definition_children(const CTBL_Element_Definition_Type& element_definition) {return CTBL_Item_List_Type();}
        const CTBL_Item_List_Type& get_element_template_children(const CTBL_Element_Template_Type& element_template) {return CTBL_Item_List_Type();}
        const CTBL_Item_List_Type& get_element_scope_children(const CTBL_Element_Scope_Type& element_scope) {return CTBL_Item_List_Type();}
        const CTBL_Item_List_Type& get_element_children(const CTBL_Element_Type& element) {return CTBL_Item_List_Type();}

        /* get placeholders */
        bool element_template_has_placeholder(const CTBL_Element_Template_Type& element_template) {return false;}
        const CPPHJSON_CTBL_Placeholder& get_element_template_placeholder(const CTBL_Element_Template_Type& element_template) {return CPPHJSON_CTBL_Placeholder();}
        const CPPHJSON_CTBL_Placeholder& get_element_placeholder_placeholder(const CTBL_Element_Placeholder_Type& element_placeholder) {return CPPHJSON_CTBL_Placeholder();}

        /* get inheritance list */
        CTBL_Element_Definition_List get_element_template_flat_inheritance_list(const CTBL_Element_Template_Type& element_template) {return CTBL_Element_Definition_List();}
        CTBL_Element_Definition_List get_element_flat_inheritance_list(const CTBL_Element_Type& element) {return CTBL_Element_Definition_List();}

        /* get element template unique identifier (usually a pointer) */
        CTBL_Element_Template_Key_Type get_element_template_key(const CTBL_Element_Template_Type& element_template) {return &(*element_template);}
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_CTBL_Build_Processor_Items<B, void, void, void, void, void, void>: public CPPHJSON_CTBL_Build_Processor_Items<
        typename B::CTBL_Item_Types,
        typename B::CJSON_Value_Type,
        typename B::CTBL_Element_Id_Type,
        typename B::CTBL_Item_Index_Type,
        typename B::CTBL_Item_List_Type,
        typename B::CTBL_Element_Definition_List,
        typename B::CTBL_Element_Template_Key_Type
    > {};

   template<
        typename IT,            /* bundle of item types */
        typename CJV = void,    /* CJSON value type */
        typename EID = void,    /* CTBL element id type, usually a type of string */
        typename EIND = void,   /* CTBL item index type, usually a type of list of identifiers */
        typename IL = void,     /* CTBL item list type */
        typename EDL = void,    /* CTBL element definition list type */
        typename ETK = void     /* CTBL element template key type, a type that uniquely identifies an instance of an element template, usually a raw pointer */
    >
    struct CPPHJSON_CTBL_Build_Processor_Items_Type_Bundle{
        typedef IT CTBL_Item_Types;
        typedef CJV CJSON_Value_Type;
        typedef EID CTBL_Element_Id_Type;
        typedef EIND CTBL_Item_Index_Type;
        typedef IL CTBL_Item_List_Type;
        typedef EDL CTBL_Element_Definition_List;
        typedef ETK CTBL_Element_Template_Key_Type;
    };


    template<
        typename IT,            /* bundle of item types */
        typename EI = void,     /* CTBL element_instance type */
        typename EIL = void,    /* CTBL element_instance list type */
        typename EIID = void,   /* CTBL element_instance id type, usually a type of string */
        typename TEPS = void    /* CTBL template element prototypes type, usually a hash map of an element template key type to an element template type */
    >
    struct CPPHJSON_CTBL_Build_Processor_Element_Instances{
        typedef IT CTBL_Item_Types;
        typedef typename CTBL_Item_Types::CTBL_Item_Type CTBL_Item_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Definition_Type CTBL_Element_Definition_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Template_Type CTBL_Element_Template_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Placeholder_Type CTBL_Element_Placeholder_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Scope_Type CTBL_Element_Scope_Type;
        typedef typename CTBL_Item_Types::CTBL_Element_Type CTBL_Element_Type;

        typedef EI CTBL_Element_Instance_Type;
        typedef EIID CTBL_Element_Instance_Id_Type;
        typedef EIL CTBL_Element_Instance_List_Type;
        typedef TEPS CTBL_Template_Element_Prototypes_Type;

        void reset() {}

        /* create element_instance */
        CTBL_Element_Instance_Type create_element_instance() {return CTBL_Element_Instance_Type{};}

        /* get and set element_instance id */
        const CTBL_Element_Instance_Id_Type& get_element_instance_id(const CTBL_Element_Instance_Type& element_instance) {return CTBL_Element_Instance_Id_Type();}
        void set_element_instance_id(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Instance_Id_Type& id) {}

        /* get and set element_instance children */
        const CTBL_Element_Instance_List_Type& get_element_instance_children(const CTBL_Element_Instance_Type& element_instance) {return CTBL_Element_Instance_List_Type();}
        CTBL_Element_Instance_List_Type&& get_element_instance_children(CTBL_Element_Instance_Type&& element_instance) {return CTBL_Element_Instance_List_Type();}
        void set_element_instance_children(CTBL_Element_Instance_Type& element_instance, CTBL_Element_Instance_List_Type&& children) {}

        /* manipulate source lists */
        void add_element_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Type& element) {}
        void add_element_template_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Template_Type& element_template) {}
        void add_element_definition_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Definition_Type& element_definition) {}
        void append_element_instance_sources(CTBL_Element_Instance_Type& result, const CTBL_Element_Instance_Type& source) {}
        void insert_to_start_element_instance_sources(CTBL_Element_Instance_Type& result, const CTBL_Element_Instance_Type& source) {}


        void reverse_element_instance_list(CTBL_Element_Instance_List_Type& element_instance_list) {}

        void add_element_instance_to_element_instance_list(CTBL_Element_Instance_List_Type& element_instance_list, CTBL_Element_Instance_Type&& element_instance) {element_instance_list.push_back(std::move(element_instance));}
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_CTBL_Build_Processor_Element_Instances<B, void, void, void, void>: public CPPHJSON_CTBL_Build_Processor_Element_Instances<
        typename B::CTBL_Item_Types,
        typename B::CTBL_Element_Instance_Type,
        typename B::CTBL_Element_Instance_Id_Type,
        typename B::CTBL_Element_Instance_List_Type,
        typename B::CTBL_Template_Element_Prototypes_Type
    > {};

    template<
        typename IT,            /* bundle of item types */
        typename EI = void,     /* CTBL element_instance type */
        typename EIL = void,    /* CTBL element_instance list type */
        typename EIID = void,   /* CTBL element_instance id type, usually a type of string */
        typename TEPS = void    /* CTBL template element prototypes type, usually a hash map of an element template key type to an element template type */
    >
    struct CPPHJSON_CTBL_Build_Processor_Element_Instances_Type_Bundle{
        typedef IT CTBL_Item_Types;
        typedef EI CTBL_Element_Instance_Type;
        typedef EIID CTBL_Element_Instance_Id_Type;
        typedef EIL CTBL_Element_Instance_List_Type;
        typedef TEPS CTBL_Template_Element_Prototypes_Type;
    };

    template<
        typename EI,            /* CTBL element instance type */
        typename EID = void,    /* CTBL element id type, usually a type of string */
        typename EIID = void    /* CTBL element_instance id type, usually a type of string */
    >
    struct CPPHJSON_CTBL_Build_Processor_Post_Processing{
        typedef EI CTBL_Element_Instance_Type;
        typedef EID CTBL_Element_Id_Type;
        typedef EIID CTBL_Element_Instance_Id_Type;

        void reset(){}

        bool register_and_check_element_instance_id(const CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Id_Type& id) {return true;}

        bool handle_duplicate_element_id_error(const CTBL_Element_Id_Type& id){
            return true;
        }

        bool handle_duplicate_element_instance_id_error(const CTBL_Element_Instance_Id_Type& id){
            return true;
        }

        bool handle_missing_id_error(const CTBL_Element_Instance_Id_Type& id){
            return true;
        }
    };

    /* additional template definition to make it possible to use type bundles */
    template<typename B> struct CPPHJSON_CTBL_Build_Processor_Post_Processing<B, void, void>: public CPPHJSON_CTBL_Build_Processor_Post_Processing<
        typename B::CTBL_Element_Instance_Type,
        typename B::CTBL_Element_Id_Type,
        typename B::CTBL_Element_Instance_Id_Type
    > {};

    template<
        typename EI,            /* CTBL element instance type */
        typename EID = void,    /* CTBL element id type, usually a type of string */
        typename EIID = void    /* CTBL element_instance id type, usually a type of string */
    >
    struct CPPHJSON_CTBL_Build_Processor_Post_Processing_Type_Bundle{
        typedef EI CTBL_Element_Instance_Type;
        typedef EID CTBL_Element_Id_Type;
        typedef EIID CTBL_Element_Instance_Id_Type;
    };

    /* ----------------------------------------------------------------------------- */

    template<typename BuildProcessorItems, typename BuildProcessorElementInstances, typename BuildProcessorPostProcessing>
    struct CPPHJSON_CTBL_Element_Instance_Builder{
        typedef typename BuildProcessorItems::CJSON_Value_Type CJSON_Value_Type;

        typedef typename BuildProcessorItems::CTBL_Item_Type CTBL_Item_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Definition_Type CTBL_Element_Definition_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Template_Type CTBL_Element_Template_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Placeholder_Type CTBL_Element_Placeholder_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Scope_Type CTBL_Element_Scope_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Type CTBL_Element_Type;

        typedef typename BuildProcessorItems::CTBL_Element_Id_Type CTBL_Element_Id_Type;
        typedef typename BuildProcessorItems::CTBL_Item_Index_Type CTBL_Item_Index_Type;
        typedef typename BuildProcessorItems::CTBL_Item_List_Type CTBL_Item_List_Type;
        typedef typename BuildProcessorItems::CTBL_Element_Definition_List CTBL_Element_Definition_List;
        typedef typename BuildProcessorItems::CTBL_Element_Template_Key_Type CTBL_Element_Template_Key_Type;

        typedef typename BuildProcessorElementInstances::CTBL_Element_Instance_Type CTBL_Element_Instance_Type;
        typedef typename BuildProcessorElementInstances::CTBL_Element_Instance_Id_Type CTBL_Element_Instance_Id_Type;
        typedef typename BuildProcessorElementInstances::CTBL_Element_Instance_List_Type CTBL_Element_Instance_List_Type;
        typedef typename BuildProcessorElementInstances::CTBL_Template_Element_Prototypes_Type CTBL_Template_Element_Prototypes_Type;

        BuildProcessorItems build_processor_items;
        BuildProcessorElementInstances build_processor_element_instances;
        BuildProcessorPostProcessing build_processor_post_processing;
        CTBL_Template_Element_Prototypes_Type template_element_prototypes;

        void reset() {
            build_processor_items.reset();
            build_processor_element_instances.reset();
            build_processor_post_processing.reset();
            template_element_prototypes.clear();
        }

        struct CTBL_BuildInstanceState{
            CTBL_Element_Instance_List_Type input;
            std::vector<int> elements_referenced;
            std::vector<int> elements_referenced_n_times;
            std::vector<int> identified_elements_referenced_n_times;
            bool addressed_rest = false;
            int addressed_rest_n_times = 0;
            CTBL_Element_Instance_List_Type rest_of_input;
            std::vector<int> rest_of_input_indexes;
            bool check_for_multiple_ids(int index){
                if(identified_elements_referenced_n_times[index] == 0){
                    identified_elements_referenced_n_times[index] = 1;
                    return true;
                } else if(identified_elements_referenced_n_times[index] > 0) {
                    identified_elements_referenced_n_times[index] ++;
                    return false;
                } else {
                    return true;
                }
            }
        };

        CTBL_Element_Instance_Type build_element(const CTBL_Element_Type& element){
            auto result = build_processor_element_instances.create_element_instance();

            auto& element_id = build_processor_items.get_element_id(element);
            if(element_id.size() > 0){
                if(build_processor_post_processing.register_and_check_element_instance_id(result, element_id))
                    build_processor_element_instances.set_element_instance_id(result, element_id);
                else{
                    if(!build_processor_post_processing.handle_duplicate_element_id_error(element_id))
                        return result;
                }
            }

            auto inheritance_list = build_processor_items.get_element_flat_inheritance_list(element);

            for(const auto& inh : inheritance_list){
                build_processor_element_instances.add_element_definition_to_element_instance_sources(result, inh);
            }
            build_processor_element_instances.add_element_to_element_instance_sources(result, element);

            CTBL_Element_Instance_List_Type children_list;
            for(auto& child : build_processor_items.get_element_children(element)){
                switch(build_processor_items.get_item_type(child)){
                case CPPHJSON_CTBL_ItemType::element_scope:
                    for(auto& c : build_element_scope(build_processor_items.item_to_element_scope(child)))
                        build_processor_element_instances.add_element_instance_to_element_instance_list(children_list, std::move(c));
                    break;
                case CPPHJSON_CTBL_ItemType::element:
                    build_processor_element_instances.add_element_instance_to_element_instance_list(children_list, build_element(build_processor_items.item_to_element(child)));
                    break;
                default:
                    break;
                }
            }
            for(auto it = inheritance_list.rbegin(); it!= inheritance_list.rend(); ++it){
                if(build_processor_items.get_element_definition_children(*it).size() > 0){
                    children_list = build_element_definition_children((*it), std::move(children_list));
                }
            }
            build_processor_element_instances.set_element_instance_children(result, std::move(children_list));
            return result;
        }

        CTBL_Element_Instance_List_Type build_many(const CTBL_Item_List_Type& items){
            CTBL_Element_Instance_List_Type result;
            for(auto& c : items){
                switch(build_processor_items.get_item_type(c)){
                case CPPHJSON_CTBL_ItemType::element_scope:
                    for(auto& c : build_element_scope(build_processor_items.item_to_element_scope(c)))
                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(c));
                    break;
                case CPPHJSON_CTBL_ItemType::element:
                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, build_element(build_processor_items.item_to_element(c)));
                    break;
                default:
                    break;
                }
            }
            return result;
        }

        CTBL_Element_Instance_List_Type build_element_scope(const CTBL_Element_Scope_Type& element_scope){
            CTBL_Element_Instance_List_Type result;
            for(auto& child : build_processor_items.get_element_scope_children(element_scope)){
                switch(build_processor_items.get_item_type(child)){
                case CPPHJSON_CTBL_ItemType::element_scope:
                    for(auto& c : build_element_scope(build_processor_items.item_to_element_scope(child)))
                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(c));
                    break;
                case CPPHJSON_CTBL_ItemType::element:
                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, build_element(build_processor_items.item_to_element(child)));
                    break;
                default:
                    break;
                }
            }
            return result;
        }

        CTBL_Element_Instance_List_Type build_element_definition_children(const CTBL_Element_Definition_Type& element_definition, CTBL_Element_Instance_List_Type&& input){
            if(build_processor_items.get_element_definition_children(element_definition).size() == 0){
                return std::move(input);
            }
            CTBL_BuildInstanceState instance_state;
            instance_state.elements_referenced.resize(input.size());
            std::fill(instance_state.elements_referenced.begin(), instance_state.elements_referenced.end(), 0);
            instance_state.elements_referenced_n_times.resize(input.size());
            std::fill(instance_state.elements_referenced_n_times.begin(), instance_state.elements_referenced_n_times.end(), 0);
            instance_state.identified_elements_referenced_n_times.reserve(input.size());
            for(const auto& element_instance : input){
                if(build_processor_element_instances.get_element_instance_id(element_instance).size() > 0)
                    instance_state.identified_elements_referenced_n_times.push_back(0);
                else
                    instance_state.identified_elements_referenced_n_times.push_back(-1);
            }

            instance_state.input = std::move(input);
            CTBL_Element_Instance_List_Type result;

            for(auto& c : build_processor_items.get_element_definition_children(element_definition)){
                build_item_dry_run(c, instance_state);
            }

            for(size_t i=0; i<instance_state.input.size(); i++){
                if(instance_state.elements_referenced[i] == 0){
                    build_processor_element_instances.add_element_instance_to_element_instance_list(instance_state.rest_of_input, std::move(instance_state.input[i]));
                    instance_state.rest_of_input_indexes.push_back(i);
                }
            }

            for(auto& c : build_processor_items.get_element_definition_children(element_definition)){
                for(auto& o : build_item(c, instance_state))
                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(o));
            }

            if(!instance_state.addressed_rest){
                int i=0;
                for(auto& n : instance_state.rest_of_input){
                    if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                        if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(n)))
                            return result;
                    }
                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(n));
                    i++;
                }
            }

            for(size_t i=0; i<instance_state.identified_elements_referenced_n_times.size(); i++){
                if(instance_state.identified_elements_referenced_n_times[i] == 0){
                    if(instance_state.addressed_rest){
                        for(size_t j=0; j<instance_state.rest_of_input_indexes.size(); j++){
                            if(instance_state.rest_of_input_indexes[j] == (int)i){
                                if(!build_processor_post_processing.handle_missing_id_error(build_processor_element_instances.get_element_instance_id(instance_state.rest_of_input[j])))
                                    return result;
                            }
                        }
                    } else {
                        if(!build_processor_post_processing.handle_missing_id_error(build_processor_element_instances.get_element_instance_id(instance_state.input[i])))
                            return result;
                    }
                }
            }
            return result;
        }

        void build_item_dry_run(const CTBL_Item_Type& item, CTBL_BuildInstanceState& instance_state){
            switch(build_processor_items.get_item_type(item)){
            case CPPHJSON_CTBL_ItemType::element_template:
                build_element_template_dry_run(build_processor_items.item_to_element_template(item), instance_state);
                break;
            case CPPHJSON_CTBL_ItemType::element_placeholder:
                build_element_placeholder_dry_run(build_processor_items.item_to_element_placeholder(item), instance_state);
                break;
            case CPPHJSON_CTBL_ItemType::element_scope:
                build_element_scope_dry_run(build_processor_items.item_to_element_scope(item), instance_state);
                break;
            default:
                break;
            }
        }

        void build_element_placeholder_dry_run(const CTBL_Element_Placeholder_Type& element_placeholder, CTBL_BuildInstanceState& instance_state){
            if(build_processor_items.get_element_placeholder_placeholder(element_placeholder).residual_elements){
                if(!build_processor_items.get_element_placeholder_placeholder(element_placeholder).exclude)
                    instance_state.addressed_rest_n_times++;
                instance_state.addressed_rest = true;
            } else {
                auto rng = build_processor_items.get_element_placeholder_placeholder(element_placeholder).get_element_range(instance_state.input.size());
                if(rng.first >= 0){
                    if(rng.second >= rng.first){
                        for(int i=rng.first; i<= rng.second; i++){
                            instance_state.elements_referenced[i] = 1;
                            instance_state.elements_referenced_n_times[i]++;
                        }
                    } else {
                        for(int i=rng.first; i>= rng.second; i--){
                            instance_state.elements_referenced[i] = 1;
                            instance_state.elements_referenced_n_times[i]++;
                        }
                    }
                }
            }
        }
        void build_element_scope_dry_run(const CTBL_Element_Scope_Type& element_scope, CTBL_BuildInstanceState& instance_state){
            for(auto& c : build_processor_items.get_element_scope_children(element_scope)){
                build_item_dry_run(c, instance_state);
            }
        }
        void build_element_template_dry_run(const CTBL_Element_Template_Type& element_template, CTBL_BuildInstanceState& instance_state){
            if(build_processor_items.element_template_has_placeholder(element_template)){
                if(build_processor_items.get_element_template_placeholder(element_template).residual_elements){
                    instance_state.addressed_rest_n_times++;
                    instance_state.addressed_rest = true;
                } else {
                    auto rng = build_processor_items.get_element_template_placeholder(element_template).get_element_range(instance_state.input.size());
                    if(rng.first >= 0){
                        if(rng.second >= rng.first){
                            for(int i=rng.first; i<= rng.second; i++){
                                instance_state.elements_referenced[i] = 1;
                                instance_state.elements_referenced_n_times[i]++;
                            }
                        } else {
                            for(int i=rng.first; i>= rng.second; i--){
                                instance_state.elements_referenced[i] = 1;
                                instance_state.elements_referenced_n_times[i]++;
                            }
                        }
                    }
                }
            }

            for(auto& c : build_processor_items.get_element_template_children(element_template)){
                build_item_dry_run(c, instance_state);
            }
        }

        CTBL_Element_Instance_List_Type build_item(const CTBL_Item_Type& item, CTBL_BuildInstanceState& instance_state){
            switch(build_processor_items.get_item_type(item)){
            case CPPHJSON_CTBL_ItemType::element_template:
                return build_element_template(build_processor_items.item_to_element_template(item), instance_state);
            case CPPHJSON_CTBL_ItemType::element_placeholder:
                return build_element_placeholder(build_processor_items.item_to_element_placeholder(item), instance_state);
            case CPPHJSON_CTBL_ItemType::element_scope:
                return build_element_scope(build_processor_items.item_to_element_scope(item), instance_state);
            default:
                return {};
            }
        }

        CTBL_Element_Instance_List_Type build_element_placeholder(const CTBL_Element_Placeholder_Type& element_placeholder, CTBL_BuildInstanceState& instance_state){
            CTBL_Element_Instance_List_Type result;
            if(build_processor_items.get_element_placeholder_placeholder(element_placeholder).residual_elements){
                if(!build_processor_items.get_element_placeholder_placeholder(element_placeholder).exclude){
                    if(instance_state.addressed_rest_n_times > 1){
                        if(build_processor_items.get_element_placeholder_placeholder(element_placeholder).reverse_input){
                            int i = instance_state.rest_of_input.size()-1;
                            for(auto it=instance_state.rest_of_input.rbegin(); it!=instance_state.rest_of_input.rend(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, clone_element_instance(*it));
                                i--;
                            }
                        } else {
                            int i = 0;
                            for(auto it=instance_state.rest_of_input.begin(); it!=instance_state.rest_of_input.end(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, clone_element_instance(*it));
                                i++;
                            }
                        }
                    } else {
                        if(build_processor_items.get_element_placeholder_placeholder(element_placeholder).reverse_input){
                            int i = instance_state.rest_of_input.size()-1;
                            for(auto it=instance_state.rest_of_input.rbegin(); it!=instance_state.rest_of_input.rend(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(*it));
                                i--;
                            }
                        } else {
                            int i = 0;
                            for(auto it=instance_state.rest_of_input.begin(); it!=instance_state.rest_of_input.end(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(*it));
                                i++;
                            }
                        }
                    }
                    instance_state.addressed_rest_n_times--;
                }
            } else {
                auto rng = build_processor_items.get_element_placeholder_placeholder(element_placeholder).get_element_range(instance_state.input.size());
                if(rng.first >= 0){
                    if(rng.second >= rng.first){
                        for(int i=rng.first; i<= rng.second; i++){
                            if(!build_processor_items.get_element_placeholder_placeholder(element_placeholder).exclude){
                                if(!instance_state.check_for_multiple_ids(i)){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(instance_state.input[i])))
                                        return result;
                                }
                                if(instance_state.elements_referenced_n_times[i] > 1)
                                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, clone_element_instance(instance_state.input[i]));
                                else
                                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(instance_state.input[i]));
                                instance_state.elements_referenced_n_times[i]--;
                            }
                        }
                    } else {
                        for(int i=rng.first; i>= rng.second; i--){
                            if(!build_processor_items.get_element_placeholder_placeholder(element_placeholder).exclude){
                                if(!instance_state.check_for_multiple_ids(i)){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(instance_state.input[i])))
                                        return result;
                                }
                                if(instance_state.elements_referenced_n_times[i] > 1)
                                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, clone_element_instance(instance_state.input[i]));
                                else
                                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(instance_state.input[i]));
                                instance_state.elements_referenced_n_times[i]--;
                            }
                        }
                    }
                }
            }
            if(build_processor_items.get_element_placeholder_placeholder(element_placeholder).reverse_output){
                build_processor_element_instances.reverse_element_instance_list(result);
            }
            return result;
        }

        CTBL_Element_Instance_List_Type build_element_scope(const CTBL_Element_Scope_Type& element_scope, CTBL_BuildInstanceState& instance_state){
            CTBL_Element_Instance_List_Type result;
            for(auto& c : build_processor_items.get_element_scope_children(element_scope)){
                for(auto& o : build_item(c, instance_state))
                    build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(o));
            }
            return result;
        }

        CTBL_Element_Instance_List_Type build_element_template(const CTBL_Element_Template_Type& element_template, CTBL_BuildInstanceState& instance_state){
            bool has_at_least_one_element = false;
            if(build_processor_items.element_template_has_placeholder(element_template)){
                if(build_processor_items.get_element_template_placeholder(element_template).residual_elements){
                    for(size_t i=0; i<instance_state.input.size(); i++){
                        if(instance_state.elements_referenced[i] == 0){
                            has_at_least_one_element = true;
                            break;
                        }
                    }
                } else {
                    auto rng = build_processor_items.get_element_template_placeholder(element_template).get_element_range(instance_state.input.size());
                    if(rng.first >= 0){
                        has_at_least_one_element = true;
                    }
                }
            } else {
                has_at_least_one_element = true;
            }

            CTBL_Element_Instance_Type result_template;
            if(has_at_least_one_element){
                CTBL_Element_Instance_List_Type children_list;
                for(auto& child : build_processor_items.get_element_template_children(element_template)){
                    for(auto& o : build_item(child, instance_state))
                        build_processor_element_instances.add_element_instance_to_element_instance_list(children_list, std::move(o));
                }
                auto inheritance_list = build_processor_items.get_element_template_flat_inheritance_list(element_template);
                for(auto it = inheritance_list.rbegin(); it!= inheritance_list.rend(); ++it){
                    if(build_processor_items.get_element_definition_children(*it).size() > 0){
                        children_list = build_element_definition_children((*it), std::move(children_list));
                    }
                }
                result_template = build_element_template_prototype(element_template);
                build_processor_element_instances.set_element_instance_children(result_template, std::move(children_list));
            }

            CTBL_Element_Instance_List_Type result;
            if(build_processor_items.element_template_has_placeholder(element_template)){
                if(build_processor_items.get_element_template_placeholder(element_template).residual_elements){
                    if(instance_state.addressed_rest_n_times > 1){
                        if(build_processor_items.get_element_template_placeholder(element_template).reverse_input){
                            int i = instance_state.rest_of_input.size()-1;
                            for(auto it=instance_state.rest_of_input.rbegin(); it!=instance_state.rest_of_input.rend(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, *it));
                                i--;
                            }
                        } else {
                            int i=0;
                            for(auto it=instance_state.rest_of_input.begin(); it!=instance_state.rest_of_input.end(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, *it));
                                i++;
                            }
                        }
                    } else {
                        if(build_processor_items.get_element_template_placeholder(element_template).reverse_input){
                            int i = instance_state.rest_of_input.size()-1;
                            for(auto it=instance_state.rest_of_input.rbegin(); it!=instance_state.rest_of_input.rend(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, std::move(*it)));
                                i--;
                            }
                        } else {
                            int i=0;
                            for(auto it=instance_state.rest_of_input.begin(); it!=instance_state.rest_of_input.end(); ++it){
                                if(!instance_state.check_for_multiple_ids(instance_state.rest_of_input_indexes[i])){
                                    if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(*it)))
                                        return result;
                                }
                                build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, std::move(*it)));
                                i++;
                            }
                        }
                    }
                    instance_state.addressed_rest_n_times--;
                } else {
                    auto rng = build_processor_items.get_element_template_placeholder(element_template).get_element_range(instance_state.input.size());
                    if(rng.first >= 0){
                        if(rng.second >= rng.first){
                            for(int i=rng.first; i<= rng.second; i++){
                                if(!build_processor_items.get_element_template_placeholder(element_template).exclude){
                                    if(!instance_state.check_for_multiple_ids(i)){
                                        if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(instance_state.input[i])))
                                            return result;
                                    }
                                    if(instance_state.elements_referenced_n_times[i] > 1)
                                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, instance_state.input[i]));
                                    else
                                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, std::move(instance_state.input[i])));
                                    instance_state.elements_referenced_n_times[i]--;
                                }
                            }
                        } else {
                            for(int i=rng.first; i>= rng.second; i--){
                                if(!build_processor_items.get_element_template_placeholder(element_template).exclude){
                                    if(instance_state.check_for_multiple_ids(i)){
                                        if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(instance_state.input[i])))
                                            return result;
                                    }
                                    if(instance_state.elements_referenced_n_times[i] > 1)
                                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, instance_state.input[i]));
                                    else
                                        build_processor_element_instances.add_element_instance_to_element_instance_list(result, combine_element_instances(result_template, std::move(instance_state.input[i])));
                                    instance_state.elements_referenced_n_times[i]--;
                                }
                            }
                        }
                    }
                }
                if(build_processor_items.get_element_template_placeholder(element_template).reverse_output){
                    build_processor_element_instances.reverse_element_instance_list(result);
                }
            } else {
                build_processor_element_instances.add_element_instance_to_element_instance_list(result, std::move(result_template));
            }
            return result;
        }

        CTBL_Element_Instance_Type build_element_template_prototype(const CTBL_Element_Template_Type& element_template){
            auto element_template_key = build_processor_items.get_element_template_key(element_template);
            auto element_instance_template_iter = template_element_prototypes.find(element_template_key);
            if(element_instance_template_iter != template_element_prototypes.end()){
                return clone_element_instance(std::get<1>(*element_instance_template_iter));
            } else {
                auto element_instance_template_res = template_element_prototypes.insert({element_template_key, build_processor_element_instances.create_element_instance()});
                auto& element_instance_template = std::get<1>(*std::get<0>(element_instance_template_res));

                auto inheritance_list = build_processor_items.get_element_template_flat_inheritance_list(element_template);

                for(const auto& inh : inheritance_list){
                    build_processor_element_instances.add_element_definition_to_element_instance_sources(element_instance_template, inh);
                }
                build_processor_element_instances.add_element_template_to_element_instance_sources(element_instance_template, element_template);

                return clone_element_instance(element_instance_template);
            }
        }

        CTBL_Element_Instance_Type combine_element_instances(const CTBL_Element_Instance_Type& element_instance_template, const CTBL_Element_Instance_Type& element_instance){
            auto result = build_processor_element_instances.create_element_instance();
            if(build_processor_element_instances.get_element_instance_id(element_instance).size() > 0){
                // this should not happen
                if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(element_instance)))
                    return result;
            }

            build_processor_element_instances.append_element_instance_sources(result, element_instance_template);
            build_processor_element_instances.append_element_instance_sources(result, element_instance);

            CTBL_Element_Instance_List_Type element_instance_children;
            for(auto& c : build_processor_element_instances.get_element_instance_children(element_instance_template))
                build_processor_element_instances.add_element_instance_to_element_instance_list(element_instance_children, clone_element_instance(c));
            for(auto& c : build_processor_element_instances.get_element_instance_children(element_instance))
                build_processor_element_instances.add_element_instance_to_element_instance_list(element_instance_children, clone_element_instance(c));
            build_processor_element_instances.set_element_instance_children(result, std::move(element_instance_children));
            return result;
        }

        CTBL_Element_Instance_Type combine_element_instances(const CTBL_Element_Instance_Type& element_instance_template, CTBL_Element_Instance_Type&& element_instance){

            build_processor_element_instances.insert_to_start_element_instance_sources(element_instance, element_instance_template);

            CTBL_Element_Instance_List_Type element_instance_children;
            for(auto& c : build_processor_element_instances.get_element_instance_children(element_instance_template))
                build_processor_element_instances.add_element_instance_to_element_instance_list(element_instance_children, clone_element_instance(c));
            for(auto&& c : build_processor_element_instances.get_element_instance_children(std::move(element_instance)))
                build_processor_element_instances.add_element_instance_to_element_instance_list(element_instance_children, std::move(c));
            build_processor_element_instances.set_element_instance_children(element_instance, std::move(element_instance_children));
            return std::move(element_instance);
        }

        CTBL_Element_Instance_Type clone_element_instance(const CTBL_Element_Instance_Type& element_instance){
            auto result = build_processor_element_instances.create_element_instance();
            if(build_processor_element_instances.get_element_instance_id(element_instance).size() > 0){
                // this should not happen
                if(!build_processor_post_processing.handle_duplicate_element_instance_id_error(build_processor_element_instances.get_element_instance_id(element_instance)))
                    return result;
            }

            build_processor_element_instances.append_element_instance_sources(result, element_instance);

            CTBL_Element_Instance_List_Type element_instance_children;
            for(const auto& c : build_processor_element_instances.get_element_instance_children(element_instance)){
                build_processor_element_instances.add_element_instance_to_element_instance_list(element_instance_children, clone_element_instance(c));
            }
            build_processor_element_instances.set_element_instance_children(result, std::move(element_instance_children));
            return result;
        }
    };

}

#endif
