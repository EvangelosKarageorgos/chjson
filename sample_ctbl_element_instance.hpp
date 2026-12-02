/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_HPP
#define CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_HPP

#include "sample_cjson_value.hpp"
#include "sample_cjson_parser.hpp"
#include "sample_ctbl_item.hpp"

#include <algorithm>

namespace cpphjson{
    template<typename ItemType>
    class CTBL_Attribute_Builder;

    template<typename ItemType>
    class CTBL_Element_Instance{
    public:
        typedef ItemType item_type;
        CTBL_Element_Instance() = default;
        CTBL_Element_Instance(const CTBL_Element_Instance& src) = delete;
        CTBL_Element_Instance(CTBL_Element_Instance&& src) = delete;
        std::weak_ptr<CTBL_Element_Instance> parent;
        std::string id;
        std::vector<std::shared_ptr<typename item_type::element_item_type>> sources;
        std::vector<std::shared_ptr<CTBL_Element_Instance>> children;

        bool operator==(const CTBL_Element_Instance& rhs) const noexcept {
            if(sources.size() != rhs.sources.size())
                return false;
            if(children.size() != rhs.children.size())
                return false;
            if(id != rhs.id)
                return false;
            for(size_t i=0; i<sources.size(); i++){
                if(sources[i].get() != rhs.sources[i].get())
                    return false;
            }
            for(size_t i=0; i<children.size(); i++){
                if(*children[i] != *rhs.children[i])
                    return false;
            }
            return true;
        }
        bool operator!=(const CTBL_Element_Instance& rhs) {return !(operator==(rhs));}

        template<typename Func>
        static void get_attributes(const CTBL_Element_Instance& instance, Func&& func){
            std::vector<std::string> index;
            CJsonCombiner cjson_combiner;
            std::unique_ptr<JsonValue> properties;
            if(instance.sources.size() > 0){
                auto it = instance.sources.begin();
                auto it_end = instance.sources.end();
                auto LHS = (*it)->properties;
                for(const auto& i : (*it)->index){
                    if(std::find(index.begin(), index.end(), i) == index.end())
                        index.push_back(i);
                }
                while(it!=it_end){
                    LHS = cjson_combiner.combine(std::move(LHS), (*it)->properties);
                    for(const auto& i : (*it)->index){
                        if(std::find(index.begin(), index.end(), i) == index.end())
                            index.push_back(i);
                    }
                    ++it;
                }

                if(LHS && LHS.value->type == JsonValueType::Object){
                    properties = CJsonValue::to_value(std::move(LHS));
                }
            }
            func(instance.id, std::move(index), std::move(properties));

        }

        template<typename Func>
        static void get_attributes(CTBL_Element_Instance&& instance, Func&& func){
            std::vector<std::string> index;
            CJsonCombiner cjson_combiner;
            std::unique_ptr<JsonValue> properties;
            if(instance.sources.size() > 0){
                auto it = instance.sources.begin();
                auto it_end = instance.sources.end();
                auto LHS = (*it)->properties;
                for(const auto& i : (*it)->index){
                    if(std::find(index.begin(), index.end(), i) == index.end())
                        index.push_back(i);
                }
                while(it!=it_end){
                    LHS = cjson_combiner.combine(std::move(LHS), (*it)->properties);
                    for(const auto& i : (*it)->index){
                        if(std::find(index.begin(), index.end(), i) == index.end())
                            index.push_back(i);
                    }
                    ++it;
                }

                if(LHS && LHS.value->type == JsonValueType::Object){
                    properties = CJsonValue::to_value(std::move(LHS));
                }
            }
            func(std::move(instance.id), std::move(index), std::move(properties));
        }

        template<typename F>
        bool traverse(F&& func){
            if(func(*this))
                return true;
            for(auto& c : children)
                if(c->traverse(std::forward<F>(func)))
                    return true;
            return false;
        }
    };

