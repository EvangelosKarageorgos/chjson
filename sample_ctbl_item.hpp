/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_ITEM_HPP
#define CPPHJSON_SAMPLE_CTBL_ITEM_HPP

#include "sample_cjson_value.hpp"

namespace cpphjson{

    enum class CTBL_ItemType{
        element_definition,     /* element definition e.g. [[tag]] */
        element_template,       /* element that is descendant of an element definition */
        element_placeholder,    /* stand-alone placeholder e.g. <1:2> */
        element_scope,          /* element scope e.g. (| ... |) */
        element                 /* element that is not a descendant of an element definition */
    };

    struct CTBL_Placeholder{
        CTBL_Placeholder() : reverse_input(false), reverse_output(false), residual_elements(true), exclude(false), enable_range_from(false), range_from(0), enable_range_to(false), range_to(0){}
        template<typename P> CTBL_Placeholder(const P& placeholder) : reverse_input(placeholder.reverse_input), reverse_output(placeholder.reverse_output), residual_elements(placeholder.residual_elements), exclude(placeholder.exclude), enable_range_from(placeholder.enable_range_from), range_from(placeholder.range_from), enable_range_to(placeholder.enable_range_to), range_to(placeholder.range_to) {}
        bool reverse_input;     /* reverse the order of input elements */
        bool reverse_output;    /* reverse the order of output elements */
        bool residual_elements; /* for elements not referenced by any other placeholder */
        bool exclude;           /* exclude the element(s) */
        bool enable_range_from; /* range from is enabled */
        int range_from;         /* element from (0 is the question mark (from the first element), >0 is the n'th element starting from index 1, <0 is the n'th element from the end where -1 is the last element) */
        bool enable_range_to;   /* range to is enabled */
        int range_to;           /* element to   (0 is the question mark (to the last element), >0 is the n'th element starting from index 1, <0 is the n'th element from the end where -1 is the last element) */

        std::pair<int, int> get_element_range(size_t input_size) const{
            int element_from;
            int element_to;
            if(enable_range_from && !enable_range_to){
                element_from = range_from == 0 ? 0 : (range_from < 0 ? (int)input_size + range_from : range_from - 1);
                if(element_from < 0 || element_from >= (int)input_size)
                    return {-1, -1}; /* no element */
                if(reverse_input)
                    return {(int)input_size - 1 - element_from, (int)input_size - 1 - element_from};
                else
                    return {element_from, element_from};
            } else if(enable_range_from && enable_range_to){
                element_from = range_from == 0 ? 0 : (range_from < 0 ? (int)input_size + range_from : range_from - 1);
                element_to = range_to == 0 ? ((int)input_size - 1) : (range_to < 0 ? (int)input_size + range_to : range_to - 1);
                if(element_from >= (int)input_size)
                    element_from = (int)input_size - 1;
                if(element_to >= (int)input_size)
                    element_to = (int)input_size - 1;
                if(element_from < 0)
                    element_from = 0;
                if(element_to < 0)
                    element_to = 0;
                if(reverse_input)
                    return {(int)input_size - 1 - element_from, (int)input_size - 1 - element_to};
                else
                    return {element_from, element_to};
            } else {
                return {-1, -1}; /* no element */
            }
        }
    };

    template<typename ElementDefinition>
    class CTBL_ItemScope{
    public:
        CTBL_ItemScope() = default;
        CTBL_ItemScope(const CTBL_ItemScope& src) = delete;
        std::unordered_map<std::string, std::shared_ptr<ElementDefinition>> element_definitions;
        std::weak_ptr<CTBL_ItemScope> parent;
        std::vector<std::shared_ptr<CTBL_ItemScope>> children;
        std::shared_ptr<ElementDefinition> find(const std::string& element_definition_name){
            auto it = element_definitions.find(element_definition_name);
            if(it != element_definitions.end())
                return std::get<1>(*it);
            auto sc = parent.lock();
            while(sc){
                auto it = sc->element_definitions.find(element_definition_name);
                if(it != sc->element_definitions.end())
                    return std::get<1>(*it);
                sc = sc->parent.lock();
            }
            return {};
        }
        std::shared_ptr<CTBL_ItemScope> snapshot(){
            auto result = std::shared_ptr<CTBL_ItemScope>(new CTBL_ItemScope());
            result->element_definitions.insert(element_definitions.begin(), element_definitions.end());
            auto sc = parent.lock();
            while(sc){
                result->element_definitions.insert(sc->element_definitions.begin(), sc->element_definitions.end());
                sc = sc->parent.lock();
            }
            return result;
        }
    };

