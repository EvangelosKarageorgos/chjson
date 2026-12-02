/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_SIMPLE_PRINTER_HPP
#define CPPHJSON_SAMPLE_CTBL_SIMPLE_PRINTER_HPP
#include "sample_ctbl_printer.hpp"
#include "sample_ctbl_item.hpp"

namespace cpphjson{



    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Direct::CTBL_Item>::serialize(const CTBL_Direct::CTBL_Item& value, O& output){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                for(const auto& c : e.children){
                    total_size += serialize(*c, output);
                }
                total_size += output.write("|)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Direct::CTBL_Item>::print_single_line(const CTBL_Direct::CTBL_Item& value, O& output){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                for(const auto& c : e.children){
                    total_size += output.write(' ') + print_single_line(*c, output);;
                }
                total_size += output.write(" |)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(const auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Direct::CTBL_Item>::print_multi_line(const CTBL_Direct::CTBL_Item& value, O& output, size_t spaces, bool all){
        auto print_multi_line_children = [this](const decltype(CTBL_Direct::CTBL_StructuralItem::children)& children, O& output, size_t spaces, bool all){
            size_t total_size = 0;
            for(const auto& c : children){
                total_size += output.write('\n');
                for(size_t i=0; i<spaces + this->indent_spaces; i++)
                    total_size += output.write(' ');
                if(all || c->type == CTBL_ItemType::element_scope || this->exceeded_max_characters(*c, spaces + this->indent_spaces)){
                    total_size += this->print_multi_line(*c, output, spaces + this->indent_spaces, all);
                } else {
                    total_size += this->print_single_line(*c, output);
                }
            }
            total_size += output.write('\n');
            for(size_t i=0; i<spaces; i++)
                total_size += output.write(' ');
            return total_size;
        };

        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                total_size += print_multi_line_children(e.children, output, spaces, all);
                total_size += output.write("|)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>
    inline size_t CTBL_Printer<CTBL_Direct::CTBL_Item>::single_line_size(const CTBL_Direct::CTBL_Item& value, size_t max_characters){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementDefinition&>(value);
                size_t total_size = 2;
                total_size += inherits_size(e.get_inheritance_list_names(), true);
                total_size += e.name.size();
                total_size += index_size(e.index);
                total_size += 2;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementTemplate&>(value);
                size_t total_size = 1;
                if(e.has_placeholder)
                    total_size += placeholder_size(e.placeholder);
                total_size += inherits_size(e.get_inheritance_list_names());
                total_size += index_size(e.index);
                total_size += 1;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementPlaceholder&>(value);
                return placeholder_size(e.placeholder);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_ElementScope&>(value);
                size_t total_size = 2;
                for(const auto& c : e.children){
                    total_size += 1 + single_line_size(*c, max_characters);
                    if(total_size > max_characters)
                        return total_size;
                }
                total_size += 3;
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Direct::CTBL_Element&>(value);
                size_t total_size = 1;
                total_size += id_size(e.id);
                total_size += inherits_size(e.get_inheritance_list_names());
                total_size += index_size(e.index);
                total_size += 1;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    /* -------------------------------------------- */

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Indirect::CTBL_Item>::serialize(const CTBL_Indirect::CTBL_Item& value, O& output){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                for(const auto& c : e.children){
                    total_size += serialize(*c, output);
                }
                total_size += output.write("|)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += serialize_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write('(');
                    for(const auto& c : e.children){
                        total_size += serialize(*c, output);
                    }
                    total_size += output.write(')');
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Indirect::CTBL_Item>::print_single_line(const CTBL_Indirect::CTBL_Item& value, O& output){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(const auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(const auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                for(const auto& c : e.children){
                    total_size += output.write(' ') + print_single_line(*c, output);;
                }
                total_size += output.write(" |)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    total_size += output.write(" (");
                    for(const auto& c : e.children){
                        total_size += output.write(' ') + print_single_line(*c, output);
                    }
                    total_size += output.write(" )");
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Indirect::CTBL_Item>::print_multi_line(const CTBL_Indirect::CTBL_Item& value, O& output, size_t spaces, bool all){
        const auto print_multi_line_children = [this](const decltype(CTBL_Indirect::CTBL_StructuralItem::children)& children, O& output, size_t spaces, bool all){
            size_t total_size = 0;
            for(const auto& c : children){
                total_size += output.write('\n');
                for(size_t i=0; i<spaces + this->indent_spaces; i++)
                    total_size += output.write(' ');
                if(all || c->type == CTBL_ItemType::element_scope || this->exceeded_max_characters(*c, spaces + this->indent_spaces)){
                    total_size += this->print_multi_line(*c, output, spaces + this->indent_spaces, all);
                } else {
                    total_size += this->print_single_line(*c, output);
                }
            }
            total_size += output.write('\n');
            for(size_t i=0; i<spaces; i++)
                total_size += output.write(' ');
            return total_size;
        };

        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementDefinition&>(value);
                size_t total_size = output.write("[[");
                total_size += serialize_inherits(e.get_inheritance_list_names(), output, true);
                total_size += output.write(e.name);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementTemplate&>(value);
                size_t total_size = output.write("[");
                if(e.has_placeholder)
                    total_size += serialize_placeholder(e.placeholder, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementPlaceholder&>(value);
                return serialize_placeholder(e.placeholder, output);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementScope&>(value);
                size_t total_size = output.write("(|");
                total_size += print_multi_line_children(e.children, output, spaces, all);
                total_size += output.write("|)");
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_Element&>(value);
                size_t total_size = output.write("[");
                total_size += serialize_id(e.id, output);
                total_size += serialize_inherits(e.get_inheritance_list_names(), output);
                total_size += serialize_index(e.index, output);
                total_size += output.write("]");
                total_size += print_properties(e.properties, output);
                if(e.children.size() > 0){
                    size_t total_size = output.write(" (");
                    total_size += print_multi_line_children(e.children, output, spaces, all);
                    total_size += output.write(')');
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    template<>
    inline size_t CTBL_Printer<CTBL_Indirect::CTBL_Item>::single_line_size(const CTBL_Indirect::CTBL_Item& value, size_t max_characters){
        switch(value.type){
            case CTBL_ItemType::element_definition:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementDefinition&>(value);
                size_t total_size = 2;
                total_size += inherits_size(e.get_inheritance_list_names(), true);
                total_size += e.name.size();
                total_size += index_size(e.index);
                total_size += 2;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            case CTBL_ItemType::element_template:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementTemplate&>(value);
                size_t total_size = 1;
                if(e.has_placeholder)
                    total_size += placeholder_size(e.placeholder);
                total_size += inherits_size(e.get_inheritance_list_names());
                total_size += index_size(e.index);
                total_size += 1;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            case CTBL_ItemType::element_placeholder:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementPlaceholder&>(value);
                return placeholder_size(e.placeholder);
            }
            case CTBL_ItemType::element_scope:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_ElementScope&>(value);
                size_t total_size = 2;
                for(const auto& c : e.children){
                    total_size += 1 + single_line_size(*c, max_characters);
                    if(total_size > max_characters)
                        return total_size;
                }
                total_size += 3;
                return total_size;
            }
            case CTBL_ItemType::element:{
                const auto& e = static_cast<const CTBL_Indirect::CTBL_Element&>(value);
                size_t total_size = 1;
                total_size += id_size(e.id);
                total_size += inherits_size(e.get_inheritance_list_names());
                total_size += index_size(e.index);
                total_size += 1;
                total_size += properties_size(e.properties);
                if(e.children.size() > 0){
                    total_size += 2;
                    for(const auto& c : e.children){
                        total_size += 1 + single_line_size(*c, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    total_size += 2;
                }
                return total_size;
            }
            default:
                return 0;
        }
    }

    namespace CTBL_Direct{
        typedef CTBL_Printer<CTBL_Direct::CTBL_Item> CTBL_ElementPrinter;
    }

    namespace CTBL_Indirect{
        typedef CTBL_Printer<CTBL_Indirect::CTBL_Item> CTBL_ElementPrinter;
    }
}
#endif
