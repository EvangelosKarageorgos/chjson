/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_PARSER_HPP
#define CPPHJSON_SAMPLE_CTBL_PARSER_HPP

#include "sample_ctbl_item.hpp"
#include "sample_cjson_parser.hpp"
#include "cpphjson_ctbl.hpp"

namespace cpphjson{

    namespace CTBL_Direct{

        /*
            A CTBL parser that retains most information after parse, making modifications impossible, but parsing and building instances faster.
        */

        struct CTBL_FullParsingProcessorTypeBundle : public CPPHJSON_CTBL_Parsing_Processor_Type_Bundle<CJsonParsingProcessor, std::shared_ptr<CTBL_ElementDefinition>, std::shared_ptr<CTBL_ElementTemplate>, std::shared_ptr<CTBL_ElementPlaceholder>, std::shared_ptr<CTBL_ElementScope>, std::shared_ptr<CTBL_Element>, decltype(CTBL_Element().id), std::shared_ptr<CTBL_Scope>, std::vector<std::shared_ptr<CTBL_Item>>> {};

        struct CTBL_FullParsingProcessor : public CPPHJSON_CTBL_Parsing_Processor<CTBL_FullParsingProcessorTypeBundle>{

            void prepare_for_parsing() {}

            CTBL_Element_Definition_Type create_element_definition(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementDefinition();
                el->scope = scope;
                return CTBL_Element_Definition_Type(el);
            }

            CTBL_Element_Template_Type create_element_template(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementTemplate();
                el->scope = scope;
                return CTBL_Element_Template_Type(el);
            }

            CTBL_Element_Placeholder_Type create_element_placeholder(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementPlaceholder();
                el->scope = scope;
                return CTBL_Element_Placeholder_Type(el);
            }

            CTBL_Element_Scope_Type create_element_scope(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementScope();
                el->scope = scope;
                return CTBL_Element_Scope_Type(el);
            }

            CTBL_Element_Type create_element(CTBL_Scope_Type& scope){
                auto el = new CTBL_Element();
                el->scope = scope;
                return CTBL_Element_Type(el);
            }

            /* --------- tag processing ---------- */

            CTBL_Identifier_Type convert_token_to_identifier(CHJSON_Token *token){return std::string((char*) token->char_buffer, token->char_buffer_size);}

            CTBL_Identifier_Type convert_string_to_identifier(const char* identifier){return CTBL_Identifier_Type(identifier);}

            bool add_element_definition_inherits(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element_definition->inherits.push_back(std::get<1>(*it));
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
                }
                return false;
            };

            bool add_element_template_inherits(CTBL_Scope_Type& scope, CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element_template->inherits.push_back(std::get<1>(*it));
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
                }
                return false;
            };

            bool add_element_inherits(CTBL_Scope_Type& scope, CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element->inherits.push_back(std::get<1>(*it));
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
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
                return std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
            };

            CTBL_Scope_Type clone_scope(CTBL_Scope_Type& scope){
                auto new_scope = create_scope();
                new_scope->parent = scope;
                for(auto &v : scope->element_definitions){
                    new_scope->element_definitions.insert(v);
                }
                scope->children.push_back(new_scope);
                return new_scope;
            };

            CTBL_Scope_Type create_scope_reference(CTBL_Scope_Type& scope){
                return scope;
            };