    template<typename ...>
    struct CTBL_Attribute_Retriever{
    };

    namespace CTBL_Direct{
        class CTBL_Item;
        class CTBL_StructuralItem;
        class CTBL_ElementItem;
        class CTBL_ElementDefinition;
        class CTBL_ElementTemplate;
        class CTBL_ElementPlaceholder;
        class CTBL_ElementScope;
        class CTBL_Element;

        using CTBL_Scope = CTBL_ItemScope<CTBL_ElementDefinition>;

        class CTBL_Item{
        public:
            typedef CTBL_StructuralItem structural_item_type;
            typedef CTBL_ElementItem element_item_type;

            typedef CTBL_ElementDefinition element_definition_type;
            typedef CTBL_ElementTemplate element_template_type;
            typedef CTBL_ElementPlaceholder element_placeholder_type;
            typedef CTBL_ElementScope element_scope_type;
            typedef CTBL_Element element_type;

            virtual ~CTBL_Item() = default;
            CTBL_ItemType type;
            virtual std::weak_ptr<CTBL_Scope> get_affected_scope(){return scope;}
            std::weak_ptr<CTBL_Scope> scope;
            std::weak_ptr<CTBL_StructuralItem> parent;

            template<typename F>
            inline bool traverse(F&& func);

            template<typename F>
            static inline bool traverse(const std::shared_ptr<CTBL_Item> item, F&& func);
        };

        class CTBL_StructuralItem : public CTBL_Item{
        public:
            std::vector<std::shared_ptr<CTBL_Item>> children;
        };

        class CTBL_ElementItem : public CTBL_StructuralItem{
        public:
            std::vector<std::weak_ptr<CTBL_ElementDefinition>> inherits;
            std::vector<std::string> index;
            CJsonValue properties;

            inline std::vector<std::string> get_inheritance_list_names() const;
            inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> get_inheritance_list() const;
            inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> get_flat_inheritance_list() const;
        };

        class CTBL_ElementDefinition : public CTBL_ElementItem{
        public:
            CTBL_ElementDefinition() {type = CTBL_ItemType::element_definition;}
            std::weak_ptr<CTBL_Scope> affected_scope;
            std::string name;
            std::weak_ptr<CTBL_Scope> get_affected_scope(){return affected_scope;}
        };

        class CTBL_ElementTemplate : public CTBL_ElementItem{
        public:
            CTBL_ElementTemplate() {type = CTBL_ItemType::element_template;}
            bool has_placeholder = false;
            CTBL_Placeholder placeholder;
        };

        class CTBL_ElementPlaceholder : public CTBL_Item{
        public:
            CTBL_ElementPlaceholder() {type = CTBL_ItemType::element_placeholder;}
            CTBL_ElementPlaceholder(const CTBL_Placeholder& placeholder) : placeholder(placeholder) {type=CTBL_ItemType::element_placeholder;}
            CTBL_Placeholder placeholder;
        };

        class CTBL_ElementScope : public CTBL_StructuralItem{
        public:
            CTBL_ElementScope() {type = CTBL_ItemType::element_scope;}
        };

        class CTBL_Element : public CTBL_ElementItem{
        public:
            CTBL_Element() {type = CTBL_ItemType::element;}
            std::string id;
        };

        template<typename F>
        inline bool CTBL_Item::traverse(F&& func){
            if(func(*this))
                return true;
            switch(type){
                case CTBL_ItemType::element_definition: case CTBL_ItemType::element_template: case CTBL_ItemType::element_scope: case CTBL_ItemType::element:
                for(auto& c : static_cast<CTBL_StructuralItem*>(this)->children)
                    if(c->traverse(std::forward<F>(func)))
                        return true;
                break;
                default:
                    break;
            }
            return false;
        }

