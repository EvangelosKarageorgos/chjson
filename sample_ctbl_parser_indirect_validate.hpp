/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_PRINT_ONLY_HPP
#define CPPHJSON_SAMPLE_CTBL_PRINT_ONLY_HPP

#include "sample_ctbl_item.hpp"
#include "sample_cjson_parser.hpp"
#include "cpphjson_ctbl.hpp"

#include <unordered_set>

namespace cpphjson{
    /*
        A basic CTBL parser implementation that can only print a parsed input
    */

    namespace CTBL_Indirect{

        class CTBL_IdentifierScope{
        public:
            std::unordered_set<std::string> element_definitions;
            std::shared_ptr<CTBL_IdentifierScope> snapshot(){
                auto result = std::shared_ptr<CTBL_IdentifierScope>(new CTBL_IdentifierScope());
                result->element_definitions.insert(element_definitions.begin(), element_definitions.end());
                return result;
            }
        };

        struct CTBL_ValidateParsingProcessorTypeBundle : public CPPHJSON_CTBL_Parsing_Processor_Type_Bundle<CJsonParsingProcessor, std::shared_ptr<CTBL_ElementDefinition>, std::shared_ptr<CTBL_ElementTemplate>, std::shared_ptr<CTBL_ElementPlaceholder>, std::shared_ptr<CTBL_ElementScope>, std::shared_ptr<CTBL_Element>, decltype(CTBL_Element().id), std::shared_ptr<CTBL_IdentifierScope>, std::vector<std::shared_ptr<CTBL_Item>>> {};

        struct CTBL_ValidateParsingProcessor : public CPPHJSON_CTBL_Parsing_Processor<CTBL_ValidateParsingProcessorTypeBundle>{

            void prepare_for_parsing() {}

            CTBL_Element_Definition_Type create_element_definition(CTBL_Scope_Type& scope){return CTBL_Element_Definition_Type(new CTBL_ElementDefinition());}

            CTBL_Element_Template_Type create_element_template(CTBL_Scope_Type& scope){return CTBL_Element_Template_Type(new CTBL_ElementTemplate());}

            CTBL_Element_Placeholder_Type create_element_placeholder(CTBL_Scope_Type& scope){return CTBL_Element_Placeholder_Type(new CTBL_ElementPlaceholder());}

            CTBL_Element_Scope_Type create_element_scope(CTBL_Scope_Type& scope){return CTBL_Element_Scope_Type(new CTBL_ElementScope());}

            CTBL_Element_Type create_element(CTBL_Scope_Type& scope){return CTBL_Element_Type(new CTBL_Element());}

            /* --------- tag processing ---------- */

            CTBL_Identifier_Type convert_token_to_identifier(CHJSON_Token *token){return std::string((char*) token->char_buffer, token->char_buffer_size);}

            CTBL_Identifier_Type convert_string_to_identifier(const char* identifier){return CTBL_Identifier_Type(identifier);}

            bool add_element_definition_inherits(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){
                if(scope->element_definitions.find(identifier) != scope->element_definitions.end()){
                    element_definition->inherits.push_back(identifier);
                    return true;
                }
                return false;
            };

            bool add_element_template_inherits(CTBL_Scope_Type& scope, CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){
                if(scope->element_definitions.find(identifier) != scope->element_definitions.end()){
                    element_template->inherits.push_back(identifier);
                    return true;
                }
                return false;
            };

            bool add_element_inherits(CTBL_Scope_Type& scope, CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){
                if(scope->element_definitions.find(identifier) != scope->element_definitions.end()){
                    element->inherits.push_back(identifier);
                    return true;
                }
                return false;
            };

            void add_element_definition_index(CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){
                element_definition->index.push_back(identifier);
            };

            void add_element_template_index(CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){
                element_template->index.push_back(identifier);
            };

            void add_element_index(CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){
                element->index.push_back(identifier);
            };

            bool set_element_id(CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){
                element->id = std::move(identifier);
                return true;
            };

            void set_element_definition_name(CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){
                element_definition->name = std::move(identifier);
            };

