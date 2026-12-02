/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CJSON_PRINTER_HPP
#define CPPHJSON_SAMPLE_CJSON_PRINTER_HPP

#include "sample_cjson_value.hpp"
#include "sample_json_printer.hpp"

namespace cpphjson{

    class CJsonPrinter{
    public:
        using CJSON_CombineSymbols_Type = CJsonCombineSymbols;
        CJsonPrinter(size_t indent_spaces=2, size_t max_characters=80) : json_printer(JsonMode::Compositional, indent_spaces, max_characters), indent_spaces(indent_spaces), max_characters(max_characters) {}
        JsonPrinter json_printer;
        size_t indent_spaces = 2;
        size_t max_characters = 80;

        template<typename O>
        size_t print(const CJsonValue& value, O& output, PrintMode print_mode=PrintMode::Auto, size_t initial_spaces=0){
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

        template<typename O>
        size_t serialize(const CJsonValue& value, O& output){
            if(value.combine_symbols == CJSON_CombineSymbols_Type::None)
                return 0;
            size_t total_size = print_combine_symbols(value.combine_symbols, output);
            if(value.value)
                total_size += serialize(*value.value, output);
            return total_size;
        }

        template<typename O>
        size_t serialize(const JsonValue& value, O& output){
            switch(value.type){
                case JsonValueType::Boolean:
                    if(static_cast<const JsonBoolean&>(value).value)
                        return output.write("true");
                    else
                        return output.write("false");
                case JsonValueType::Null:
                    return output.write("null");
                case JsonValueType::Number:
                    return output.write(static_cast<const JsonNumber&>(value).value);
                case JsonValueType::Extension:{
                    size_t total_size = output.write("${");
                    total_size += output.write(static_cast<const JsonExtension&>(value).value);
                    total_size += output.write('}');
                    return total_size;
                };
                case JsonValueType::String:
                    return json_printer.serialize_string(static_cast<const JsonString&>(value).value, output);
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const CJsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(',');
                        total_size += serialize(e, output);
                    }
                    total_size += output.write(']');
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = output.write('{');
                    bool first = true;
                    for(auto& p : static_cast<const CJsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(',');

                        total_size += json_printer.serialize_property_key(std::get<0>(p), output);
                        total_size += output.write(':');
                        total_size += serialize(std::get<1>(p), output);
                    }
                    total_size += output.write('}');
                    return total_size;
                }
                default:
                    return 0;
            }
        }

        template<typename O>
        size_t print_single_line(const CJsonValue& value, O& output){
            if(value.combine_symbols == CJSON_CombineSymbols_Type::None)
                return 0;
            size_t total_size = print_combine_symbols(value.combine_symbols, output);
            if(value.value)
                total_size += print_single_line(*value.value, output);
            return total_size;
        }

