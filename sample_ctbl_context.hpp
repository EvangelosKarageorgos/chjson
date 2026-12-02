/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_CONTEXT_HPP
#define CPPHJSON_SAMPLE_CTBL_CONTEXT_HPP

#include "sample_ctbl_parser.hpp"
#include "sample_ctbl_element_instance_builder.hpp"

namespace cpphjson{

    namespace CTBL_Direct{
        struct CTBL_Item_Modifications{
            CTBL_Item_Modifications() = default;
            CTBL_Item_Modifications(const CTBL_Item_Modifications&) = delete;
            CTBL_Item_Modifications(CTBL_Item_Modifications&& source) noexcept : inserted_items(std::move(source.inserted_items)), modified_items(std::move(source.modified_items)), deleted_items(std::move(source.deleted_items)) {}
            CTBL_Item_Modifications& operator=(CTBL_Item_Modifications&& rhs) noexcept {if(&rhs != this){inserted_items = std::move(rhs.inserted_items); modified_items = std::move(rhs.modified_items); deleted_items = std::move(rhs.deleted_items); } return *this;}
            CTBL_Item_Modifications& operator=(const CTBL_Item_Modifications& rhs) = delete;
            void clear(){inserted_items.clear(); modified_items.clear(); deleted_items.clear();}
            std::vector<std::shared_ptr<CTBL_Item>> inserted_items;
            std::vector<std::shared_ptr<CTBL_Item>> modified_items;
            std::vector<std::shared_ptr<CTBL_Item>> deleted_items;
        };

        struct CTBL_Element_Instance_Modifications{
            CTBL_Element_Instance_Modifications() = default;
            CTBL_Element_Instance_Modifications(const CTBL_Element_Instance_Modifications&) = delete;
            CTBL_Element_Instance_Modifications(CTBL_Element_Instance_Modifications&& source) noexcept : inserted_elements(std::move(source.inserted_elements)), modified_elements(std::move(source.modified_elements)), deleted_elements(std::move(source.deleted_elements)) {}
            CTBL_Element_Instance_Modifications& operator=(CTBL_Element_Instance_Modifications&& rhs) noexcept {if(&rhs != this){inserted_elements = std::move(rhs.inserted_elements); modified_elements = std::move(rhs.modified_elements); deleted_elements = std::move(rhs.deleted_elements); } return *this;}
            CTBL_Element_Instance_Modifications& operator=(const CTBL_Element_Instance_Modifications& rhs) = delete;
            void clear(){inserted_elements.clear(); modified_elements.clear(); deleted_elements.clear();}
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> inserted_elements;
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> modified_elements;
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> deleted_elements;
        };

        struct CTBL_Modifications{
            CTBL_Modifications() = default;
            CTBL_Modifications(const CTBL_Modifications&) = delete;
            CTBL_Modifications(CTBL_Modifications&& source) noexcept : item_modifications(std::move(source.item_modifications)), element_instance_modifications(std::move(source.element_instance_modifications)) {}
            CTBL_Modifications& operator=(CTBL_Modifications&& rhs) noexcept {if(&rhs != this){item_modifications = std::move(rhs.item_modifications); element_instance_modifications = std::move(rhs.element_instance_modifications); } return *this;}
            CTBL_Modifications& operator=(const CTBL_Modifications& rhs) = delete;
            void clear(){item_modifications.clear(); element_instance_modifications.clear(); }
            CTBL_Item_Modifications item_modifications;
            CTBL_Element_Instance_Modifications element_instance_modifications;
        };

        class CTBL_Context{
        public:
            typedef CTBL_Element_Instance_Builder CTBL_Element_Instance_Builder_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Item_List_Type CTBL_Item_List_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_Type CTBL_Element_Instance_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_Id_Type CTBL_Element_Instance_Id_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_List_Type CTBL_Element_Instance_List_Type;

            CTBL_Context() {root_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope()); latest_scope = root_scope;}
            CTBL_Context(std::shared_ptr<CTBL_Scope> root_scope, std::shared_ptr<CTBL_Scope> latest_scope) : root_scope(root_scope), latest_scope(latest_scope) {}
            CTBL_Context(const CTBL_Context& source): root_scope(source.root_scope), latest_scope(source.latest_scope->snapshot()) {}
            CTBL_Context(CTBL_Context&& source): root_scope(std::move(source.root_scope)), latest_scope(std::move(source.latest_scope)) {}