            void set_element_template_placeholder(CTBL_Element_Template_Type& element_template, const CPPHJSON_CTBL_Placeholder& placeholder){
                element_template->has_placeholder = true;
                element_template->placeholder = placeholder;
            };

            void set_element_placeholder_placeholder(CTBL_Element_Placeholder_Type& element_placeholder, const CPPHJSON_CTBL_Placeholder& placeholder){
                element_placeholder->placeholder = placeholder;
            };

            /* --------- properties processing ---------- */

            void set_element_definition_properties(CTBL_Element_Definition_Type& element_definition, CJSON_Value_Type&& cjson_value){
                element_definition->properties = std::move(cjson_value);
            };

            void set_element_template_properties(CTBL_Element_Template_Type& element_template, CJSON_Value_Type&& cjson_value){
                element_template->properties = std::move(cjson_value);
            };

            void set_element_properties(CTBL_Element_Type& element, CJSON_Value_Type&& cjson_value){
                element->properties = std::move(cjson_value);
            };

            CJSON_Value_Type create_string_property(const char* property_key, CHJSON_Token *token){
                auto obj = new CJsonObject();
                obj->properties.emplace(property_key, CJsonValue(std::unique_ptr<JsonValue>(new JsonString(std::string((char*) token->char_buffer, token->char_buffer_size)))));
                return CJsonValue(std::unique_ptr<JsonValue>(obj));
            };

            /* --------- assemble children ---------- */

            void add_element_definition_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Definition_Type&& element_definition){
                element_definition->parent = parent_element_definition;
                parent_element_definition->children.push_back(std::move(element_definition));
            };

            void add_element_template_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Template_Type&& element_template){
                element_template->parent = parent_element_definition;
                parent_element_definition->children.push_back(std::move(element_template));
            };

