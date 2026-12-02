/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#include <iostream>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include <unordered_map>
#include <exception>
#include "cpphjson.hpp"
#include "common.hpp"
#include "chjson_debug.h"
#include "sample_json_value.hpp"
#include "sample_json_printer.hpp"
#include "sample_json_parser.hpp"
#include "sample_cjson_value.hpp"
#include "sample_cjson_printer.hpp"
#include "sample_cjson_parser.hpp"

#include <windows.h>

using namespace cpphjson;

void JsonParser_Test(){
    StdoutStream sout;
    ArrayInputStream input(
        "{name:'window', text:'Window name', size:{x:800,y:600}, position:{x:50, y:50}, transparent:false, background:{enable:true, color: 0xfefefe}, events:[${5}, ${10}]}"
    );
    JsonSingleValueParser jparser;
    auto val = jparser.parse(input);
    JsonPrinter(JsonMode::Strict).print(*val, sout, PrintMode::Compact);
    printf("\n\n");
    JsonPrinter(JsonMode::Relaxed).print(*val, sout, PrintMode::Compact);
    printf("\n\n");
    JsonPrinter(JsonMode::Compositional).print(*val, sout, PrintMode::SingleLine);
    printf("\n\n");
    JsonPrinter pp;
    pp.max_characters = 10;
    pp.print(*val, sout);
    printf("\n\n");
    pp.max_characters = 20;
    pp.print(*val, sout);
    printf("\n\n");
    pp.max_characters = 50;
    pp.print(*val, sout);
    printf("\n\n");
}

void CJsonParser_Test(){
    StdoutStream sout;
    ArrayInputStream input(
        "{name:'window', text:&'Window name', size:~{x:800,y:!}, position:{x:~^50, y:50}, transparent:false, background:@{enable:true, color: 0xfefefe}, events:[${5}, ~${10}]}"
    );
    CJsonSingleValueParser jparser;
    auto val = jparser.parse(input);
    CJsonPrinter().print(val, sout, PrintMode::Compact);
    printf("\n\n");
    CJsonPrinter().print(val, sout, PrintMode::SingleLine);
    printf("\n\n");
    CJsonPrinter pp;
    pp.max_characters = 10;
    pp.print(val, sout);
    printf("\n\n");
    pp.max_characters = 20;
    pp.print(val, sout);
    printf("\n\n");
    pp.max_characters = 50;
    pp.print(val, sout);
    printf("\n\n");
}

bool are_values_equal(const CJsonValue& LHS, const CJsonValue& RHS){
    if(bool(LHS.value) != bool(RHS.value))
        return false;
    if(LHS.combine_symbols != RHS.combine_symbols)
        return false;
    if(!LHS.value)
        return true;
    auto value_LHS = LHS.value.get();
    auto value_RHS = RHS.value.get();

    switch(value_LHS->type){
    case JsonValueType::Null:
        return false;
    case JsonValueType::Boolean:
        if(static_cast<JsonBoolean*>(value_LHS)->value != static_cast<JsonBoolean*>(value_RHS)->value)
            return false;
        break;
    case JsonValueType::String:
        if(static_cast<JsonString*>(value_LHS)->value != static_cast<JsonString*>(value_RHS)->value)
            return false;
        break;
    case JsonValueType::Extension:
        if(static_cast<JsonExtension*>(value_LHS)->value != static_cast<JsonExtension*>(value_RHS)->value)
            return false;
        break;
    case JsonValueType::Number:
        if(static_cast<JsonNumber*>(value_LHS)->value != static_cast<JsonNumber*>(value_RHS)->value)
            return false;
        if(static_cast<JsonNumber*>(value_LHS)->number_flags != static_cast<JsonNumber*>(value_RHS)->number_flags)
            return false;
        break;
    case JsonValueType::List:{
        auto list_LHS = static_cast<CJsonList*>(value_LHS);
        auto list_RHS = static_cast<CJsonList*>(value_RHS);
        if(list_LHS->values.size() != list_RHS->values.size())
            return false;
        auto lit = list_LHS->values.begin();
        auto rit = list_RHS->values.begin();
        while(lit!=list_LHS->values.end()){
            if(!are_values_equal(*lit, *rit))
                return false;
            lit++;
            rit++;
        }
    } break;
    case JsonValueType::Object:{
        auto object_LHS = static_cast<CJsonObject*>(value_LHS);
        auto object_RHS = static_cast<CJsonObject*>(value_RHS);
        if(object_LHS->properties.size() != object_RHS->properties.size())
            return false;
        for(auto lit = object_LHS->properties.begin(); lit!=object_LHS->properties.end(); ++lit){
            auto rit = object_RHS->properties.find(lit->first);
            if(rit==object_RHS->properties.end())
                return false;
            if(!are_values_equal(lit->second, rit->second))
                return false;
        }
    } break;
    default:
        break;
    }
    return true;
}