        template<typename F>
        inline bool CTBL_Item::traverse(const std::shared_ptr<CTBL_Item> item, F&& func){
            if(func(item))
                return true;

            switch(item->type){
                case CTBL_ItemType::element_definition: case CTBL_ItemType::element_template: case CTBL_ItemType::element_scope: case CTBL_ItemType::element:
                for(auto& c : static_cast<CTBL_StructuralItem*>(item.get())->children)
                    if(traverse(std::static_pointer_cast<CTBL_Item>(c), std::forward<F>(func)))
                        return true;
                break;
                default:
                    break;
            }
            return false;
        }

        inline std::vector<std::string> CTBL_ElementItem::get_inheritance_list_names() const{
            std::vector<std::string> result;
            for(auto& inh : inherits){
                auto inh_e = inh.lock();
                if(inh_e){
                    result.push_back(inh_e->name);
                }
            }
            return result;
        }

        inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> CTBL_ElementItem::get_inheritance_list() const{
            std::vector<std::shared_ptr<CTBL_ElementDefinition>> result;
            for(auto& inh : inherits){
                auto inh_e = inh.lock();
                if(inh_e){
                    result.push_back(inh_e);
                }
            }
            return result;
        }

        std::vector<std::shared_ptr<CTBL_ElementDefinition>> CTBL_ElementItem::get_flat_inheritance_list() const{
            std::vector<std::shared_ptr<CTBL_ElementDefinition>> result;
            for(auto& inh : inherits){
                auto inh_e = inh.lock();
                if(inh_e){
                    auto inh_list = inh_e->get_flat_inheritance_list();
                    result.insert(result.end(), inh_list.begin(), inh_list.end());
                    result.push_back(inh_e);
                }
            }
            return result;
        }
    }

    template<>
    struct CTBL_Attribute_Retriever<CTBL_Direct::CTBL_Element>{
        std::tuple<std::vector<std::string>, const std::string&, const std::vector<std::string>&, std::unique_ptr<JsonValue>> get_attributes(const CTBL_Direct::CTBL_Element& element, bool inheritance_list=true, bool index=true, bool properties=true){
            return {
                inheritance_list ? element.get_inheritance_list_names() : std::vector<std::string>(),
                element.id,
                element.index,
                properties ? element.properties.to_value() : std::unique_ptr<JsonValue>()
            };
        }
    };

    namespace CTBL_Indirect{
        class CTBL_Item;
        class CTBL_StructuralItem;

        class CTBL_ElementItem;
        class CTBL_ElementDefinition;
        class CTBL_ElementTemplate;
        class CTBL_ElementPlaceholder;
        class CTBL_ElementScope;
        class CTBL_Element;

        using CTBL_Scope = CTBL_ItemScope<CTBL_ElementDefinition>;

        class CTBL_Item{
        public:
            typedef CTBL_StructuralItem structural_item_type;
            typedef CTBL_ElementItem element_item_type;
            typedef CTBL_ElementDefinition element_definition_type;
            typedef CTBL_ElementTemplate element_template_type;
            typedef CTBL_ElementPlaceholder element_placeholder_type;
            typedef CTBL_ElementScope element_scope_type;
            typedef CTBL_Element element_type;

            virtual ~CTBL_Item() = default;
            CTBL_ItemType type;
            virtual std::weak_ptr<CTBL_Scope> get_affected_scope(){return scope;}
            std::weak_ptr<CTBL_Scope> scope;
            std::weak_ptr<CTBL_StructuralItem> parent;

            template<typename F>
            inline bool traverse(F&& func);

            template<typename F>
            static inline bool traverse(const std::shared_ptr<CTBL_Item> item, F&& func);
        };

        class CTBL_StructuralItem : public CTBL_Item{
        public:
            std::vector<std::shared_ptr<CTBL_Item>> children;
        };

        class CTBL_ElementItem : public CTBL_StructuralItem{
        public:
            std::vector<std::string> inherits;
            std::vector<std::string> index;
            CJsonValue properties;

            inline const std::vector<std::string>& get_inheritance_list_names() const;
            inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> get_inheritance_list() const;
            inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> get_flat_inheritance_list() const;
        };

