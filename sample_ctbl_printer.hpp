/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_PRINTER_HPP
#define CPPHJSON_SAMPLE_CTBL_PRINTER_HPP
#include "sample_cjson_printer.hpp"

namespace cpphjson{

    template<typename E>
    class CTBL_Printer{
    public:
        CTBL_Printer(size_t indent_spaces=2, size_t max_characters=80) : cjson_printer(indent_spaces, max_characters), indent_spaces(indent_spaces), max_characters(max_characters) {}
        CJsonPrinter cjson_printer;
        size_t indent_spaces = 2;
        size_t max_characters = 80;

        template<typename O>
        size_t print(const E& value, O& output, PrintMode print_mode=PrintMode::Auto, size_t initial_spaces=0){
            switch(print_mode){
            case PrintMode::Auto:
                if(single_line_size(value, max_characters) <= max_characters)
                    return print_single_line(value, output);
                else
                    return print_multi_line(value, output, initial_spaces, false);
            case PrintMode::SingleLine:
                return print_single_line(value, output);
            case PrintMode::MultiLine:
                return print_multi_line(value, output, initial_spaces, false);
            case PrintMode::MultiLineAll:
                return print_multi_line(value, output, initial_spaces, true);
            case PrintMode::Compact:
                return serialize(value, output);
            default:
                return 0;
            }
        }

        /* ---- customize printing ---- */

        inline size_t single_line_size(const E& value, size_t max_characters){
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
        };

        template<typename O> inline size_t print_single_line(const E& value, O& output){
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
        };

        template<typename O> inline size_t print_multi_line(const E& value, O& output, size_t spaces, bool all){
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
        };

        template<typename O> inline size_t serialize(const E& value, O& output){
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
        };

        /* ------------------------------ */

        template<typename T, typename O>
        size_t serialize_inherits(const T& names, O& output, bool for_definition=false){
            size_t total_size = 0;
            bool first = true;
            for(const auto& inh : names){
                if(first)
                    first = false;
                else
                    total_size += output.write(':');
                total_size += output.write(inh);
            }
            if(!first && for_definition)
                total_size += output.write(':');
            return total_size;
        }

        template<typename T>
        size_t inherits_size(const T& names, bool for_definition=false){
            size_t total_size = 0;
            bool first = true;
            for(const auto& inh : names){
                if(first)
                    first = false;
                else
                    total_size += 1;
                total_size += inh.size();
            }
            if(!first && for_definition)
                total_size += 1;
            return total_size;
        }

        template<typename T, typename O>
        size_t serialize_index(const T& index, O& output){
            if(index.size() > 0){
                size_t total_size = output.write('?');
                bool first = true;
                for(const auto& i : index){
                    if(first)
                        first = false;
                    else
                        total_size += output.write(' ');
                    total_size += output.write(i);
                }
                return total_size;
            } else {
                return 0;
            }
        }

        template<typename T>
        size_t index_size(const T& index){
            if(index.size() > 0){
                size_t total_size = 1;
                bool first = true;
                for(const auto& i : index){
                    if(first)
                        first = false;
                    else
                        total_size += 1;
                    total_size += i.size();
                }
                return total_size;
            } else {
                return 0;
            }
        }

        template<typename T, typename O>
        size_t serialize_id(const T& id, O& output){
            if(id.size() > 0){
                return output.write(id) + output.write('|');
            } else {
                return 0;
            }
        }

        template<typename T>
        size_t id_size(const T& id){
            if(id.size() > 0){
                return id.size() + 1;
            } else {
                return 0;
            }
        }

        template<typename O>
        size_t serialize_placeholder(const CTBL_Placeholder& placeholder, O& output){
            size_t total_size = output.write('<');
            if(placeholder.reverse_input)
                total_size += output.write('~');
            if(placeholder.exclude)
                total_size += output.write('!');
            if(placeholder.enable_range_from){
                if(placeholder.range_from == 0)
                    total_size += output.write('?');
                else
                    total_size += output.write(std::to_string(placeholder.range_from));
            }
            if(placeholder.enable_range_to){
                if(placeholder.range_to == 0)
                    total_size += output.write(":?");
                else
                    total_size += output.write(':') + output.write(std::to_string(placeholder.range_to));
            }
            if(placeholder.reverse_output)
                total_size += output.write("~");
            total_size += output.write(">");
            return total_size;
        }

        size_t placeholder_size(const CTBL_Placeholder& placeholder){
            size_t total_size = 1;
            if(placeholder.reverse_input)
                total_size += 1;
            if(placeholder.exclude)
                total_size += 1;
            if(placeholder.enable_range_from){
                if(placeholder.range_from == 0)
                    total_size += 1;
                else
                    total_size += std::to_string(placeholder.range_from).size();
            }
            if(placeholder.enable_range_to){
                if(placeholder.range_to == 0)
                    total_size += 2;
                else
                    total_size += 1 + std::to_string(placeholder.range_to).size();
            }
            if(placeholder.reverse_output)
                total_size += 1;
            total_size += 1;
            return total_size;
        }

        /* CJSON values */
        size_t properties_size(const CJsonValue& properties){
            if(properties)
                return 1 + cjson_printer.single_line_size(properties, max_characters);
            return 0;
        }

        template<typename O>
        size_t print_properties(const CJsonValue& properties, O& output){
            if(properties)
                return output.write(' ') + cjson_printer.print(properties, output, PrintMode::SingleLine);
            return 0;
        }

        template<typename O>
        size_t serialize_properties(const CJsonValue& properties, O& output){
            if(properties)
                return cjson_printer.print(properties, output, PrintMode::Compact);
            return 0;
        }

        /* JSON value pointers */
        size_t properties_size(const std::unique_ptr<JsonValue>& properties){
            if(properties)
                return 1 + cjson_printer.json_printer.single_line_size(*properties, max_characters);
            return 0;
        }

        template<typename O>
        size_t print_properties(const std::unique_ptr<JsonValue>& properties, O& output){
            if(properties)
                return output.write(' ') + cjson_printer.json_printer.print(*properties, output, PrintMode::SingleLine);
            return 0;
        }

        template<typename O>
        size_t serialize_properties(const std::unique_ptr<JsonValue>& properties, O& output){
            if(properties)
                return cjson_printer.json_printer.print(*properties, output, PrintMode::Compact);
            return 0;
        }

        /* JSON values */
        size_t properties_size(const JsonValue& properties){
            if(properties.type == JsonValueType::Object && static_cast<const JsonObject&>(properties).properties.size() > 0)
                return 1 + cjson_printer.json_printer.single_line_size(properties, max_characters);
            return 0;
        }

        template<typename O>
        size_t print_properties(const JsonValue& properties, O& output){
            if(properties.type == JsonValueType::Object && static_cast<const JsonObject&>(properties).properties.size() > 0)
                return output.write(' ') + cjson_printer.json_printer.print(properties, output, PrintMode::SingleLine);
            return 0;
        }

        template<typename O>
        size_t serialize_properties(const JsonValue& properties, O& output){
            if(properties.type == JsonValueType::Object && static_cast<const JsonObject&>(properties).properties.size() > 0)
                return cjson_printer.json_printer.print(properties, output, PrintMode::Compact);
            return 0;
        }


        bool exceeded_max_characters(const E& value, size_t spaces){
            size_t max_characters = this->max_characters - spaces;
            if(single_line_size(value, max_characters) <= max_characters)
                return false;
            else
                return true;
        }

    };
}
#endif
