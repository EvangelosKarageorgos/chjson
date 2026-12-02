/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_JSON_VALUE_HPP
#define CPPHJSON_SAMPLE_JSON_VALUE_HPP

namespace cpphjson{
    /*
        A basic JSON parser implementation
    */

    enum class JsonMode{
        Strict,
        Relaxed,
        Extended,
        Compositional
    };

    enum class JsonValueType{
        Number,
        Null,
        Boolean,
        String,
        List,
        Object,
        Extension
    };

    class JsonValue{
    public:
        JsonValueType type;
        virtual ~JsonValue(){}
        virtual std::unique_ptr<JsonValue> clone(){return {};}
    };

    class JsonNumber : public JsonValue{
    public:
        JsonNumber() {type = JsonValueType::Number;}
        JsonNumber(const JsonNumber& src) : value(src.value), number_flags(src.number_flags) {type = JsonValueType::Number;}
        JsonNumber(JsonNumber&& src) : value(std::move(src.value)), number_flags(src.number_flags) {type = JsonValueType::Number;}
        JsonNumber& operator=(const JsonNumber& src) {if(&src==this) return *this; value = src.value; number_flags = src.number_flags; return *this;}
        JsonNumber& operator=(JsonNumber&& src) {if(&src==this) return *this; value = std::move(src.value); number_flags = src.number_flags; return *this;}
        JsonNumber(const std::string& value, int number_flags) : JsonNumber() {this->value = std::move(value); this->number_flags = number_flags;}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonNumber(*this));}

        std::string value;
        int number_flags;
    };

    class JsonNull : public JsonValue{
    public:
        JsonNull() {type = JsonValueType::Null;}
        JsonNull(const JsonNull& src) {type = JsonValueType::Null;}
        std::unique_ptr<JsonValue> clone() {return std::unique_ptr<JsonValue>(new JsonNull(*this));}
    };

    class JsonBoolean : public JsonValue{
    public:
        JsonBoolean() : JsonValue(){type = JsonValueType::Boolean;}
        JsonBoolean(const JsonBoolean& src) : value(src.value) {type = JsonValueType::Boolean;}
        JsonBoolean(bool value) : JsonBoolean() {this->value = value;}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonBoolean(*this));}

        bool value;
    };

    class JsonString : public JsonValue{
    public:
        JsonString() {type = JsonValueType::String;}
        JsonString(const JsonString& src) : value(src.value) {type = JsonValueType::String;}
        JsonString(JsonString&& src) : value(std::move(src.value)) {type = JsonValueType::String;}
        JsonString& operator=(const JsonString& src) {if(&src==this) return *this; value = src.value; return *this;}
        JsonString& operator=(JsonString&& src) {if(&src==this) return *this; value = std::move(src.value); return *this;}
        JsonString(const std::string& value) : JsonString() {this->value = value;}
        JsonString(std::string&& value) : JsonString() {this->value = std::move(value);}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonString(*this));}

        std::string value;
    };

    class JsonExtension : public JsonValue{
    public:
        JsonExtension() : JsonValue(){type = JsonValueType::Extension;}
        JsonExtension(const JsonExtension& src) : value(src.value) {type = JsonValueType::Extension;}
        JsonExtension(JsonExtension&& src) : value(std::move(src.value)) {type = JsonValueType::Extension;}
        JsonExtension& operator=(const JsonExtension& src) {if(&src==this) return *this; value = src.value; return *this;}
        JsonExtension& operator=(JsonExtension&& src) {if(&src==this) return *this; value = std::move(src.value); return *this;}
        JsonExtension(const std::string& value) : JsonExtension() {this->value = value;}
        JsonExtension(std::string&& value) : JsonExtension() {this->value = std::move(value);}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonExtension(*this));}

        std::string value;
    };

    class JsonList : public JsonValue{
    public:
        JsonList() {type = JsonValueType::List;}
        JsonList(const JsonList& src) {type = JsonValueType::List; for(auto& v : src.values) values.push_back(v->clone());}
        JsonList(JsonList&& src) : values(std::move(src.values)) {type = JsonValueType::List;}
        JsonList& operator=(const JsonList& src) {if(&src==this) return *this; for(auto& v : src.values) values.push_back(v->clone()); return *this;}
        JsonList& operator=(JsonList&& src) {if(&src==this) return *this; values = std::move(src.values); return *this;}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonList(*this));}

        std::vector<std::unique_ptr<JsonValue>> values;
    };

    class JsonObject : public JsonValue{
    public:
        JsonObject() {type = JsonValueType::Object;}
        JsonObject(const JsonObject& src) {type = JsonValueType::Object; for(auto& p : src.properties) properties.emplace(p.first, p.second->clone());}
        JsonObject(JsonObject&& src) : properties(std::move(src.properties)) {type = JsonValueType::Object;}
        JsonObject& operator=(const JsonObject& src) {if(&src==this) return *this; for(auto& p : src.properties) properties.emplace(p.first, p.second->clone()); return *this;}
        JsonObject& operator=(JsonObject&& src) {if(&src==this) return *this; properties = std::move(src.properties); return *this;}
        std::unique_ptr<JsonValue> clone(){return std::unique_ptr<JsonValue>(new JsonObject(*this));}

        std::unordered_map<std::string, std::unique_ptr<JsonValue>> properties;
    };

}
#endif
