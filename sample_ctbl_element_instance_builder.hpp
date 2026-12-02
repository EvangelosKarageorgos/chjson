/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_BUILDER_HPP
#define CPPHJSON_SAMPLE_CTBL_ELEMENT_INSTANCE_BUILDER_HPP
#include "sample_ctbl_element_instance.hpp"
#include "cpphjson_ctbl.hpp"
#include <unordered_set>
#include <algorithm>
namespace cpphjson{

    template<typename ItemType>
    struct CTBL_Build_Processor_Items : public CPPHJSON_CTBL_Build_Processor_Items<
        CPPHJSON_CTBL_Item_Types<
            std::shared_ptr<ItemType>,
            std::shared_ptr<typename ItemType::element_definition_type>,
            std::shared_ptr<typename ItemType::element_template_type>,
            std::shared_ptr<typename ItemType::element_placeholder_type>,
            std::shared_ptr<typename ItemType::element_scope_type>,
            std::shared_ptr<typename ItemType::element_type>
        >,
        CJsonValue,
        decltype(typename ItemType::element_type().id),
        decltype(typename ItemType::element_type().index),
        std::vector<std::shared_ptr<ItemType>>,
        std::vector<std::shared_ptr<typename ItemType::element_definition_type>>,
        typename ItemType::element_template_type*
    > {
        typedef CJsonValue CJSON_Value_Type;

        typedef std::shared_ptr<ItemType> CTBL_Item_Type;
        typedef std::shared_ptr<typename ItemType::element_definition_type> CTBL_Element_Definition_Type;
        typedef std::shared_ptr<typename ItemType::element_template_type> CTBL_Element_Template_Type;
        typedef std::shared_ptr<typename ItemType::element_placeholder_type> CTBL_Element_Placeholder_Type;
        typedef std::shared_ptr<typename ItemType::element_scope_type> CTBL_Element_Scope_Type;
        typedef std::shared_ptr<typename ItemType::element_type> CTBL_Element_Type;

        typedef decltype(typename ItemType::element_type().id) CTBL_Element_Id_Type;
        typedef decltype(typename ItemType::element_type().index) CTBL_Item_Index_Type;
        typedef std::vector<CTBL_Item_Type> CTBL_Item_List_Type;
        typedef std::vector<CTBL_Element_Definition_Type> CTBL_Element_Definition_List;
        typedef typename ItemType::element_template_type* CTBL_Element_Template_Key_Type;


        /* get the type of an item */
        CPPHJSON_CTBL_ItemType get_item_type(const CTBL_Item_Type& item){
            switch(item->type){
            case CTBL_ItemType::element_definition:
                return CPPHJSON_CTBL_ItemType::element_definition;
            case CTBL_ItemType::element_template:
                return CPPHJSON_CTBL_ItemType::element_template;
            case CTBL_ItemType::element_placeholder:
                return CPPHJSON_CTBL_ItemType::element_placeholder;
            case CTBL_ItemType::element_scope:
                return CPPHJSON_CTBL_ItemType::element_scope;
            case CTBL_ItemType::element:
                return CPPHJSON_CTBL_ItemType::element;
            default:
                return CPPHJSON_CTBL_ItemType::element;
            }
        }

        /* cast generic item to specific item type */
        CTBL_Element_Definition_Type item_to_element_definition(const CTBL_Item_Type& item){
            return std::static_pointer_cast<typename std::decay<decltype(*CTBL_Element_Definition_Type())>::type>(item);
        }
        CTBL_Element_Template_Type item_to_element_template(const CTBL_Item_Type& item){
            return std::static_pointer_cast<typename std::decay<decltype(*CTBL_Element_Template_Type())>::type>(item);
        }
        CTBL_Element_Placeholder_Type item_to_element_placeholder(const CTBL_Item_Type& item){
            return std::static_pointer_cast<typename std::decay<decltype(*CTBL_Element_Placeholder_Type())>::type>(item);
        }
        CTBL_Element_Scope_Type item_to_element_scope(const CTBL_Item_Type& item){
            return std::static_pointer_cast<typename std::decay<decltype(*CTBL_Element_Scope_Type())>::type>(item);
        }
        CTBL_Element_Type item_to_element(const CTBL_Item_Type& item){
            return std::static_pointer_cast<typename std::decay<decltype(*CTBL_Element_Type())>::type>(item);
        }

        /* get ID */
        const CTBL_Element_Id_Type& get_element_id(const CTBL_Element_Type& element){
            return element->id;
        }

        /* get keyword index */
        const CTBL_Item_Index_Type& get_element_definition_index(const CTBL_Element_Definition_Type& element_definition){
            return element_definition->index;
        }
        const CTBL_Item_Index_Type& get_element_template_index(const CTBL_Element_Template_Type& element_template){
            return element_template->index;
        }
        const CTBL_Item_Index_Type& get_element_index(const CTBL_Element_Type& element){
            return element->index;
        }

        /* get CJSON properties */
        const CJSON_Value_Type& get_element_definition_properties(const CTBL_Element_Definition_Type& element_definition){
            return element_definition->properties;
        }
        const CJSON_Value_Type& get_element_template_properties(const CTBL_Element_Template_Type& element_template){
            return element_template->properties;
        }
        const CJSON_Value_Type& get_element_properties(const CTBL_Element_Type& element){
            return element->properties;
        }

        /* get item children */
        const CTBL_Item_List_Type& get_element_definition_children(const CTBL_Element_Definition_Type& element_definition){
            return element_definition->children;
        }
        const CTBL_Item_List_Type& get_element_template_children(const CTBL_Element_Template_Type& element_template){
            return element_template->children;
        }
        const CTBL_Item_List_Type& get_element_scope_children(const CTBL_Element_Scope_Type& element_scope){
            return element_scope->children;
        }
        const CTBL_Item_List_Type& get_element_children(const CTBL_Element_Type& element){
            return element->children;
        }

        /* get placeholders */
        bool element_template_has_placeholder(const CTBL_Element_Template_Type& element_template){
            return element_template->has_placeholder;
        }
        const CTBL_Placeholder& get_element_template_placeholder(const CTBL_Element_Template_Type& element_template){
            return element_template->placeholder;
        }
        const CTBL_Placeholder& get_element_placeholder_placeholder(const CTBL_Element_Placeholder_Type& element_placeholder){
            return element_placeholder->placeholder;
        }

        /* get inheritance list */
        CTBL_Element_Definition_List get_element_template_flat_inheritance_list(const CTBL_Element_Template_Type& element_template){
            return element_template->get_flat_inheritance_list();
        }
        CTBL_Element_Definition_List get_element_flat_inheritance_list(const CTBL_Element_Type& element){
            return element->get_flat_inheritance_list();
        }

        /* get element template unique identifier (usually a pointer) */
        CTBL_Element_Template_Key_Type get_element_template_key(const CTBL_Element_Template_Type& element_template){
            return &(*element_template);
        }
    };