void CJson_Combiner_Test(const std::string& lhs_input, const std::string& rhs_input, const std::string& baseline_input){
    StdoutStream sout;
    CJsonSingleValueParser jparser;

    ArrayInputStream input_LHS(lhs_input.c_str());
    auto LHS = jparser.parse(input_LHS);
    //LHS.print();
    //printf("\n");

    ArrayInputStream input_RHS(rhs_input.c_str());
    auto RHS = jparser.parse(input_RHS);
    //RHS.print();
    //printf("\n");

    ArrayInputStream input_baseline(baseline_input.c_str());
    auto baseline = jparser.parse(input_baseline);

    //struct CCombinerConverter : public CombinerConverter<CJsonParsingProcessor, std::vector<std::pair<CJsonValue*, CPPHJSON_CJSON_CombineSymbols>>, std::unordered_map<std::string, std::pair<CJsonValue*, CPPHJSON_CJSON_CombineSymbols>>>{
    //};

    CJsonCombiner combiner;
    auto res = combiner.combine(LHS, RHS);

    //LHS.print();
    //printf("\n");
    //RHS.print();
    //printf("\n");
    if(!are_values_equal(baseline, res)){
        printf("%s\n", baseline_input.c_str());
        CJsonPrinter().print(res, sout);
        printf("\n\n");
    }

}