            void add_element_placeholder_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Placeholder_Type&& element_placeholder){
                element_placeholder->parent = parent_element_definition;
                parent_element_definition->children.push_back(std::move(element_placeholder));
            };

            void add_element_scope_to_element_definition_children(CTBL_Element_Definition_Type& parent_element_definition, CTBL_Element_Scope_Type&& element_scope){
                element_scope->parent = parent_element_definition;
                parent_element_definition->children.push_back(std::move(element_scope));
            };

            void add_element_definition_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Definition_Type&& element_definition){
                element_definition->parent = parent_element_template;
                parent_element_template->children.push_back(std::move(element_definition));
            };

            void add_element_template_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Template_Type&& element_template){
                element_template->parent = parent_element_template;
                parent_element_template->children.push_back(std::move(element_template));
            };

            void add_placeholder_element_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Placeholder_Type&& element_placeholder){
                element_placeholder->parent = parent_element_template;
                parent_element_template->children.push_back(std::move(element_placeholder));
            };

            void add_element_scope_to_element_template_children(CTBL_Element_Template_Type& parent_element_template, CTBL_Element_Scope_Type&& element_scope){
                element_scope->parent = parent_element_template;
                parent_element_template->children.push_back(std::move(element_scope));
            };

            void add_element_definition_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Definition_Type&& element_definition){
                element_definition->parent = parent_element;
                parent_element->children.push_back(std::move(element_definition));
            };

            void add_element_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Type&& element){
                element->parent = parent_element;
                parent_element->children.push_back(std::move(element));
            };

            void add_element_scope_to_element_children(CTBL_Element_Type& parent_element, CTBL_Element_Scope_Type&& element_scope){
                element_scope->parent = parent_element;
                parent_element->children.push_back(std::move(element_scope));
            };

            void add_element_definition_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Definition_Type&& element_definition){
                element_definition->parent = parent_element_scope;
                parent_element_scope->children.push_back(std::move(element_definition));
            };

            void add_element_template_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Template_Type&& element_template){
                element_template->parent = parent_element_scope;
                parent_element_scope->children.push_back(std::move(element_template));
            };

            void add_element_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Type&& element){
                element->parent = parent_element_scope;
                parent_element_scope->children.push_back(std::move(element));
            };

            void add_placeholder_element_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Placeholder_Type&& element_placeholder){
                element_placeholder->parent = parent_element_scope;
                parent_element_scope->children.push_back(std::move(element_placeholder));
            };

            void add_element_scope_to_element_scope_children(CTBL_Element_Scope_Type& parent_element_scope, CTBL_Element_Scope_Type&& element_scope){
                element_scope->parent = parent_element_scope;
                parent_element_scope->children.push_back(std::move(element_scope));
            };

            void add_element_definition_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Definition_Type&& element_definition){
                result_list.push_back(std::move(element_definition));
            };

            void add_element_template_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Template_Type&& element_template){
                result_list.push_back(std::move(element_template));
            };

            void add_element_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Type&& element){
                result_list.push_back(std::move(element));
            };

            void add_element_scope_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Scope_Type&& element_scope){
                result_list.push_back(std::move(element_scope));
            };

            void add_placeholder_element_to_result_list(CTBL_Result_List_Type& result_list, CTBL_Element_Placeholder_Type&& element_placeholder){
                result_list.push_back(std::move(element_placeholder));
            }

            /* ---------- scope management ---------- */

            CTBL_Scope_Type create_scope(){
                return std::shared_ptr<CTBL_IdentifierScope>(new CTBL_IdentifierScope());
            };

            CTBL_Scope_Type clone_scope(CTBL_Scope_Type& scope){
                auto new_scope = create_scope();
                for(auto &v : scope->element_definitions){
                    new_scope->element_definitions.insert(v);
                }
                return new_scope;
            };

            CTBL_Scope_Type create_scope_reference(CTBL_Scope_Type& scope){
                return scope;
            };

            CTBL_Scope_Type insert_element_definition_into_scope(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, bool after_element_definition){
                scope->element_definitions.insert(element_definition->name);
                return scope;
            };
        };



        /* Encapsulated tokenizer and CPPHJSON_CTBL_Parsing_Token_Consumer on a single object that fully parses an input stream and produces a CTBL element object */
        class CTBLValidateParser{
        public:
            template<typename I>
            std::pair<std::vector<std::shared_ptr<CTBL_Item>>, std::shared_ptr<CTBL_IdentifierScope>> parse(I& input, std::shared_ptr<CTBL_IdentifierScope> scope=std::shared_ptr<CTBL_IdentifierScope>(new CTBL_IdentifierScope())){
                token_consumer.prepare_for_parsing(scope);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                return {std::move(token_consumer.result_list), std::move(token_consumer.item_stack[0].scope)};
            }

        private:
            /* CTBL syntax token consumer */
            class TokenConsumer : public CPPHJSON_CTBL_Parsing_Token_Consumer<CTBL_ValidateParsingProcessor>{
            public:
                void handle_error(size_t offset, const char* error_msg){
                    this->error_msg = std::string("CTBL parsing error (") + std::to_string(offset) + std::string(") : ") + std::string(error_msg);
                }
                std::string error_msg;
            } token_consumer;

            /* Custom CTBL tokenizer */
            class CTBLTokenizer : public CPPHJSON_Tokenizer<256, 256>{
            public:
                CTBLTokenizer() : CPPHJSON_Tokenizer(CPPHJSON_Tokenizing_Mode::CTBL) {}

                /* CHJSON_Tokenizer_Error_Func implementation */;
                static void JsonTokenizerErrorHandler(void* param, struct CHJSON_Tokenizer_State* state, int error_code){
                    throw std::runtime_error(CHJSON_Tokenizer_Get_Error_Msg_For_Code(error_code));
                }

                void apply_tokenizer_settings(CHJSON_Tokenizer_State* state){
                    /* set custom error handler to throw C++ exception */
                    CHJSON_Tokenizer_Set_Error_Function(state, &JsonTokenizerErrorHandler, NULL);

                    /* enable CTBL text segments */
                    CHJSON_Tokenizer_Set_CTBL_Text_Mode(state, 1);

                    /* set that spaces on text segments should be emitted */
                    CHJSON_Tokenizer_Set_CTBL_Text_Emit_Spaces(state, 1);

                    /* pause tokenizing after every root CTBL element */
                    CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_CTBL_ELEMENT);
                }
            }tokenizer;
        };
    }
}
#endif