            std::shared_ptr<CTBL_Scope> get_root_scope(){return root_scope;}
            std::shared_ptr<CTBL_Scope> get_latest_scope(){return latest_scope;}
            std::shared_ptr<CTBL_Scope> get_latest_scope_snapshot(){return latest_scope->snapshot();}
			CTBL_Element_Instance_Builder_Type& get_instance_builder() noexcept {return instance_builder;}

            const std::unordered_map<CTBL_Element_Instance_Id_Type, CTBL_Element_Instance_Type>& get_identified_element_instances() const noexcept { return instance_builder.build_processor_post_processing.identified_element_instances;}

            template<typename I> void parse(I&& input){
                auto parse_result = parser.parse(std::forward<I>(input), latest_scope);
                for(auto& i : std::get<0>(parse_result)){
                    root_items.push_back(i);
                }
                latest_scope = std::get<1>(parse_result);

                for(auto& instance : instance_builder.build_many(std::move(parse_result.first))){
                    element_instances.push_back(std::move(instance));
                }
            }

            template<typename I> void parse(CTBL_Modifications& modifications, I&& input){
                auto parse_result = parser.parse(std::forward<I>(input), latest_scope);
                for(auto& i : std::get<0>(parse_result)){
                    root_items.push_back(i);
                }
                latest_scope = std::get<1>(parse_result);

                modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), parse_result.first.begin(), parse_result.first.end());