void list_insert_cases(){
    CJson_Combiner_Test("[[1, 2]]", "[^[!, 4, 5]]", "[[1, 4, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[^[3, !, 5]]", "[[1, 2, 3, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[^[3, 4, !]]", "[[1, 2, 3, 4]]");
    CJson_Combiner_Test("[[1, 2]]", "[~^[!, 4, 5]]", "[[4, 5, 1, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~^[3, !, 5]]", "[[3, 5, 1, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~^[3, 4, !]]", "[[3, 4, 2]]");
    CJson_Combiner_Test("[[1, !]]", "[^[!, 4, 5]]", "[[5]]");
    CJson_Combiner_Test("[[!, 2]]", "[~^[3, 4, !]]", "[[3]]");

    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, 7, 8]]", "[[1, 2, 3, 4, 5, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[~5, 6, 7, 8]]", "[[5, 2, 3, 4, 1, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, ~6, 7, 8]]", "[[1, 6, 3, 4, 5, 2, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, ~7, 8]]", "[[1, 2, 7, 4, 5, 6, 3, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, 7, ~8]]", "[[1, 2, 3, 8, 5, 6, 7, 4]]");

    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[!, 6, 7, 8]]", "[[1, 2, 3, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, !, 7, 8]]", "[[1, 2, 3, 4, 5, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, !, 8]]", "[[1, 2, 3, 4, 5, 6, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, 7, !]]", "[[1, 2, 3, 4, 5, 6, 7]]");

    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[~^[!, 6, 7, 8]]", "[[6, 7, 8, 1, 2, 3, 4]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[~^[5, !, 7, 8]]", "[[5, 7, 8, 1, 2, 3, 4]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[~^[5, 6, !, 8]]", "[[5, 6, 8, 1, 2, 3, 4]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[~^[5, 6, 7, !]]", "[[5, 6, 7, 2, 3, 4]]");

    CJson_Combiner_Test("[[!, 2, 3, 4]]", "[^[5, 6, 7, 8]]", "[[2, 3, 4, 5, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, !, 3, 4]]", "[^[5, 6, 7, 8]]", "[[1, 3, 4, 5, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, !, 4]]", "[^[5, 6, 7, 8]]", "[[1, 2, 4, 5, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, !]]", "[^[5, 6, 7, 8]]", "[[1, 2, 3, 6, 7, 8]]");

    CJson_Combiner_Test("[[!, 2, 3, 4]]", "[~^[5, 6, 7, 8]]", "[[5, 6, 7, 2, 3, 4]]");
    CJson_Combiner_Test("[[1, !, 3, 4]]", "[~^[5, 6, 7, 8]]", "[[5, 6, 7, 8, 1, 3, 4]]");
    CJson_Combiner_Test("[[1, 2, !, 4]]", "[~^[5, 6, 7, 8]]", "[[5, 6, 7, 8, 1, 2, 4]]");
    CJson_Combiner_Test("[[1, 2, 3, !]]", "[~^[5, 6, 7, 8]]", "[[5, 6, 7, 8, 1, 2, 3]]");

    CJson_Combiner_Test("[[!, 2, 3, 4]]", "[^[~5, 6, 7, 8]]", "[[5, 2, 3, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, !, 3, 4]]", "[^[5, ~6, 7, 8]]", "[[1, 6, 3, 4, 5, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, !, 4]]", "[^[5, 6, ~7, 8]]", "[[1, 2, 7, 4, 5, 6, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, !]]", "[^[5, 6, 7, ~8]]", "[[1, 2, 3, 8, 5, 6, 7]]");

    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[~, 6, 7, 8]]", "[[1, 2, 3, 4, 1, 6, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, ~, 7, 8]]", "[[1, 2, 3, 4, 5, 2, 7, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, ~, 8]]", "[[1, 2, 3, 4, 5, 6, 3, 8]]");
    CJson_Combiner_Test("[[1, 2, 3, 4]]", "[^[5, 6, 7, ~]]", "[[1, 2, 3, 4, 5, 6, 7, 4]]");

}

void list_override_cases(){
    CJson_Combiner_Test("[[1, 2]]", "[[3, 4, 5]]", "[[3, 4, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[@[3, 4, 5]]", "[[3, 4, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[@[~, 4, 5]]", "[[1, 4, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[@[3, ~, 5]]", "[[3, 2, 5]]");
    CJson_Combiner_Test("[[1, 2]]", "[@[3, 4, ~]]", "[[3, 4]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[~, 4, 5]]", "[[1, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[3, ~, 5]]", "[[1, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[3, 4, ~]]", "[[1, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[~3, 4, 5]]", "[[3, 2]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[3, ~4, 5]]", "[[1, 4]]");
    CJson_Combiner_Test("[[1, 2]]", "[~@[3, 4, ~5]]", "[[1, 2]]");
}

void object_merge_cases(){
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:5, p4:6}]", "[{\"p4\": 6, \"p2\": 5, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:~4, p2:5, p4:6}]", "[{\"p4\": 6, \"p2\": 5, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:~5, p4:6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:5, p4:~6}]", "[{\"p4\": 6, \"p2\": 5, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:!, p2:5, p4:6}]", "[{\"p4\": 6, \"p3\": 3, \"p2\": 5}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:!, p4:6}]", "[{\"p4\": 6, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:5, p4:!}]", "[{\"p2\": 5, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:4, p2:5, p4:6}]", "[{\"p3\": 3, \"p2\": 2, \"p4\": 6, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:!, p2:5, p4:6}]", "[{\"p3\": 3, \"p4\": 6, \"p2\": 2}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:4, p2:!, p4:6}]", "[{\"p3\": 3, \"p4\": 6, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:4, p2:5, p4:!}]", "[{\"p3\": 3, \"p1\": 1, \"p2\": 2}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:~, p2:5, p4:6}]", "[{\"p4\": 6, \"p1\": 1, \"p2\": 5, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:~, p4:6}]", "[{\"p4\": 6, \"p1\": 4, \"p2\": 2, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:5, p4:~}]", "[{\"p1\": 4, \"p2\": 5, \"p3\": 3}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:~, p2:5, p4:6}]", "[{\"p4\": 6, \"p1\": 1, \"p2\": 5, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:~, p4:6}]", "[{\"p4\": 6, \"p1\": 4, \"p2\": 2, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[{p1:4, p2:5, p4:~}]", "[{\"p1\": 4, \"p2\": 5, \"p3\": 3}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:~, p2:5, p4:6}]", "[{\"p3\": 3, \"p1\": 1, \"p2\": 2, \"p4\": 6}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:4, p2:~, p4:6}]", "[{\"p3\": 3, \"p1\": 1, \"p2\": 2, \"p4\": 6}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~{p1:4, p2:5, p4:~}]", "[{\"p3\": 3, \"p2\": 2, \"p1\": 1}]");

}