        class CTBL_ElementDefinition : public CTBL_ElementItem{
        public:
            CTBL_ElementDefinition() {type = CTBL_ItemType::element_definition;}
            std::weak_ptr<CTBL_Scope> affected_scope;
            std::string name;
            std::weak_ptr<CTBL_Scope> get_affected_scope(){return affected_scope;}
        };

        class CTBL_ElementTemplate : public CTBL_ElementItem{
        public:
            CTBL_ElementTemplate() {type = CTBL_ItemType::element_template;}
            bool has_placeholder = false;
            CTBL_Placeholder placeholder;
        };

        class CTBL_ElementPlaceholder : public CTBL_Item{
        public:
            CTBL_ElementPlaceholder() {type = CTBL_ItemType::element_placeholder;}
            CTBL_ElementPlaceholder(const CTBL_Placeholder& placeholder) : placeholder(placeholder) {type=CTBL_ItemType::element_placeholder;}
            CTBL_Placeholder placeholder;
        };

        class CTBL_ElementScope : public CTBL_StructuralItem{
        public:
            CTBL_ElementScope() {type = CTBL_ItemType::element_scope;}
        };

        class CTBL_Element : public CTBL_ElementItem{
        public:
            CTBL_Element() {type = CTBL_ItemType::element;}
            std::string id;
        };

        template<typename F>
        inline bool CTBL_Item::traverse(F&& func){
            if(func(*this))
                return true;
            switch(type){
                case CTBL_ItemType::element_definition: case CTBL_ItemType::element_template: case CTBL_ItemType::element_scope: case CTBL_ItemType::element:
                for(auto& c : static_cast<CTBL_StructuralItem*>(this)->children)
                    if(c->traverse(std::forward<F>(func)))
                        return true;
                break;
                default:
                    break;
            }
            return false;
        }

        template<typename F>
        inline bool CTBL_Item::traverse(const std::shared_ptr<CTBL_Item> item, F&& func){
            if(func(item))
                return true;

            switch(item->type){
                case CTBL_ItemType::element_definition: case CTBL_ItemType::element_template: case CTBL_ItemType::element_scope: case CTBL_ItemType::element:
                for(auto& c : static_cast<CTBL_StructuralItem*>(item.get())->children)
                    if(traverse(std::static_pointer_cast<CTBL_Item>(c), std::forward<F>(func)))
                        return true;
                break;
                default:
                    break;
            }
            return false;
        }

        inline const std::vector<std::string>& CTBL_ElementItem::get_inheritance_list_names() const{
            return inherits;
        }

        inline std::vector<std::shared_ptr<CTBL_ElementDefinition>> CTBL_ElementItem::get_inheritance_list() const{
            auto sc = scope.lock();
            std::vector<std::shared_ptr<CTBL_ElementDefinition>> result;
            for(auto& inh : inherits){
                auto inh_e = sc->find(inh);
                if(inh_e){
                    result.push_back(inh_e);
                } else {
                    throw std::runtime_error(std::string("CTBL element definition \"") + inh + std::string("\" does not exist"));
                }
            }
            return result;
        }

        std::vector<std::shared_ptr<CTBL_ElementDefinition>> CTBL_ElementItem::get_flat_inheritance_list() const{
            auto sc = scope.lock();
            std::vector<std::shared_ptr<CTBL_ElementDefinition>> result;
            for(auto& inh : inherits){
                auto inh_e = sc->find(inh);
                if(inh_e){
                    auto inh_list = inh_e->get_flat_inheritance_list();
                    result.insert(result.end(), inh_list.begin(), inh_list.end());
                    result.push_back(inh_e);
                } else {
                    throw std::runtime_error(std::string("CTBL element definition \"") + inh + std::string("\" does not exist"));
                }
            }
            return result;
        }
    }

    template<>
    struct CTBL_Attribute_Retriever<CTBL_Indirect::CTBL_Element>{
        std::tuple<std::vector<std::string>, const std::string&, const std::vector<std::string>&, std::unique_ptr<JsonValue>> get_attributes(const CTBL_Indirect::CTBL_Element& element, bool inheritance_list=true, bool index=true, bool properties=true){
            return {
                inheritance_list ? element.get_inheritance_list_names() : std::vector<std::string>(),
                element.id,
                element.index,
                properties ? element.properties.to_value() : std::unique_ptr<JsonValue>()
            };
        }
    };
}
#endif