                for(auto& instance : instance_builder.build_many(std::move(parse_result.first))){
                    modifications.element_instance_modifications.inserted_elements.push_back(instance);
                    element_instances.push_back(std::move(instance));
                }
            }

            CTBL_Item_List_Type root_items;
            CTBL_Element_Instance_List_Type element_instances;

        private:

            std::shared_ptr<CTBL_Scope> root_scope;
            std::shared_ptr<CTBL_Scope> latest_scope;
            CTBL_Parser parser;
            CTBL_Element_Instance_Builder_Type instance_builder;
        };
    }


    /* ---------------------------------------------- */


    namespace CTBL_Indirect{
        struct CTBL_Item_Modifications{
            CTBL_Item_Modifications() = default;
            CTBL_Item_Modifications(const CTBL_Item_Modifications&) = delete;
            CTBL_Item_Modifications(CTBL_Item_Modifications&& source) noexcept : inserted_items(std::move(source.inserted_items)), modified_items(std::move(source.modified_items)), deleted_items(std::move(source.deleted_items)) {}
            CTBL_Item_Modifications& operator=(CTBL_Item_Modifications&& rhs) noexcept {if(&rhs != this){inserted_items = std::move(rhs.inserted_items); modified_items = std::move(rhs.modified_items); deleted_items = std::move(rhs.deleted_items); } return *this;}
            CTBL_Item_Modifications& operator=(const CTBL_Item_Modifications& rhs) = delete;
            void clear(){inserted_items.clear(); modified_items.clear(); deleted_items.clear();}
            std::vector<std::shared_ptr<CTBL_Item>> inserted_items;
            std::vector<std::shared_ptr<CTBL_Item>> modified_items;
            std::vector<std::shared_ptr<CTBL_Item>> deleted_items;
        };

        struct CTBL_Element_Instance_Modifications{
            CTBL_Element_Instance_Modifications() = default;
            CTBL_Element_Instance_Modifications(const CTBL_Element_Instance_Modifications&) = delete;
            CTBL_Element_Instance_Modifications(CTBL_Element_Instance_Modifications&& source) noexcept : inserted_elements(std::move(source.inserted_elements)), modified_elements(std::move(source.modified_elements)), deleted_elements(std::move(source.deleted_elements)) {}
            CTBL_Element_Instance_Modifications& operator=(CTBL_Element_Instance_Modifications&& rhs) noexcept {if(&rhs != this){inserted_elements = std::move(rhs.inserted_elements); modified_elements = std::move(rhs.modified_elements); deleted_elements = std::move(rhs.deleted_elements); } return *this;}
            CTBL_Element_Instance_Modifications& operator=(const CTBL_Element_Instance_Modifications& rhs) = delete;
            void clear(){inserted_elements.clear(); modified_elements.clear(); deleted_elements.clear();}
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> inserted_elements;
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> modified_elements;
            std::vector<std::shared_ptr<CTBL_Element_Instance<CTBL_Item>>> deleted_elements;
        };

        struct CTBL_Modifications{
            CTBL_Modifications() = default;
            CTBL_Modifications(const CTBL_Modifications&) = delete;
            CTBL_Modifications(CTBL_Modifications&& source) noexcept : item_modifications(std::move(source.item_modifications)), element_instance_modifications(std::move(source.element_instance_modifications)) {}
            CTBL_Modifications& operator=(CTBL_Modifications&& rhs) noexcept {if(&rhs != this){item_modifications = std::move(rhs.item_modifications); element_instance_modifications = std::move(rhs.element_instance_modifications); } return *this;}
            CTBL_Modifications& operator=(const CTBL_Modifications& rhs) = delete;
            void clear(){item_modifications.clear(); element_instance_modifications.clear(); }
            CTBL_Item_Modifications item_modifications;
            CTBL_Element_Instance_Modifications element_instance_modifications;
        };

        class CTBL_Context{
        public:
            typedef CTBL_Element_Instance_Builder CTBL_Element_Instance_Builder_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Item_List_Type CTBL_Item_List_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_Type CTBL_Element_Instance_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_Id_Type CTBL_Element_Instance_Id_Type;
            typedef CTBL_Element_Instance_Builder_Type::CTBL_Element_Instance_List_Type CTBL_Element_Instance_List_Type;

            CTBL_Context() {root_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope()); latest_scope = root_scope;}
            CTBL_Context(std::shared_ptr<CTBL_Scope> root_scope, std::shared_ptr<CTBL_Scope> latest_scope) : root_scope(root_scope), latest_scope(latest_scope) {}
            CTBL_Context(const CTBL_Context& source): root_scope(source.root_scope), latest_scope(source.latest_scope->snapshot()) {}
            CTBL_Context(CTBL_Context&& source): root_scope(std::move(source.root_scope)), latest_scope(std::move(source.latest_scope)) {}

            std::shared_ptr<CTBL_Scope> get_root_scope(){return root_scope;}
            std::shared_ptr<CTBL_Scope> get_latest_scope(){return latest_scope;}
            std::shared_ptr<CTBL_Scope> get_latest_scope_snapshot(){return latest_scope->snapshot();}
			CTBL_Element_Instance_Builder_Type& get_instance_builder() noexcept {return instance_builder;}

            const std::unordered_map<CTBL_Element_Instance_Id_Type, CTBL_Element_Instance_Type>& get_identified_element_instances() const noexcept { return instance_builder.build_processor_post_processing.identified_element_instances;}

            template<typename I> void parse(I&& input){
                auto parse_result = parser.parse(std::forward<I>(input), latest_scope);
                for(auto& i : std::get<0>(parse_result)){
                    root_items.push_back(i);
                }
                latest_scope = std::get<1>(parse_result);

                for(auto& instance : instance_builder.build_many(std::move(parse_result.first))){
                    element_instances.push_back(std::move(instance));
                }
            }

            template<typename I> void parse(CTBL_Modifications& modifications, I&& input){
                auto parse_result = parser.parse(std::forward<I>(input), latest_scope);
                for(auto& i : std::get<0>(parse_result)){
                    root_items.push_back(i);
                }
                latest_scope = std::get<1>(parse_result);

                modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), parse_result.first.begin(), parse_result.first.end());

                for(auto& instance : instance_builder.build_many(std::move(parse_result.first))){
                    modifications.element_instance_modifications.inserted_elements.push_back(instance);
                    element_instances.push_back(std::move(instance));
                }
            }

            template<typename I>
            void insert_before(std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.insert_before(root_items, std::move(item), std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items);
                }
            }

            template<typename I>
            void insert_before(CTBL_Modifications& modifications, std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.insert_before(root_items, std::move(item), std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items, modifications.element_instance_modifications);
                    modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), modified_items.inserted_items.begin(), modified_items.inserted_items.end());
                }
            }

            template<typename I>
            void insert_after(std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.insert_after(root_items, std::move(item), std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items);
                }
            }

            template<typename I>
            void insert_after(CTBL_Modifications& modifications, std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.insert_after(root_items, std::move(item), std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items, modifications.element_instance_modifications);
                    modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), modified_items.inserted_items.begin(), modified_items.inserted_items.end());
                }
            }

            template<typename I>
            void append_under(std::shared_ptr<CTBL_StructuralItem> item, I&& input){
                auto items = parser.append_under(item, std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items);
                }
            }

            template<typename I>
            void append_under(CTBL_Modifications& modifications, std::shared_ptr<CTBL_StructuralItem> item, I&& input){
                auto items = parser.append_under(item, std::forward<I>(input));
                if(items.size() > 0){
                    CTBL_Item_Modifications modified_items;
                    modified_items.inserted_items = std::move(items);
                    handle_modified_items(modified_items, modifications.element_instance_modifications);
                    modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), modified_items.inserted_items.begin(), modified_items.inserted_items.end());
                }
            }

            template<typename I>
            void replace(std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.replace(root_items, std::move(item), std::forward<I>(input));
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items.push_back(item);
                modified_items.inserted_items = std::move(items);
                handle_modified_items(modified_items);
            }

            template<typename I>
            void replace(CTBL_Modifications& modifications, std::shared_ptr<CTBL_Item> item, I&& input){
                auto items = parser.replace(root_items, std::move(item), std::forward<I>(input));
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items.push_back(item);
                modified_items.inserted_items = std::move(items);
                handle_modified_items(modified_items, modifications.element_instance_modifications);
                modifications.item_modifications.deleted_items.insert(modifications.item_modifications.deleted_items.end(), modified_items.deleted_items.begin(), modified_items.deleted_items.end());
                modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), modified_items.inserted_items.begin(), modified_items.inserted_items.end());
            }

            template<typename I>
            void replace_children(std::shared_ptr<CTBL_StructuralItem> item, I&& input){
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items = item->children;
                auto items = parser.replace_children(item, std::forward<I>(input));
                modified_items.inserted_items = std::move(items);
                handle_modified_items(modified_items);
            }

            template<typename I>
            void replace_children(CTBL_Modifications& modifications, std::shared_ptr<CTBL_StructuralItem> item, I&& input){
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items = item->children;
                auto items = parser.replace_children(item, std::forward<I>(input));
                modified_items.inserted_items = std::move(items);
                handle_modified_items(modified_items, modifications.element_instance_modifications);
                modifications.item_modifications.deleted_items.insert(modifications.item_modifications.deleted_items.end(), modified_items.deleted_items.begin(), modified_items.deleted_items.end());
                modifications.item_modifications.inserted_items.insert(modifications.item_modifications.inserted_items.end(), modified_items.inserted_items.begin(), modified_items.inserted_items.end());
            }

            void remove(std::shared_ptr<CTBL_Item> item){
                parser.remove(root_items, std::move(item));
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items.push_back(item);
                handle_modified_items(modified_items);
            }

            void remove(CTBL_Modifications& modifications, std::shared_ptr<CTBL_Item> item){
                parser.remove(root_items, std::move(item));
                CTBL_Item_Modifications modified_items;
                modified_items.deleted_items.push_back(item);
                handle_modified_items(modified_items, modifications.element_instance_modifications);
                modifications.item_modifications.deleted_items.insert(modifications.item_modifications.deleted_items.end(), modified_items.deleted_items.begin(), modified_items.deleted_items.end());
            }

            CTBL_Item_List_Type root_items;
            CTBL_Element_Instance_List_Type element_instances;

        private:

            void handle_modified_items(const CTBL_Item_Modifications& modified_items, CTBL_Element_Instance_Modifications& modifications){
                instance_builder.reset();
                auto instances = instance_builder.build_many(root_items);
                merge_element_instances(modified_items, modifications, element_instances, instances, {});
            }

            void handle_modified_items(const CTBL_Item_Modifications& modified_items){
                instance_builder.reset();
                auto instances = instance_builder.build_many(root_items);
                merge_element_instances(modified_items, element_instances, instances, {});
            }

            void merge_element_instances(const CTBL_Item_Modifications& modified_items, CTBL_Element_Instance_List_Type& target, CTBL_Element_Instance_List_Type& source, std::shared_ptr<CTBL_Element_Instance<CTBL_Item>> new_parent){
                while(source.size() < target.size()){ // deletions
                    auto dif_indexes = get_max_sources_difference(modified_items, 0, source, target);
                    target.erase(target.begin() + dif_indexes.second);
                }
                while(source.size() > target.size()){ // insertions
                    bool inserted = false;
                    for(size_t i = 0; i< target.size(); i++){
                        auto dif_indexes = get_min_sources_difference(modified_items, i, source, target);
                        if((dif_indexes.first != i || dif_indexes.second != i) && (dif_indexes.first == i || dif_indexes.second == i)){
                            auto max_dif_indexes = get_max_sources_difference(modified_items, i, source, target);
                            source[max_dif_indexes.first]->parent = new_parent;
                            target.insert(target.begin() + max_dif_indexes.second, source[max_dif_indexes.first]);
                            source[max_dif_indexes.first] = copy_instance(*source[max_dif_indexes.first]);
                            inserted = true;
                            break;
                        }
                    }
                    if(!inserted){
                        source[target.size()]->parent = new_parent;
                        target.insert(target.begin() + target.size(), source[target.size()]);
                        source[target.size()-1] = copy_instance(*source[target.size()-1]);
                    }
                }

                for(size_t i=0; i<target.size(); i++){ // modifications
                    if(!compare_sources(source[i], target[i])){
                        if(source[i]->id.size() > 0){
                            instance_builder.build_processor_post_processing.identified_element_instances[source[i]->id] = target[i];
                            target[i]->id = source[i]->id;
                        }
                        target[i]->sources = source[i]->sources;
                    }
                    merge_element_instances(modified_items, target[i]->children, source[i]->children, target[i]);
                }
            }

            void merge_element_instances(const CTBL_Item_Modifications& modified_items, CTBL_Element_Instance_Modifications& modifications, CTBL_Element_Instance_List_Type& target, CTBL_Element_Instance_List_Type& source, std::shared_ptr<CTBL_Element_Instance<CTBL_Item>> new_parent){
                while(source.size() < target.size()){ // deletions
                    auto dif_indexes = get_max_sources_difference(modified_items, 0, source, target);
                    modifications.deleted_elements.push_back(target[dif_indexes.second]);
                    target.erase(target.begin() + dif_indexes.second);
                }
                while(source.size() > target.size()){ // insertions
                    bool inserted = false;
                    for(size_t i = 0; i< target.size(); i++){
                        auto dif_indexes = get_min_sources_difference(modified_items, i, source, target);
                        if((dif_indexes.first != i || dif_indexes.second != i) && (dif_indexes.first == i || dif_indexes.second == i)){
                            auto max_dif_indexes = get_max_sources_difference(modified_items, i, source, target);
                            modifications.inserted_elements.push_back(source[max_dif_indexes.first]);
                            source[max_dif_indexes.first]->parent = new_parent;
                            target.insert(target.begin() + max_dif_indexes.second, source[max_dif_indexes.first]);
                            source[max_dif_indexes.first] = copy_instance(*source[max_dif_indexes.first]);
                            inserted = true;
                            break;
                        }
                    }
                    if(!inserted){
                        modifications.inserted_elements.push_back(source[target.size()]);
                        source[target.size()]->parent = new_parent;
                        target.insert(target.begin() + target.size(), source[target.size()]);
                        source[target.size()-1] = copy_instance(*source[target.size()-1]);
                    }
                }

                for(size_t i=0; i<target.size(); i++){ // modifications
                    if(!compare_sources(source[i], target[i])){
                        if(source[i]->id.size() > 0){
                            instance_builder.build_processor_post_processing.identified_element_instances[source[i]->id] = target[i];
                            target[i]->id = source[i]->id;
                        }
                        modifications.modified_elements.push_back(target[i]);
                        target[i]->sources = source[i]->sources;
                    }
                    merge_element_instances(modified_items, modifications, target[i]->children, source[i]->children, target[i]);
                }
            }

            std::shared_ptr<CTBL_Element_Instance<CTBL_Item>> copy_instance(const CTBL_Element_Instance<CTBL_Item>& instance){
                std::shared_ptr<CTBL_Element_Instance<CTBL_Item>> temp_instance(new CTBL_Element_Instance<CTBL_Item>());
                temp_instance->id = instance.id;
                temp_instance->sources = instance.sources;
                temp_instance->children = instance.children;
                return temp_instance;
            }

            std::pair<size_t, size_t> get_min_sources_difference(const CTBL_Item_Modifications& modified_items, size_t min_index, const CTBL_Element_Instance_List_Type& lhs, const CTBL_Element_Instance_List_Type& rhs){
                size_t min_dif = sources_difference(modified_items, lhs[min_index], rhs[min_index]);
                if(min_dif == 0)
                    return {min_index, min_index};
                size_t min_index_l = min_index, min_index_r = min_index;
                for(size_t l=min_index; l<lhs.size(); l++){
                    for(size_t r=min_index; r<rhs.size(); r++){
                        size_t d = sources_difference(modified_items, lhs[l], rhs[r]);
                        if(d < min_dif){
                            min_dif = d;
                            min_index_l = l;
                            min_index_r = r;
                            if(min_dif == 0)
                                return {min_index_l, min_index_r};
                        }
                    }
                }
                return {min_index_l, min_index_r};
            }

            std::pair<size_t, size_t> get_max_sources_difference(const CTBL_Item_Modifications& modified_items, size_t min_index, const CTBL_Element_Instance_List_Type& lhs, const CTBL_Element_Instance_List_Type& rhs){
                size_t max_dif = 0;
                size_t max_index_l = min_index, max_index_r = min_index;
                for(size_t l=min_index; l<lhs.size(); l++){
                    for(size_t r=min_index; r<rhs.size(); r++){
                        size_t d = sources_difference(modified_items, lhs[l], rhs[r]);
                        if(d > max_dif){
                            max_dif = d;
                            max_index_l = l;
                            max_index_r = r;
                        }
                    }
                }
                return {max_index_l, max_index_r};
            }

            size_t sources_difference(const CTBL_Item_Modifications& modified_items, const CTBL_Element_Instance_Type& lhs, const CTBL_Element_Instance_Type& rhs){
                size_t diff = 0;
                size_t i;
                for(i=0; i<lhs->sources.size() && i < rhs->sources.size(); i++){
                    if(lhs->sources[i].get() != rhs->sources[i].get()){
                        diff++;
                        diff += count_insertion_references(modified_items, lhs->sources[i]) * 10;
                    }

                }
                if(lhs->sources.size() > rhs->sources.size()){
                    diff += lhs->sources.size() - rhs->sources.size();
                    for(size_t i=rhs->sources.size(); i < lhs->sources.size(); i++){
                        diff += count_insertion_references(modified_items, lhs->sources[i]) * 10;
                    }
                } else {
                    diff += rhs->sources.size() - lhs->sources.size();
                }
                return diff;
            }

            size_t count_insertion_references(const CTBL_Item_Modifications& modified_items, std::shared_ptr<CTBL_Item> source){
                size_t result = 0;
                for(auto& t : modified_items.inserted_items){
                    if(source.get() == t.get())
                        result++;
                }
                return result;
            }

            bool compare_sources(const CTBL_Element_Instance_Type& lhs, const CTBL_Element_Instance_Type& rhs){
                if(lhs->sources.size() != rhs->sources.size())
                    return false;
                for(size_t i=0; i<lhs->sources.size(); i++){
                    if(lhs->sources[i].get() != rhs->sources[i].get())
                        return false;
                }
                return true;
            }

            std::shared_ptr<CTBL_Scope> root_scope;
            std::shared_ptr<CTBL_Scope> latest_scope;
            CTBL_Parser parser;
            CTBL_Element_Instance_Builder_Type instance_builder;
        };

    }

}
#endif