void object_override_cases(){
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:4, p2:5, p4:6}]", "[{\"p2\": 5, \"p4\": 6, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:~4, p2:5, p4:6}]", "[{\"p2\": 5, \"p4\": 6, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:4, p2:~5, p4:6}]", "[{\"p2\": 2, \"p4\": 6, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:4, p2:5, p4:~6}]", "[{\"p1\": 4, \"p2\": 5}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~@{p1:~4, p2:5, p4:6}]", "[{\"p2\": 2, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~@{p1:4, p2:~5, p4:6}]", "[{\"p2\": 5, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~@{p1:4, p2:5, p4:~6}]", "[{\"p2\": 2, \"p1\": 1, \"p3\": 3, \"p4\": 6}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:!, p2:5, p4:6}]", "[{\"p2\": 5, \"p4\": 6}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:4, p2:!, p4:6}]", "[{\"p1\": 4, \"p4\": 6}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[@{p1:4, p2:5, p4:!}]", "[{\"p2\": 5, \"p1\": 4}]");
}

void object_insert_cases(){
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:5, p4:6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:~4, p2:5, p4:6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:~5, p4:6}]", "[{\"p4\": 6, \"p2\": 5, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:5, p4:~6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 1}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:~, p2:5, p4:6}]", "[{\"p4\": 6, \"p1\": 1, \"p2\": 2, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:~, p4:6}]", "[{\"p4\": 6, \"p1\": 1, \"p2\": 2, \"p3\": 3}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:5, p4:~}]", "[{\"p2\": 2, \"p3\": 3, \"p1\": 1}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:!, p2:5, p4:6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:!, p4:6}]", "[{\"p4\": 6, \"p2\": 2, \"p3\": 3, \"p1\": 1}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[^{p1:4, p2:5, p4:!}]", "[{\"p2\": 2, \"p3\": 3, \"p1\": 1}]");

    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~^{p1:!, p2:5, p4:6}]", "[{\"p3\": 3, \"p4\": 6, \"p2\": 5}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~^{p1:4, p2:!, p4:6}]", "[{\"p3\": 3, \"p4\": 6, \"p1\": 4}]");
    CJson_Combiner_Test("[{p1:1, p2:2, p3:3}]", "[~^{p1:4, p2:5, p4:!}]", "[{\"p3\": 3, \"p1\": 4, \"p2\": 5}]");
}

void complicated_cases(){
    CJson_Combiner_Test(
        "{"
            "id: 'myid',"
            "events: [${e-1}, ${e-2}, ${e-3}],"
            "tags: ['tag-1', 'tag-2'],"
            "props: {p1: 1, p2: 2, p3: 3},"
        "}",
        "{"
            "events: ^[!, ${e-4}, @${e-5}],"
            "tags: ^[~, 'tag-4'],"
            "props: {p1: !, p2: ~, p3: 6},"
        "}",
        "{"
            "'tags': ['tag-1', 'tag-2', 'tag-1', 'tag-4'],"
            "'props': {'p3': 6, 'p2': 2},"
            "'events': [${e-1}, ${e-2}, ${e-4}, ${e-5}],"
            "'id': 'myid'"
        "}"
    );
}

void json_all_tests(){
    list_insert_cases();
    list_override_cases();
    object_merge_cases();
    object_override_cases();
    object_insert_cases();
    complicated_cases();
}

void json_time_all_tests(){
    LARGE_INTEGER frequency;
    if (::QueryPerformanceFrequency(&frequency) == FALSE)
        throw "foo";

    LARGE_INTEGER start;
    if (::QueryPerformanceCounter(&start) == FALSE)
        throw "foo";
    for(int i=0; i<1000; i++){
        json_all_tests();
    }


    LARGE_INTEGER end;
    if (::QueryPerformanceCounter(&end) == FALSE)
        throw "foo";

    double interval = static_cast<double>(end.QuadPart - start.QuadPart) / frequency.QuadPart;
    printf("Done in %f sec\n", interval);
}