        template<typename O>
        size_t print_single_line(const JsonValue& value, O& output){
            switch(value.type){
                case JsonValueType::Boolean:
                    if(static_cast<const JsonBoolean&>(value).value)
                        return output.write("true");
                    else
                        return output.write("false");
                case JsonValueType::Null:
                    return output.write("null");
                case JsonValueType::Number:
                    return output.write(static_cast<const JsonNumber&>(value).value);
                case JsonValueType::Extension:{
                    size_t total_size = output.write("${");
                    total_size += output.write(static_cast<const JsonExtension&>(value).value);
                    total_size += output.write('}');
                    return total_size;
                }
                case JsonValueType::String:{
                    return json_printer.serialize_string(static_cast<const JsonString&>(value).value, output);
                }
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const CJsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(", ");
                        total_size += print_single_line(e, output);
                    }
                    total_size += output.write(']');
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = output.write('{');
                    bool first = true;
                    for(auto& p : static_cast<const CJsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(", ");

                        total_size += json_printer.serialize_property_key(std::get<0>(p), output);
                        total_size += output.write(": ");
                        total_size += print_single_line(std::get<1>(p), output);
                    }
                    total_size += output.write('}');
                    return total_size;
                }
                default:
                    return 0;
            }
        }

        template<typename O>
        size_t print_multi_line(const CJsonValue& value, O& output, size_t spaces, bool all=false){
            if(value.combine_symbols == CJSON_CombineSymbols_Type::None)
                return 0;
            size_t total_size = print_combine_symbols(value.combine_symbols, output);
            if(value.value)
                total_size += print_multi_line(*value.value, output, spaces, all);
            return total_size;
        }

        template<typename O>
        size_t print_multi_line(const JsonValue& value, O& output, size_t spaces, bool all=false){
            switch(value.type){
                case JsonValueType::Boolean:
                    if(static_cast<const JsonBoolean&>(value).value)
                        return output.write("true");
                    else
                        return output.write("false");
                    break;
                case JsonValueType::Null:
                    return output.write("null");
                case JsonValueType::Number:
                    return output.write(static_cast<const JsonNumber&>(value).value);
                case JsonValueType::Extension:{
                    size_t total_size = output.write("${");
                    total_size += output.write(static_cast<const JsonExtension&>(value).value);
                    total_size += output.write('}');
                    return total_size;
                }
                case JsonValueType::String:
                    return json_printer.serialize_string(static_cast<const JsonString&>(value).value, output);
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const CJsonList&>(value).values){
                        if(first){
                            total_size += output.write('\n');
                            first = false;
                        } else
                            total_size += output.write(",\n");
                        for(size_t i=0; i<spaces + indent_spaces; i++)
                            total_size += output.write(' ');
                        if(all || exceeded_max_characters(e, spaces + indent_spaces)){
                            total_size += print_multi_line(e, output, spaces + indent_spaces, all);
                        } else {
                            total_size += print_single_line(e, output);
                        }
                    }
                    total_size += output.write('\n');
                    for(size_t i=0; i<spaces; i++)
                        total_size += output.write(' ');
                    total_size += output.write(']');
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = output.write('{');
                    bool first = true;
                    for(auto& p : static_cast<const CJsonObject&>(value).properties){
                        if(first){
                            total_size += output.write('\n');
                            first = false;
                        } else
                            total_size += output.write(",\n");
                        for(size_t i=0; i<spaces + indent_spaces; i++)
                            total_size += output.write(' ');
                        total_size += json_printer.serialize_property_key(std::get<0>(p), output);
                        if(all || exceeded_max_characters(std::get<1>(p), spaces + indent_spaces)){
                            total_size += output.write(":");
                            total_size += print_multi_line(std::get<1>(p), output, spaces + indent_spaces, all);
                        } else {
                            total_size += output.write(": ");
                            total_size += print_single_line(std::get<1>(p), output);
                        }
                    }
                    total_size += output.write('\n');
                    for(size_t i=0; i<spaces; i++)
                        total_size += output.write(' ');
                    total_size += output.write('}');
                    return total_size;
                }
                default:
                    return 0;
            }
        }

        size_t single_line_size(const CJsonValue& value, size_t max_characters){
            if(value.combine_symbols == CJSON_CombineSymbols_Type::None)
                return 0;
            size_t total_size = combine_symbols_size(value.combine_symbols);
            if(value.value)
                total_size += single_line_size(*value.value, max_characters - total_size);
            return total_size;
        }

        size_t single_line_size(const JsonValue& value, size_t max_characters){
            switch(value.type){
                case JsonValueType::Boolean:
                    if(static_cast<const JsonBoolean&>(value).value)
                        return 4;
                    else
                        return 5;
                case JsonValueType::Null:
                    return 4;
                case JsonValueType::Number:
                    return static_cast<const JsonNumber&>(value).value.size();
                case JsonValueType::Extension:
                    return static_cast<const JsonExtension&>(value).value.size() + 3;
                case JsonValueType::String:
                    return json_printer.string_size(static_cast<const JsonString&>(value).value);
                case JsonValueType::List:{
                    size_t total_size = 2;
                    bool first = true;
                    for(auto& e : static_cast<const CJsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += 2;
                        total_size += single_line_size(e, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = 2;
                    bool first = true;
                    for(auto& p : static_cast<const CJsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += 2;
                        total_size += json_printer.property_key_size(std::get<0>(p));
                        total_size += 2;
                        total_size += single_line_size(std::get<1>(p), max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    return total_size;
                }
                default:
                    return 0;
            }
        }

        size_t combine_symbols_size(CJSON_CombineSymbols_Type combine_symbols){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::None:
            case CJSON_CombineSymbols_Type::Default:
                return 0;
            case CJSON_CombineSymbols_Type::ReverseOverride:
            case CJSON_CombineSymbols_Type::ReverseMerge:
            case CJSON_CombineSymbols_Type::ReverseInsert:
                return 2;
            default:
                return 1;
            }
        }

        template<typename O>
        size_t print_combine_symbols(CJSON_CombineSymbols_Type combine_symbols, O& output){
            switch(combine_symbols){
            case CJSON_CombineSymbols_Type::Override:
                return output.write('@');
            case CJSON_CombineSymbols_Type::Merge:
                return output.write('&');
            case CJSON_CombineSymbols_Type::Insert:
                return output.write('^');
            case CJSON_CombineSymbols_Type::Reverse:
                return output.write('~');
            case CJSON_CombineSymbols_Type::Delete:
                return output.write('!');
            case CJSON_CombineSymbols_Type::ReverseOverride:
                return output.write("~@");
            case CJSON_CombineSymbols_Type::ReverseMerge:
                return output.write("~&");
            case CJSON_CombineSymbols_Type::ReverseInsert:
                return output.write("~^");
            default:
                return 0;
            }
        }

        bool exceeded_max_characters(const CJsonValue& value, size_t spaces){
            size_t max_characters = this->max_characters - spaces;
            if(single_line_size(value, max_characters) <= max_characters)
                return false;
            else
                return true;
        }
    };
}
#endif