    template<typename ItemType>
    struct CTBL_Build_Processor_Element_Instances : public CPPHJSON_CTBL_Build_Processor_Element_Instances<
        CPPHJSON_CTBL_Item_Types<
            std::shared_ptr<ItemType>,
            std::shared_ptr<typename ItemType::element_definition_type>,
            std::shared_ptr<typename ItemType::element_template_type>,
            std::shared_ptr<typename ItemType::element_placeholder_type>,
            std::shared_ptr<typename ItemType::element_scope_type>,
            std::shared_ptr<typename ItemType::element_type>
        >,
        std::shared_ptr<CTBL_Element_Instance<ItemType>>,
        std::vector<std::shared_ptr<CTBL_Element_Instance<ItemType>>>,
        decltype(CTBL_Element_Instance<ItemType>().id),
        std::unordered_map<typename ItemType::element_template_type*, std::shared_ptr<CTBL_Element_Instance<ItemType>>>
    > {
        typedef std::shared_ptr<ItemType> CTBL_Item_Type;
        typedef std::shared_ptr<typename ItemType::element_definition_type> CTBL_Element_Definition_Type;
        typedef std::shared_ptr<typename ItemType::element_template_type> CTBL_Element_Template_Type;
        typedef std::shared_ptr<typename ItemType::element_placeholder_type> CTBL_Element_Placeholder_Type;
        typedef std::shared_ptr<typename ItemType::element_scope_type> CTBL_Element_Scope_Type;
        typedef std::shared_ptr<typename ItemType::element_type> CTBL_Element_Type;

        typedef std::shared_ptr<CTBL_Element_Instance<ItemType>> CTBL_Element_Instance_Type;
        typedef std::vector<std::shared_ptr<CTBL_Element_Instance<ItemType>>> CTBL_Element_Instance_List_Type;
        typedef decltype(CTBL_Element_Instance<ItemType>().id) CTBL_Element_Instance_Id_Type;
        typedef std::unordered_map<typename ItemType::element_template_type*, std::shared_ptr<CTBL_Element_Instance<ItemType>>> CTBL_Template_Element_Prototypes_Type;

        void reset() {}

        /* create element_instance */
        CTBL_Element_Instance_Type create_element_instance(){
            return CTBL_Element_Instance_Type(new typename std::decay<decltype(*CTBL_Element_Instance_Type())>::type());
        }

        /* get and set element_instance id */
        const CTBL_Element_Instance_Id_Type& get_element_instance_id(const CTBL_Element_Instance_Type& element_instance){
            return element_instance->id;
        }
        void set_element_instance_id(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Instance_Id_Type& id){
            element_instance->id = id;
        }

        /* get and set element_instance children */
        const CTBL_Element_Instance_List_Type& get_element_instance_children(const CTBL_Element_Instance_Type& element_instance){
            return element_instance->children;
        }
        CTBL_Element_Instance_List_Type&& get_element_instance_children(CTBL_Element_Instance_Type&& element_instance){
            return std::move(element_instance->children);
        }
        void set_element_instance_children(CTBL_Element_Instance_Type& element_instance, CTBL_Element_Instance_List_Type&& children){
            element_instance->children = std::move(children);
            for(auto& c : element_instance->children)
                c->parent = element_instance;
        }

        /* manipulate source lists */
        void add_element_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Type& element){
            element_instance->sources.push_back(std::static_pointer_cast<typename CTBL_Item_Type::element_type::element_item_type>(element));
        }
        void add_element_template_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Template_Type& element_template){
            element_instance->sources.push_back(std::static_pointer_cast<typename CTBL_Item_Type::element_type::element_item_type>(element_template));
        }
        void add_element_definition_to_element_instance_sources(CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Definition_Type& element_definition){
            element_instance->sources.push_back(std::static_pointer_cast<typename CTBL_Item_Type::element_type::element_item_type>(element_definition));
        }
        void append_element_instance_sources(CTBL_Element_Instance_Type& result, const CTBL_Element_Instance_Type& source){
            result->sources.insert(result->sources.end(), source->sources.cbegin(), source->sources.cend());
        }
        void insert_to_start_element_instance_sources(CTBL_Element_Instance_Type& result, const CTBL_Element_Instance_Type& source){
            result->sources.insert(result->sources.begin(), source->sources.cbegin(), source->sources.cend());
        }

        void reverse_element_instance_list(CTBL_Element_Instance_List_Type& element_instance_list){
            std::reverse(element_instance_list.begin(), element_instance_list.end());
        }

        void add_element_instance_to_element_instance_list(CTBL_Element_Instance_List_Type& element_instance_list, CTBL_Element_Instance_Type&& element_instance){
            element_instance_list.push_back(std::move(element_instance));
        }
    };


    template<typename ItemType>
    struct CTBL_Build_Processor_Post_Processing : public CPPHJSON_CTBL_Build_Processor_Post_Processing<
        std::shared_ptr<CTBL_Element_Instance<ItemType>>,
        decltype(typename ItemType::element_type().id),
        decltype(CTBL_Element_Instance<ItemType>().id)
    >{
        typedef std::shared_ptr<CTBL_Element_Instance<ItemType>> CTBL_Element_Instance_Type;
        typedef decltype(typename ItemType::element_type().id) CTBL_Element_Id_Type;
        typedef decltype(CTBL_Element_Instance<ItemType>().id) CTBL_Element_Instance_Id_Type;

        void reset(){
            identified_element_instances.clear();
        }

        bool register_and_check_element_instance_id(const CTBL_Element_Instance_Type& element_instance, const CTBL_Element_Instance_Id_Type& id){
            auto insert_res = identified_element_instances.insert({id, element_instance});
            return std::get<1>(insert_res);
        }
        std::unordered_map<CTBL_Element_Instance_Id_Type, CTBL_Element_Instance_Type> identified_element_instances;

        bool handle_duplicate_element_id_error(const CTBL_Element_Id_Type& id){
            throw std::runtime_error(std::string("CTBL build error: element with id \"") + std::string(id) + std::string("\" was already instantiated"));
            return true;
        }

        bool handle_duplicate_element_instance_id_error(const CTBL_Element_Instance_Id_Type& id){
            throw std::runtime_error(std::string("CTBL build error: element with id \"") + std::string(id) + std::string("\" was already instantiated"));
            return true;
        }

        bool handle_missing_id_error(const CTBL_Element_Instance_Id_Type& id){
            throw std::runtime_error(std::string("CTBL build error: element with id \"") + std::string(id) + std::string("\" was not instantiated"));
            return true;
        }
    };

    namespace CTBL_Indirect{
        using CTBL_Element_Instance_Builder = CPPHJSON_CTBL_Element_Instance_Builder<
            CTBL_Build_Processor_Items<CTBL_Item>,
            CTBL_Build_Processor_Element_Instances<CTBL_Item>,
            CTBL_Build_Processor_Post_Processing<CTBL_Item>
        >;
    }

    namespace CTBL_Direct{
        using CTBL_Element_Instance_Builder = CPPHJSON_CTBL_Element_Instance_Builder<
            CTBL_Build_Processor_Items<CTBL_Item>,
            CTBL_Build_Processor_Element_Instances<CTBL_Item>,
            CTBL_Build_Processor_Post_Processing<CTBL_Item>
        >;
    }

}
#endif
