/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CJSON_VALUE_HPP
#define CPPHJSON_SAMPLE_CJSON_VALUE_HPP
#include "sample_json_value.hpp"

namespace cpphjson{
    /*
        A basic CJSON parser implementation
    */


    enum class CJsonCombineSymbols{
        None=0,             /* no symbol */
        Reverse=1,          /* a stand-alone ~ symbol */
        Delete=2,           /* a stand-alone ! symbol */
        Default=3,          /* no symbol, just a JSON value */
        Override=4,         /* a @ symbol before a value */
        Merge=5,            /* a & symbol before a value */
        Insert=6,           /* a ^ symbol before a value */
        ReverseDefault=7,   /* a ~ symbol before a value */
        ReverseOverride=8,  /* ~@ symbols before a value */
        ReverseMerge=9,     /* ~& symbols before a value */
        ReverseInsert=10    /* ~^ symbols before a value */
    };

    class CJsonValue{
    public:
        CJsonValue() : combine_symbols(CJsonCombineSymbols::None) {}
        CJsonValue(std::unique_ptr<JsonValue>&& value) : value(std::move(value)) {this->combine_symbols = this->value ? CJsonCombineSymbols::Default : CJsonCombineSymbols::None;}
        CJsonValue(std::unique_ptr<JsonValue>&& value, CJsonCombineSymbols combine_symbols) : value(std::move(value)), combine_symbols(combine_symbols) {}
        CJsonValue(const CJsonValue& src) : value(src.value ? src.value->clone() : std::unique_ptr<JsonValue>()), combine_symbols(src.combine_symbols) {};
        CJsonValue(const CJsonValue& src, CJsonCombineSymbols combine_symbols) : value(src.value ? src.value->clone() : std::unique_ptr<JsonValue>()), combine_symbols(combine_symbols) {};
        CJsonValue(CJsonValue&& src) : value(std::move(src.value)), combine_symbols(src.combine_symbols) {src.combine_symbols = CJsonCombineSymbols::None;};
        CJsonValue(CJsonValue&& src, CJsonCombineSymbols combine_symbols) : value(std::move(src.value)), combine_symbols(combine_symbols) {src.combine_symbols = CJsonCombineSymbols::None;};
        CJsonValue& operator=(const CJsonValue& src){if(&src==this) return *this; value = src.value ? src.value->clone() : std::unique_ptr<JsonValue>(); combine_symbols = src.combine_symbols; return *this;};
        CJsonValue& operator=(CJsonValue&& src){ if(&src==this) return *this; value = src.value ? std::move(src.value) : std::unique_ptr<JsonValue>(); combine_symbols = src.combine_symbols; src.combine_symbols = CJsonCombineSymbols::None; return *this;};
        operator bool() const noexcept { return combine_symbols != CJsonCombineSymbols::None && combine_symbols != CJsonCombineSymbols::Reverse && combine_symbols != CJsonCombineSymbols::Delete && value;}
        inline std::unique_ptr<JsonValue> to_value() const {return CJsonValue::to_value(*this);};
        static inline std::unique_ptr<JsonValue> to_value(const CJsonValue& value);
        static inline std::unique_ptr<JsonValue> to_value(CJsonValue&& value);

        std::unique_ptr<JsonValue> value;
        CJsonCombineSymbols combine_symbols;
    };

    class CJsonList : public JsonValue{
    public:
        CJsonList() : JsonValue(){type = JsonValueType::List;}
        CJsonList(const CJsonList& src) {type = JsonValueType::List; for(auto& v : src.values) values.push_back(v);}
        CJsonList(CJsonList&& src) : values(std::move(src.values)) {type = JsonValueType::List;}
        CJsonList& operator=(const CJsonList& src) {if(&src==this) return *this; values.clear(); for(auto& v : src.values) values.push_back(v); return *this;}
        CJsonList& operator=(CJsonList&& src) {if(&src==this) return *this; values = std::move(src.values); return *this;}
        virtual std::unique_ptr<JsonValue> clone() {return std::unique_ptr<JsonValue>(new CJsonList(*this));}

        std::vector<CJsonValue> values;
    };

    class CJsonObject : public JsonValue{
    public:
        CJsonObject() : JsonValue(){type = JsonValueType::Object;}
        CJsonObject(const CJsonObject& src) {type = JsonValueType::Object; for(auto& p : src.properties) properties.emplace(p.first, p.second);}
        CJsonObject(CJsonObject&& src) : properties(std::move(src.properties)) {type = JsonValueType::Object;}
        CJsonObject& operator=(const CJsonObject& src) {if(&src==this) return *this; properties.clear(); for(auto& p : src.properties) properties.emplace(p.first, p.second); return *this;}
        CJsonObject& operator=(CJsonObject&& src) {if(&src==this) return *this; properties = std::move(src.properties); return *this;}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new CJsonObject(*this));}

        std::unordered_map<std::string, CJsonValue> properties;
    };

    inline std::unique_ptr<JsonValue> CJsonValue::to_value(const CJsonValue& value){
        if(value.combine_symbols == CJsonCombineSymbols::None || !value.value)
            return std::unique_ptr<JsonValue>();
        switch(value.value->type){
        case JsonValueType::List:{
            auto val = new JsonList();
            for(auto& c : static_cast<CJsonList*>(value.value.get())->values){
                val->values.push_back(CJsonValue::to_value(c));
            }
            return std::unique_ptr<JsonValue>(val);
        } break;
        case JsonValueType::Object:{
            auto val = new JsonObject();
            for(auto& c : static_cast<CJsonObject*>(value.value.get())->properties){
                val->properties.emplace(std::get<0>(c), CJsonValue::to_value(std::get<1>(c)));
            }
            return std::unique_ptr<JsonValue>(val);
        } break;
        default:
            return value.value->clone();
        }
    }

    inline std::unique_ptr<JsonValue> CJsonValue::to_value(CJsonValue&& value){
        if(value.combine_symbols == CJsonCombineSymbols::None || !value.value)
            return std::unique_ptr<JsonValue>();
        switch(value.value->type){
        case JsonValueType::List:{
            auto val = new JsonList();
            for(auto& c : static_cast<CJsonList*>(value.value.get())->values){
                val->values.push_back(CJsonValue::to_value(std::move(c)));
            }
            static_cast<CJsonList*>(value.value.get())->values.clear();
            return std::unique_ptr<JsonValue>(val);
        } break;
        case JsonValueType::Object:{
            auto val = new JsonObject();
            for(auto& c : static_cast<CJsonObject*>(value.value.get())->properties){
                val->properties.emplace(std::get<0>(c), CJsonValue::to_value(std::move(std::get<1>(c))));
            }
            static_cast<CJsonObject*>(value.value.get())->properties.clear();
            return std::unique_ptr<JsonValue>(val);
        } break;
        default:
            return std::move(value.value);
        }
    }

}
#endif