    template<typename ItemType>
    struct CTBL_Attribute_Retriever<CTBL_Element_Instance<ItemType>>{
        std::tuple<std::vector<std::string>, std::string, std::vector<std::string>, std::unique_ptr<JsonValue>> get_attributes(const CTBL_Element_Instance<ItemType>& element, bool inheritance_list=true, bool index=true, bool properties=true){
            std::tuple<std::vector<std::string>, std::string, std::vector<std::string>, std::unique_ptr<JsonValue>> result;
            if(inheritance_list){
                for(auto& source : element.sources){
                    auto inh = source->get_inheritance_list_names();
                    std::get<0>(result).insert(std::get<0>(result).end(), inh.begin(), inh.end());
                }
            }
            if(index || properties){
                CTBL_Element_Instance<ItemType>::get_attributes(element, [&result](const std::string& id, const std::vector<std::string>& index, std::unique_ptr<JsonValue>&& properties){
                    std::get<1>(result) = id;
                    std::get<2>(result) = index;
                    std::get<3>(result) = std::move(properties);
                });
            } else {
                std::get<1>(result) = element.id;
            }
            return result;
        }
    };

    class CTBL_Node{
    public:
        CTBL_Node() = default;
        CTBL_Node(const CTBL_Node& src) = delete;
        CTBL_Node(CTBL_Node&& src) = delete;
        CTBL_Node* parent = nullptr;
        std::string id;
        std::vector<std::string> index;
        JsonObject properties;
        std::vector<std::unique_ptr<CTBL_Node>> children;

        template<typename F>
        bool traverse(F&& func){
            if(func(*this))
                return true;
            for(auto& c : children)
                if(c->traverse(std::forward<F>(func)))
                    return true;
            return false;
        }

        template<typename ElementInstance, typename ItemType = typename std::remove_reference<ElementInstance>::type::item_type>
        static std::unique_ptr<CTBL_Node> build(ElementInstance&& element_instance, CTBL_Attribute_Builder<ItemType>&& att_builder = {}){
            typedef decltype(typename ItemType::element_type().id) id_type;
            typedef decltype(typename ItemType::element_type().index) index_type;
            auto res = new CTBL_Node();
            att_builder.get_attributes(element_instance, [res](const id_type& id, const index_type& index, std::unique_ptr<JsonValue>&& properties){
                res->id = id;
                res->index = index;
                auto props = std::move(properties);
                if(props && props->type == JsonValueType::Object){
                    res->properties.properties = std::move(static_cast<JsonObject&>(*props).properties);
                }
            });

            for(auto& c : element_instance.children){
                auto n = build(*c, std::move(att_builder));
                n->parent = res;
                res->children.emplace_back(std::move(n));
            }
            return std::unique_ptr<CTBL_Node>(res);
        }
        /*template<typename ElementInstance>
        static std::unique_ptr<CTBL_Node> build(ElementInstance&& element_instance){
            auto res = new CTBL_Node();
            if(std::is_lvalue_reference<ElementInstance>::value){ // does not consume instance
                std::decay<ElementInstance>::type::get_attributes(element_instance, [res](const std::string& id, const std::vector<std::string>& index, std::unique_ptr<JsonValue> properties){
                    res->id = id;
                    res->index = index;
                    if(properties && properties->type == JsonValueType::Object){
                        res->properties.properties = std::move(static_cast<JsonObject&>(*properties).properties);
                    }
                });
                for(const auto& c : element_instance.children){
                    res->children.emplace_back(CTBL_Node::build(*c));
                    res->children[res->children.size()-1]->parent = res;
                }
            } else { // consumes instance
                std::decay<ElementInstance>::type::get_attributes(std::move(element_instance), [res](std::string&& id, std::vector<std::string>&& index, std::unique_ptr<JsonValue> properties){
                    res->id = std::move(id);
                    res->index = std::move(index);
                    if(properties && properties->type == JsonValueType::Object){
                        res->properties.properties = std::move(static_cast<JsonObject&>(*properties).properties);
                    }
                });
                for(const auto& c : element_instance.children){
                    res->children.emplace_back(CTBL_Node::build(std::move(*c)));
                    res->children[res->children.size()-1]->parent = res;
                }
                element_instance.children.clear();
            }
            return std::unique_ptr<CTBL_Node>(res);
        }*/
    };

    template<>
    struct CTBL_Attribute_Retriever<CTBL_Node>{
        std::tuple<std::vector<std::string>, const std::string&, const std::vector<std::string>&, const JsonValue*> get_attributes(const CTBL_Node& element, bool inheritance_list=true, bool index=true, bool properties=true){
            return std::tuple<std::vector<std::string>, const std::string&, const std::vector<std::string>&, const JsonValue*>(
                std::vector<std::string>(),
                element.id,
                element.index,
                &element.properties
            );
        }
    };