            CTBL_Scope_Type insert_element_definition_into_scope(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, bool after_element_definition){
                if(scope->element_definitions.find(element_definition->name) == scope->element_definitions.end())
                    scope->element_definitions.emplace(element_definition->name, element_definition);
                else
                    scope->element_definitions[element_definition->name] = element_definition;
                element_definition->affected_scope = scope;
                return scope;
            };
        };

        /* Encapsulated tokenizer and CPPHJSON_CTBL_Parsing_Token_Consumer on a single object that fully parses an input stream and produces CTBL objects */
        class CTBL_Parser{
        public:
            template<typename I>
            std::pair<std::vector<std::shared_ptr<CTBL_Item>>, std::shared_ptr<CTBL_Scope>> parse(I& input, std::shared_ptr<CTBL_Scope> scope){
                token_consumer.prepare_for_parsing(scope);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                return {std::move(token_consumer.result_list), std::move(token_consumer.item_stack[0].scope)};
            }

        private:
            /* CTBL syntax token consumer */
            class TokenConsumer : public CPPHJSON_CTBL_Parsing_Token_Consumer<CTBL_FullParsingProcessor>{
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


    /* ---------------------------------------------- */


    namespace CTBL_Indirect{

        /*
            A CTBL parser that retains all information after parse, making modifications to element definitions and elements possible.
        */

        struct CTBL_FullParsingProcessorTypeBundle : public CPPHJSON_CTBL_Parsing_Processor_Type_Bundle<CJsonParsingProcessor, std::shared_ptr<CTBL_ElementDefinition>, std::shared_ptr<CTBL_ElementTemplate>, std::shared_ptr<CTBL_ElementPlaceholder>, std::shared_ptr<CTBL_ElementScope>, std::shared_ptr<CTBL_Element>, decltype(CTBL_Element().id), std::shared_ptr<CTBL_Scope>, std::vector<std::shared_ptr<CTBL_Item>>> {};

        struct CTBL_FullParsingProcessor : public CPPHJSON_CTBL_Parsing_Processor<CTBL_FullParsingProcessorTypeBundle>{

            void prepare_for_parsing() {}

            CTBL_Element_Definition_Type create_element_definition(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementDefinition();
                el->scope = scope;
                return CTBL_Element_Definition_Type(el);
            }

            CTBL_Element_Template_Type create_element_template(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementTemplate();
                el->scope = scope;
                return CTBL_Element_Template_Type(el);
            }

            CTBL_Element_Placeholder_Type create_element_placeholder(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementPlaceholder();
                el->scope = scope;
                return CTBL_Element_Placeholder_Type(el);
            }

            CTBL_Element_Scope_Type create_element_scope(CTBL_Scope_Type& scope){
                auto el = new CTBL_ElementScope();
                el->scope = scope;
                return CTBL_Element_Scope_Type(el);
            }

            CTBL_Element_Type create_element(CTBL_Scope_Type& scope){
                auto el = new CTBL_Element();
                el->scope = scope;
                return CTBL_Element_Type(el);
            }

            /* --------- tag processing ---------- */

            CTBL_Identifier_Type convert_token_to_identifier(CHJSON_Token *token){return std::string((char*) token->char_buffer, token->char_buffer_size);}

            CTBL_Identifier_Type convert_string_to_identifier(const char* identifier){return CTBL_Identifier_Type(identifier);}

            bool add_element_definition_inherits(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element_definition->inherits.push_back(identifier);
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
                }
                return false;
            };

            bool add_element_template_inherits(CTBL_Scope_Type& scope, CTBL_Element_Template_Type& element_template, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element_template->inherits.push_back(identifier);
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
                }
                return false;
            };

            bool add_element_inherits(CTBL_Scope_Type& scope, CTBL_Element_Type& element, CTBL_Identifier_Type&& identifier){
                auto current_scope = scope;
                while(current_scope){
                    auto it = current_scope->element_definitions.find(identifier);
                    if(it != current_scope->element_definitions.end()){
                        element->inherits.push_back(identifier);
                        return true;
                    }
                    current_scope = current_scope->parent.lock();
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
                return std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
            };

            CTBL_Scope_Type clone_scope(CTBL_Scope_Type& scope){
                auto new_scope = create_scope();
                new_scope->parent = scope;
                scope->children.push_back(new_scope);
                return new_scope;
            };

            CTBL_Scope_Type create_scope_reference(CTBL_Scope_Type& scope){
                return scope;
            };

            CTBL_Scope_Type insert_element_definition_into_scope(CTBL_Scope_Type& scope, CTBL_Element_Definition_Type& element_definition, bool after_element_definition){
                if(false && after_element_definition){
                    scope->element_definitions.emplace(element_definition->name, element_definition);
                    element_definition->affected_scope = scope;
                    return scope;
                } else {
                    auto new_scope = create_scope();
                    new_scope->parent = scope;
                    scope->children.push_back(new_scope);
                    new_scope->element_definitions.emplace(element_definition->name, element_definition);
                    element_definition->affected_scope = new_scope;
                    return new_scope;
                }
            };
        };

        /* Encapsulated tokenizer and CPPHJSON_CTBL_Parsing_Token_Consumer on a single object that fully parses an input stream and produces CTBL objects */
        class CTBL_Parser{
        public:
            template<typename I>
            std::pair<std::vector<std::shared_ptr<CTBL_Item>>, std::shared_ptr<CTBL_Scope>> parse(I& input, std::shared_ptr<CTBL_Scope> scope){
                token_consumer.prepare_for_parsing(scope);
                tokenizer.under_definition = false;
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                return {std::move(token_consumer.result_list), std::move(token_consumer.item_stack[0].scope)};
            }

            template<typename I>
            std::vector<std::shared_ptr<CTBL_Item>> insert_before(std::vector<std::shared_ptr<CTBL_Item>>& item_list, std::shared_ptr<CTBL_Item> item, I& input){
                auto scope = item->scope.lock();
                auto parent = item->parent.lock();
                auto& correct_item_list = parent ? parent->children : item_list;
                if(parent)
                    tokenizer.under_definition = under_definition(parent);
                else
                    tokenizer.under_definition = false;
                tokenizer.under_definition = under_definition(item);
                token_consumer.prepare_for_parsing(scope, tokenizer.under_definition);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                int item_index = find_item_index(correct_item_list, item.get());
                for(auto& c : token_consumer.result_list){
                    c->parent = parent;
                    correct_item_list.insert(correct_item_list.begin() + (item_index++), c);
                }
                if(scope.get() != token_consumer.item_stack[0].scope.get())
                    inject_scope(correct_item_list, scope, item_index, token_consumer.item_stack[0].scope);
                return std::move(token_consumer.result_list);
            }

            template<typename I>
            std::vector<std::shared_ptr<CTBL_Item>> insert_after(std::vector<std::shared_ptr<CTBL_Item>>& item_list, std::shared_ptr<CTBL_Item> item, I& input){
                auto scope = item->get_affected_scope().lock();
                if(!scope)
                    scope = item->scope.lock();
                auto parent = item->parent.lock();
                auto& correct_item_list = parent ? parent->children : item_list;
                if(parent)
                    tokenizer.under_definition = under_definition(parent);
                else
                    tokenizer.under_definition = false;
                token_consumer.prepare_for_parsing(scope, tokenizer.under_definition);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                int item_index = find_item_index(correct_item_list, item.get()) + 1;
                for(auto& c : token_consumer.result_list){
                    c->parent = parent;
                    correct_item_list.insert(correct_item_list.begin() + (item_index++), c);
                }
                if(scope.get() != token_consumer.item_stack[0].scope.get())
                    inject_scope(correct_item_list, scope, item_index, token_consumer.item_stack[0].scope);
                return std::move(token_consumer.result_list);
            }

            template<typename I>
            std::vector<std::shared_ptr<CTBL_Item>> append_under(std::shared_ptr<CTBL_StructuralItem> item, I& input){
                std::shared_ptr<CTBL_Scope> scope;
                std::shared_ptr<CTBL_Scope> item_scope;
                if(item->children.size() == 0){
                    item_scope = item->scope.lock();
                    scope = token_consumer.parsing_processor.create_scope();
                    scope->parent = item_scope;
                } else {
                    scope = (*std::prev(item->children.end()))->get_affected_scope().lock();
                    if(!scope)
                        scope = (*std::prev(item->children.end()))->scope.lock();
                }
                tokenizer.under_definition = under_definition(item);
                token_consumer.prepare_for_parsing(scope, tokenizer.under_definition);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                if(item->children.size() == 0){
                    item_scope->children.push_back(scope);
                }
                for(auto& c : token_consumer.result_list){
                    c->parent = item;
                    item->children.push_back(c);
                }
                return std::move(token_consumer.result_list);
            }

            template<typename I>
            std::vector<std::shared_ptr<CTBL_Item>> replace(std::vector<std::shared_ptr<CTBL_Item>>& item_list, std::shared_ptr<CTBL_Item> item, I& input){
                // delete item
                auto parent = item->parent.lock();
                auto& correct_item_list = parent ? parent->children : item_list;
                auto scope = item->get_affected_scope().lock();
                if(!scope)
                    scope = item->scope.lock();
                int item_index = find_item_index(correct_item_list, item.get());

                auto affected_scope = item->get_affected_scope().lock();
                if(item->type == CTBL_ItemType::element_definition){
                    auto ed = static_cast<CTBL_ElementDefinition*>(item.get());
                    affected_scope->element_definitions.erase(ed->name);
                }
                if(item->type == CTBL_ItemType::element_definition || item->type == CTBL_ItemType::element_template || item->type == CTBL_ItemType::element_scope || item->type == CTBL_ItemType::element){
                    for(auto& c : static_cast<CTBL_StructuralItem*>(item.get())->children){
                        if(c->scope.lock().get() == affected_scope.get())
                            c->scope = scope;
                    }
                }
                for(auto it=correct_item_list.begin(); it!=correct_item_list.end(); ++it){
                    if(it->get() == item.get()){
                        correct_item_list.erase(it);
                        break;
                    }
                }

                // insert in its place
                if(parent)
                    tokenizer.under_definition = under_definition(parent);
                else
                    tokenizer.under_definition = false;
                token_consumer.prepare_for_parsing(scope, tokenizer.under_definition);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                for(auto& c : token_consumer.result_list){
                    c->parent = parent;
                    correct_item_list.insert(correct_item_list.begin() + (item_index++), c);
                }
                if(scope.get() != token_consumer.item_stack[0].scope.get())
                    inject_scope(correct_item_list, scope, item_index, token_consumer.item_stack[0].scope);
                return std::move(token_consumer.result_list);
            }


            template<typename I>
            std::vector<std::shared_ptr<CTBL_Item>> replace_children(std::shared_ptr<CTBL_StructuralItem> item, I& input){
                tokenizer.under_definition = under_definition(item);

                std::shared_ptr<CTBL_Scope> scope;
                std::shared_ptr<CTBL_Scope> item_scope;
                if(item->children.size() == 0){
                    item_scope = item->scope.lock();
                    scope = token_consumer.parsing_processor.create_scope();
                    scope->parent = item_scope;
                } else {
                    scope = item->children[0]->scope.lock();
                    scope->children.clear();
                    item->children.clear();
                }
                token_consumer.prepare_for_parsing(scope, tokenizer.under_definition);
                if(!tokenizer.tokenize(input, token_consumer)){
                    throw std::runtime_error(token_consumer.error_msg);
                }
                token_consumer.complete_created_item();
                if(item->children.size() == 0){
                    item_scope->children.push_back(scope);
                }
                for(auto& c : token_consumer.result_list){
                    c->parent = item;
                    item->children.push_back(c);
                }
                return std::move(token_consumer.result_list);
            }

            void remove(std::vector<std::shared_ptr<CTBL_Item>>& item_list, std::shared_ptr<CTBL_Item> item){
                auto parent = item->parent.lock();
                auto& correct_item_list = parent ? parent->children : item_list;
                auto item_sc = item->scope.lock();
                auto affected_scope = item->get_affected_scope().lock();
                if(item->type == CTBL_ItemType::element_definition){
                    auto ed = static_cast<CTBL_ElementDefinition*>(item.get());
                    affected_scope->element_definitions.erase(ed->name);
                }
                if(item->type == CTBL_ItemType::element_definition || item->type == CTBL_ItemType::element_template || item->type == CTBL_ItemType::element_scope || item->type == CTBL_ItemType::element){
                    for(auto& c : static_cast<CTBL_StructuralItem*>(item.get())->children){
                        if(c->scope.lock().get() == affected_scope.get())
                            c->scope = item_sc;
                    }
                }
                for(auto it=correct_item_list.begin(); it!=correct_item_list.end(); ++it){
                    if(it->get() == item.get()){
                        correct_item_list.erase(it);
                        break;
                    }
                }
            }

            int find_item_index(const std::vector<std::shared_ptr<CTBL_Item>>& item_list, CTBL_Item* item){
                int i=0;
                for(auto &pc : item_list){
                    if(pc.get() == item)
                        return i;
                    i++;
                }
                return -1;
            }

        private:

            bool under_definition(std::shared_ptr<CTBL_Item> item){
                switch(item->type){
                case CTBL_ItemType::element_definition: case CTBL_ItemType::element_template:
                    return true;
                case CTBL_ItemType::element:
                    return false;
                default: {
                        auto parent = item->parent.lock();
                        if(parent){
                            return under_definition(parent);
                        }
                        return false;
                    }
                }

            }

            void inject_scope(const std::vector<std::shared_ptr<CTBL_Item>>& item_list, std::shared_ptr<CTBL_Scope> scope_at_insert, int after_insert_position, std::shared_ptr<CTBL_Scope> end_scope){
                if((int)item_list.size() <= after_insert_position)
                    return;
                if(scope_at_insert.get() == end_scope.get())
                    return;

                // manually link all elements after insert to point to the end scope
                for(size_t i=after_insert_position; i<item_list.size(); i++){
                    auto child_scope = item_list[i]->scope.lock();
                    if(child_scope){
                        if(child_scope.get() == scope_at_insert.get()){
                            // simple child, just link it to the end scope
                            item_list[i]->scope = end_scope;
                        } else {
                            substitute_scope(scope_at_insert, child_scope, end_scope);
                        }
                    }

                    // if child has children of its own, link their scopes to the end scope
                    if(item_list[i]->type == CTBL_ItemType::element_definition || item_list[i]->type == CTBL_ItemType::element_template || item_list[i]->type == CTBL_ItemType::element_scope || item_list[i]->type == CTBL_ItemType::element){
                        auto& children = static_cast<CTBL_StructuralItem*>(item_list[i].get())->children;
                        if(children.size() > 0){
                            for(auto& it : children){
                                auto child_scope = it->scope.lock();
                                substitute_scope(scope_at_insert, child_scope, end_scope);
                            }
                        }
                    }
                }
            }

            void substitute_scope(std::shared_ptr<CTBL_Scope> scope_at_insert, std::shared_ptr<CTBL_Scope> child_scope, std::shared_ptr<CTBL_Scope> end_scope){
                if(!child_scope || child_scope.get() == end_scope.get())
                    return;

                // find intermediate scope path
                std::shared_ptr<CTBL_Scope> child_scope_parent = child_scope->parent.lock();
                while(child_scope_parent && child_scope_parent.get() != scope_at_insert.get()){
                    if(child_scope_parent.get() == end_scope.get()){
                        return;
                    }
                    child_scope = child_scope_parent;
                    child_scope_parent = child_scope->parent.lock();
                }
                // substitute that scope
                for(auto it = scope_at_insert->children.begin(); it!=scope_at_insert->children.end(); it++){
                    if((*it).get() == child_scope.get()){
                        (*it)->parent = end_scope;
                        end_scope->children.push_back((*it));
                        it = std::prev(scope_at_insert->children.erase(it));
                    }
                }
            }

            /* CTBL syntax token consumer */
            class TokenConsumer : public CPPHJSON_CTBL_Parsing_Token_Consumer<CTBL_FullParsingProcessor>{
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

                bool under_definition = false;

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

                    /* set that the parsed input is either under a template instance of under an element definition */
                    CHJSON_Tokenizer_Set_CTBL_Start_Under_Definition(state, under_definition ? 1 : 0);

                    /* pause tokenizing after every root CTBL element */
                    CHJSON_Tokenizer_Set_Break_Condition(state, CHJSON_BREAK_CONDITION_CTBL_ELEMENT);
                }
            }tokenizer;
        };
    }

}
#endif
