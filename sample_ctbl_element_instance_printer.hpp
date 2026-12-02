/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_PRINTER_HPP
#define CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_PRINTER_HPP
#include "sample_ctbl_printer.hpp"
#include "sample_ctbl_element_instance.hpp"


namespace cpphjson{

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Direct::CTBL_Item>>::serialize(const CTBL_Element_Instance<CTBL_Direct::CTBL_Item>& value, O& output){
        CTBL_Direct::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Direct::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->get_inheritance_list_names(), output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += serialize_properties(element_base->properties, output);
        if(value.children.size() > 0){
            total_size += output.write('(');
            for(const auto& c : value.children){
                total_size += serialize(*c, output);
            }
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Direct::CTBL_Item>>::print_single_line(const CTBL_Element_Instance<CTBL_Direct::CTBL_Item>& value, O& output){
        CTBL_Direct::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Direct::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->get_inheritance_list_names(), output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += print_properties(element_base->properties, output);
        if(value.children.size() > 0){
            total_size += output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write(' ') + print_single_line(*c, output);
            }
            total_size += output.write(" )");
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Direct::CTBL_Item>>::print_multi_line(const CTBL_Element_Instance<CTBL_Direct::CTBL_Item>& value, O& output, size_t spaces, bool all){
        CTBL_Direct::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Direct::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->get_inheritance_list_names(), output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += print_properties(element_base->properties, output);
        if(value.children.size() > 0){
            size_t total_size = output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write('\n');
                for(size_t i=0; i<spaces + indent_spaces; i++)
                    total_size += output.write(' ');
                if(all || exceeded_max_characters(*c, spaces + indent_spaces)){
                    total_size += print_multi_line(*c, output, spaces + indent_spaces, all);
                } else {
                    total_size += print_single_line(*c, output);
                }
            }
            total_size += output.write('\n');
            for(size_t i=0; i<spaces; i++)
                total_size += output.write(' ');
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Direct::CTBL_Item>>::single_line_size(const CTBL_Element_Instance<CTBL_Direct::CTBL_Item>& value, size_t max_characters){
        CTBL_Direct::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Direct::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = 1;
        total_size += id_size(value.id);
        if(element_base){
            total_size += inherits_size(element_base->get_inheritance_list_names());
            total_size += index_size(element_base->index);
        }
        total_size += 1;
        if(element_base)
            total_size += properties_size(element_base->properties);
        if(value.children.size() > 0){
            total_size += 2;
            for(const auto& c : value.children){
                total_size += 1 + single_line_size(*c, max_characters);
                if(total_size > max_characters)
                    return total_size;
            }
            total_size += 2;
        }
        return total_size;
    }

    /* --------------------------------------------- */

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>>::serialize(const CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>& value, O& output){
        CTBL_Indirect::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Indirect::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->inherits, output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += serialize_properties(element_base->properties, output);
        if(value.children.size() > 0){
            total_size += output.write('(');
            for(const auto& c : value.children){
                total_size += serialize(*c, output);
            }
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>>::print_single_line(const CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>& value, O& output){
        CTBL_Indirect::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Indirect::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->inherits, output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += print_properties(element_base->properties, output);
        if(value.children.size() > 0){
            total_size += output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write(' ') + print_single_line(*c, output);
            }
            total_size += output.write(" )");
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>>::print_multi_line(const CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>& value, O& output, size_t spaces, bool all){
        CTBL_Indirect::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Indirect::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        if(element_base){
            total_size += serialize_inherits(element_base->inherits, output);
            total_size += serialize_index(element_base->index, output);
        }
        total_size += output.write("]");
        if(element_base)
            total_size += print_properties(element_base->properties, output);
        if(value.children.size() > 0){
            size_t total_size = output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write('\n');
                for(size_t i=0; i<spaces + indent_spaces; i++)
                    total_size += output.write(' ');
                if(all || exceeded_max_characters(*c, spaces + indent_spaces)){
                    total_size += print_multi_line(*c, output, spaces + indent_spaces, all);
                } else {
                    total_size += print_single_line(*c, output);
                }
            }
            total_size += output.write('\n');
            for(size_t i=0; i<spaces; i++)
                total_size += output.write(' ');
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>
    inline size_t CTBL_Printer<CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>>::single_line_size(const CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>& value, size_t max_characters){
        CTBL_Indirect::CTBL_ElementItem* element_base = value.sources.size() > 0 ? static_cast<CTBL_Indirect::CTBL_ElementItem*>(value.sources[value.sources.size()-1].get()) : nullptr;
        size_t total_size = 1;
        total_size += id_size(value.id);
        if(element_base){
            total_size += inherits_size(element_base->inherits);
            total_size += index_size(element_base->index);
        }
        total_size += 1;
        if(element_base)
            total_size += properties_size(element_base->properties);
        if(value.children.size() > 0){
            total_size += 2;
            for(const auto& c : value.children){
                total_size += 1 + single_line_size(*c, max_characters);
                if(total_size > max_characters)
                    return total_size;
            }
            total_size += 2;
        }
        return total_size;
    }

    /*template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Node>::serialize(const CTBL_Node& value, O& output){
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        total_size += serialize_index(value.index, output);
        total_size += output.write("]");
        total_size += serialize_properties(value.properties, output);
        if(value.children.size() > 0){
            total_size += output.write('(');
            for(const auto& c : value.children){
                total_size += serialize(*c, output);
            }
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Node>::print_single_line(const CTBL_Node& value, O& output){
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        total_size += serialize_index(value.index, output);
        total_size += output.write("]");
        total_size += print_properties(value.properties, output);
        if(value.children.size() > 0){
            total_size += output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write(' ') + print_single_line(*c, output);
            }
            total_size += output.write(" )");
        }
        return total_size;
    }

    template<>template<typename O>
    inline size_t CTBL_Printer<CTBL_Node>::print_multi_line(const CTBL_Node& value, O& output, size_t spaces, bool all){
        size_t total_size = output.write("[");
        total_size += serialize_id(value.id, output);
        total_size += serialize_index(value.index, output);
        total_size += output.write("]");
        total_size += print_properties(value.properties, output);
        if(value.children.size() > 0){
            size_t total_size = output.write(" (");
            for(const auto& c : value.children){
                total_size += output.write('\n');
                for(size_t i=0; i<spaces + indent_spaces; i++)
                    total_size += output.write(' ');
                if(all || exceeded_max_characters(*c, spaces + indent_spaces)){
                    total_size += print_multi_line(*c, output, spaces + indent_spaces, all);
                } else {
                    total_size += print_single_line(*c, output);
                }
            }
            total_size += output.write('\n');
            for(size_t i=0; i<spaces; i++)
                total_size += output.write(' ');
            total_size += output.write(')');
        }
        return total_size;
    }

    template<>
    inline size_t CTBL_Printer<CTBL_Node>::single_line_size(const CTBL_Node& value, size_t max_characters){
        size_t total_size = 1;
        total_size += id_size(value.id);
        total_size += index_size(value.index);
        total_size += 1;
        total_size += properties_size(value.properties);
        if(value.children.size() > 0){
            total_size += 2;
            for(const auto& c : value.children){
                total_size += 1 + single_line_size(*c, max_characters);
                if(total_size > max_characters)
                    return total_size;
            }
            total_size += 2;
        }
        return total_size;
    }*/

    typedef CTBL_Printer<CTBL_Node> CTBL_NodePrinter;

    namespace CTBL_Direct{
        typedef CTBL_Printer<CTBL_Element_Instance<CTBL_Direct::CTBL_Item>> CTBL_ElementInstancePrinter;
    }

    namespace CTBL_Indirect{
        typedef CTBL_Printer<CTBL_Element_Instance<CTBL_Indirect::CTBL_Item>> CTBL_ElementInstancePrinter;
    }
}
#endif
