/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_JSON_PRINTER_HPP
#define CPPHJSON_SAMPLE_JSON_PRINTER_HPP

#include "sample_json_value.hpp"

namespace cpphjson{

    enum class PrintMode{
        Auto,           /* prints the element in a single line or multiple lines, based on its size */
        SingleLine,     /* prints the element, and all sub-elements in a single line */
        MultiLine,      /* prints the element in multiple lines; sub-elements may be printed in single lines or multiple lines depending on their size */
        MultiLineAll,   /* prints the element in multiple lines, all sub-elements will be printed in multiple lines recursively */
        Compact         /* prints the element and sub-elements as compactly as possible */
    };

    class JsonPrinter{
    public:
        using StringType = std::string;

        JsonPrinter(JsonMode json_mode=JsonMode::Compositional, size_t indent_spaces=2, size_t max_characters=80) : json_mode(json_mode), indent_spaces(indent_spaces), max_characters(max_characters) {}

        JsonMode json_mode = JsonMode::Compositional;
        size_t indent_spaces = 2;
        size_t max_characters = 80;

        bool strict_mode(){ return json_mode == JsonMode::Strict;}
        bool supports_extended(){ return json_mode == JsonMode::Extended || json_mode == JsonMode::Compositional;}

        template<typename O>
        size_t print(const JsonValue& value, O& output, PrintMode print_mode=PrintMode::Auto, size_t initial_spaces=0){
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
                    if(supports_extended()){
                        size_t total_size = output.write("${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write('}');
                        return total_size;
                    } else {
                        size_t total_size = output.write("\"${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write("}\"");
                        return total_size;
                    }
                };
                case JsonValueType::String:
                    return serialize_string(static_cast<const JsonString&>(value).value, output);
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const JsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(',');
                        total_size += serialize(*e, output);
                    }
                    total_size += output.write(']');
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = output.write('{');
                    bool first = true;
                    for(auto& p : static_cast<const JsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(',');

                        total_size += serialize_property_key(std::get<0>(p), output);
                        total_size += output.write(':');
                        total_size += serialize(*std::get<1>(p), output);
                    }
                    total_size += output.write('}');
                    return total_size;
                }
                default:
                    return 0;
            }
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
                    if(supports_extended()){
                        size_t total_size = output.write("${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write('}');
                        return total_size;
                    } else {
                        size_t total_size = output.write("\"${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write("}\"");
                        return total_size;
                    }
                }
                case JsonValueType::String:{
                    return serialize_string(static_cast<const JsonString&>(value).value, output);
                }
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const JsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(", ");
                        total_size += print_single_line(*e, output);
                    }
                    total_size += output.write(']');
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = output.write('{');
                    bool first = true;
                    for(auto& p : static_cast<const JsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += output.write(", ");

                        total_size += serialize_property_key(std::get<0>(p), output);
                        total_size += output.write(": ");
                        total_size += print_single_line(*std::get<1>(p), output);
                    }
                    total_size += output.write('}');
                    return total_size;
                }
                default:
                    return 0;
            }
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
                    if(supports_extended()){
                        size_t total_size = output.write("${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write('}');
                        return total_size;
                    } else {
                        size_t total_size = output.write("\"${");
                        total_size += output.write(static_cast<const JsonExtension&>(value).value);
                        total_size += output.write("}\"");
                        return total_size;
                    }
                }
                case JsonValueType::String:
                    return serialize_string(static_cast<const JsonString&>(value).value, output);
                case JsonValueType::List:{
                    size_t total_size = output.write('[');
                    bool first = true;
                    for(auto& e : static_cast<const JsonList&>(value).values){
                        if(first){
                            total_size += output.write('\n');
                            first = false;
                        } else
                            total_size += output.write(",\n");
                        for(size_t i=0; i<spaces + indent_spaces; i++)
                            total_size += output.write(' ');
                        if(all || exceeded_max_characters(*e, spaces + indent_spaces)){
                            total_size += print_multi_line(*e, output, spaces + indent_spaces, all);
                        } else {
                            total_size += print_single_line(*e, output);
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
                    for(auto& p : static_cast<const JsonObject&>(value).properties){
                        if(first){
                            total_size += output.write('\n');
                            first = false;
                        } else
                            total_size += output.write(",\n");
                        for(size_t i=0; i<spaces + indent_spaces; i++)
                            total_size += output.write(' ');
                        total_size += serialize_property_key(std::get<0>(p), output);
                        if(all || exceeded_max_characters(*std::get<1>(p), spaces + indent_spaces)){
                            total_size += output.write(":");
                            total_size += print_multi_line(*std::get<1>(p), output, spaces + indent_spaces, all);
                        } else {
                            total_size += output.write(": ");
                            total_size += print_single_line(*std::get<1>(p), output);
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
                    return static_cast<const JsonExtension&>(value).value.size() + (supports_extended() ? 3 : 5);
                case JsonValueType::String:
                    return string_size(static_cast<const JsonString&>(value).value);
                case JsonValueType::List:{
                    size_t total_size = 2;
                    bool first = true;
                    for(auto& e : static_cast<const JsonList&>(value).values){
                        if(first)
                            first = false;
                        else
                            total_size += 2;
                        total_size += single_line_size(*e, max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    return total_size;
                }
                case JsonValueType::Object:{
                    size_t total_size = 2;
                    bool first = true;
                    for(auto& p : static_cast<const JsonObject&>(value).properties){
                        if(first)
                            first = false;
                        else
                            total_size += 2;
                        total_size += property_key_size(std::get<0>(p));
                        total_size += 2;
                        total_size += single_line_size(*std::get<1>(p), max_characters);
                        if(total_size > max_characters)
                            return total_size;
                    }
                    return total_size;
                }
                default:
                    return 0;
            }
        }

        bool find_character_in_string(const StringType& s, char c){
            return s.find(c) != StringType::npos;
        }

        template<typename O>
        size_t serialize_string(const StringType& s, O& output){
            size_t total_size = 0;
            if(!find_character_in_string(s, '"')){
                total_size += output.write('\"');
                total_size += output.write(s);
                total_size += output.write('\"');
            } else if(!strict_mode() && !find_character_in_string(s, '\'')){
                total_size += output.write('\'');
                total_size += output.write(s);
                total_size += output.write('\'');
            } else {
                total_size += output.write('\"');
                for(auto c : s){
                    if(c == '\"')
                        total_size += output.write("\\\"");
                    else
                        total_size += output.write(c);
                }
                total_size += output.write('\"');
            }
            return total_size;
        }

        size_t string_size(const StringType& s){

            if(!find_character_in_string(s, '"')){
                return s.size() + 2;
            } else if(!strict_mode() && !find_character_in_string(s, '\'')){
                return s.size() + 2;
            } else {
                size_t total_size = 2;
                for(auto c : s){
                    if(c == '\"')
                        total_size += 2;
                    else
                        total_size += 1;
                }
                return total_size;
            }
        }

        template<typename O>
        size_t serialize_property_key(const StringType& s, O& output){
            size_t total_size = 0;
            if(strict_mode()){
                if(!find_character_in_string(s, '"')){
                    total_size += output.write('\"');
                    total_size += output.write(s);
                    total_size += output.write('\"');
                } else {
                    total_size += output.write('\"');
                    for(auto c : s){
                        if(c == '\"')
                            total_size += output.write("\\\"");
                        else
                            total_size += output.write(c);
                    }
                    total_size += output.write('\"');
                }
            } else {
                bool is_id = true;
                bool first_char = true;
                for(auto c : s){
                    switch(c){
                    case '0': case '1': case '2': case '3': case '4': case '5': case '7': case '8': case '9':
                        if(first_char)
                            is_id = false;
                        break;
                    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g': case 'h': case 'i': case 'j':
                    case 'k': case 'l': case 'm': case 'n': case 'o': case 'p': case 'q': case 'r': case 's': case 't':
                    case 'u': case 'v': case 'w': case 'x': case 'y': case 'z':
                    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': case 'H': case 'I': case 'J':
                    case 'K': case 'L': case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R': case 'S': case 'T':
                    case 'U': case 'V': case 'W': case 'X': case 'Y': case 'Z':
                    case '_':
                        break;
                    default:
                        is_id = false;
                        break;
                    }
                    if(!is_id)
                        break;
                }
                if(is_id){
                    total_size += output.write(s);
                } else {
                    if(!find_character_in_string(s, '"')){
                        total_size += output.write('\"');
                        total_size += output.write(s);
                        total_size += output.write('\"');
                    } else if(!find_character_in_string(s, '\'')){
                        total_size += output.write('\'');
                        total_size += output.write(s);
                        total_size += output.write('\'');
                    } else {
                        total_size += output.write('\"');
                        for(auto c : s){
                            if(c == '\"')
                                total_size += output.write("\\\"");
                            else
                                total_size += output.write(c);
                        }
                        total_size += output.write('\"');
                    }
                }
            }
            return total_size;
        }

        size_t property_key_size(const StringType& s){
            if(strict_mode()){
                if(!find_character_in_string(s, '"')){
                    return s.size() + 2;
                } else {
                    size_t total_size = 2;
                    for(auto c : s){
                        if(c == '\"')
                            total_size += 2;
                        else
                            total_size += 1;
                    }
                    return total_size;
                }
            } else {
                bool is_id = true;
                bool first_char = true;
                for(auto c : s){
                    switch(c){
                    case '0': case '1': case '2': case '3': case '4': case '5': case '7': case '8': case '9':
                        if(first_char)
                            is_id = false;
                        break;
                    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g': case 'h': case 'i': case 'j':
                    case 'k': case 'l': case 'm': case 'n': case 'o': case 'p': case 'q': case 'r': case 's': case 't':
                    case 'u': case 'v': case 'w': case 'x': case 'y': case 'z':
                    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': case 'H': case 'I': case 'J':
                    case 'K': case 'L': case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R': case 'S': case 'T':
                    case 'U': case 'V': case 'W': case 'X': case 'Y': case 'Z':
                    case '_':
                        break;
                    default:
                        is_id = false;
                        break;
                    }
                    if(!is_id)
                        break;
                }
                if(is_id){
                    return s.size();
                } else {
                    if(!find_character_in_string(s, '"')){
                        return s.size() + 2;
                    } else if(!find_character_in_string(s, '\'')){
                        return s.size() + 2;
                    } else {
                        size_t total_size = 2;
                        for(auto c : s){
                            if(c == '\"')
                                total_size += 2;
                            else
                                total_size += 1;
                        }
                        return total_size;
                    }
                }
            }
        }

        bool exceeded_max_characters(const JsonValue& value, size_t spaces){
            size_t max_characters = this->max_characters - spaces;
            if(single_line_size(value, max_characters) <= max_characters)
                return false;
            else
                return true;
        }
    };
}
#endif