    template<typename ItemType>
    struct CTBL_Instance_Source_Key{
        typedef ItemType item_type;
        typedef CTBL_Element_Instance<item_type> element_instance_type;
        typedef decltype(element_instance_type().sources) sources_type;
        CTBL_Instance_Source_Key(const sources_type *sources, size_t n) : sources(sources), n(n) {}
        const sources_type *sources;
        size_t n;

        bool operator==(const CTBL_Instance_Source_Key& rhs) const noexcept{
            if(rhs.n != n)
                return false;
            for(size_t i=0; i<n; i++){
                if((*sources)[i].get() != (*rhs.sources)[i].get())
                    return false;
            }
            return true;
        }
    };
}

namespace std{
    template<> class hash<cpphjson::CTBL_Instance_Source_Key<cpphjson::CTBL_Direct::CTBL_Item>>
    {
        public:
        size_t operator()( const cpphjson::CTBL_Instance_Source_Key<cpphjson::CTBL_Direct::CTBL_Item> & key ) const noexcept {
            size_t res = 0;
            for(size_t i=0; i<key.n; i++){
                res ^= (size_t)(*key.sources)[i].get();
            }
            return res;
        }
    };

    template<> class hash<cpphjson::CTBL_Instance_Source_Key<cpphjson::CTBL_Indirect::CTBL_Item>>
    {
        public:
        size_t operator()( const cpphjson::CTBL_Instance_Source_Key<cpphjson::CTBL_Indirect::CTBL_Item> & key ) const noexcept {
            size_t res = 0;
            for(size_t i=0; i<key.n; i++){
                res ^= (size_t)(*key.sources)[i].get();
            }
            return res;
        }
    };
}

namespace cpphjson{
    template<typename ItemType>
    class CTBL_Attribute_Builder{
    public:
        typedef decltype(typename ItemType::element_type().id) id_type;
        typedef decltype(typename ItemType::element_item_type().index) index_type;
        typedef decltype(typename ItemType::element_item_type().properties) properties_type;

        std::pair<const index_type*, const CJsonValue*> aggregate_source_attributes(const CTBL_Element_Instance<ItemType>& instance, size_t n){
            if(n==0)
                throw std::runtime_error("Invalid CTBL element instance state");
            if(n == 1){
                return {&instance.sources[0]->index, &instance.sources[0]->properties};
            } else {
                CTBL_Instance_Source_Key<ItemType> key(&instance.sources, n);
                auto it = attribute_cache.find(key);
                if(it == attribute_cache.end()){
                    auto attributes = aggregate_source_attributes(instance, n-1);
                    index_type index = *attributes.first;
                    for(const auto& i : instance.sources[n-1]->index){
                        if(std::find(index.begin(), index.end(), i) == index.end())
                            index.push_back(i);
                    }
                    auto res = attribute_cache.emplace(key, std::pair<index_type, CJsonValue>{
                        index,
                        cjson_combiner.combine(*attributes.second, instance.sources[n-1]->properties)
                    });
                    return std::pair<const index_type*, const CJsonValue*>(&std::get<1>(*res.first).first, &std::get<1>(*res.first).second);
                } else {
                    return std::pair<const index_type*, const CJsonValue*>(&std::get<1>(*it).first, &std::get<1>(*it).second);
                }
            }
        }

        template<typename Func>
        void get_attributes(const CTBL_Element_Instance<ItemType>& instance, Func&& func){
            auto attributes = aggregate_source_attributes(instance, instance.sources.size());
            auto props = CJsonValue::to_value(*attributes.second);
            func(instance.id, *attributes.first, std::move(props));
        }

        std::tuple<const id_type&, const index_type&, std::unique_ptr<JsonValue>> get_attributes(const CTBL_Element_Instance<ItemType>& instance){
            auto attributes = aggregate_source_attributes(instance, instance.sources.size());
            auto props = CJsonValue::to_value(*attributes.second);
            return {instance.id, *attributes.first, std::move(props)};
        }

    private:

        CJsonCombiner cjson_combiner;
        std::unordered_map<CTBL_Instance_Source_Key<ItemType>, std::pair<index_type, CJsonValue>> attribute_cache;
    };
}
#endif
