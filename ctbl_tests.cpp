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
#include "sample_cjson_value.hpp"
#include "sample_ctbl_parser_indirect_no_validate.hpp"
#include "sample_ctbl_parser_indirect_validate.hpp"
#include "sample_ctbl_parser.hpp"
#include "sample_ctbl_element_instance_builder.hpp"
#include "sample_ctbl_item_printer.hpp"
#include "sample_ctbl_element_instance_printer.hpp"
#include "sample_ctbl_context.hpp"


using namespace cpphjson;

static const char* text_segment_elements =
        "[[TEXT]][[TEXT_WS]][[TEXT_WM]][[TEXT_WE]][[TEXT_WSE]]"
        "[[TEXT_TS]][[TEXT_TM]][[TEXT_TE]][[TEXT_TSE]]"
        "[[TEXT_SPACE]]";

template<typename ScopeType, typename CTBL_ElementPrinter>
void inspect_scope(std::shared_ptr<ScopeType> scope){
    for(auto& e : scope->element_definitions){
        CTBL_ElementPrinter().print(*e.second);
        printf("\n");
    }
    for(auto& sc : scope->children){
        for(auto& e : sc->element_definitions){
            CTBL_ElementPrinter().print(*e.second);
            printf("\n");
        }
        printf("\n");
    }
}

void ctbl_indirect_no_validate_test(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    CTBLNoValidateParser parser;
    ArrayInputStream input(
        "[[i]][[tag]]{id:5} ([i]{key:'prop'}) [id1 | tag ? ind1] {l:[1, 2, 3, 4, 5, 6, 7, 8], t:true}("
            "[[t?ind2]] ([<1:3~>i] <!>)"
            "[t?ind3]"
            "[tag]{test:true} ([]{}[]{})"
            "(~ Hello World ~)"
        ")"
    );
    for(auto& c : parser.parse(input)){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_validate_test(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    CTBLValidateParser parser;
    auto scope_root = std::shared_ptr<CTBL_IdentifierScope>(new CTBL_IdentifierScope());
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, scope_root);
    ArrayInputStream input(
        "[[i]][[tag]]{id:5} ([i]{key:'prop'}) [id1 | tag ? ind1] {l:[1, 2, 3, 4, 5, 6, 7, 8], t:true}("
            "[[t?ind2]] ([<1:3~>i] <!>)"
            "[t?ind3]"
            "[tag]{test:true} ([]{}[]{})"
            "(~ Hello World ~)"
        ")"
    );
    for(auto& c : std::get<0>(parser.parse(input, res.second))){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("--------\n\n");;
}

void ctbl_indirect_full_test1(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, top_scope);
    ArrayInputStream input(
        "[[a?A]]{p1:1}[[b?B]]{p2:2}[[b:a:a]] [a]"
    );
    res = parser.parse(input, res.second);
    auto els = std::move(res.first);
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test2(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, top_scope);
    ArrayInputStream input(
        "[[tag]]{tag:true}"
        "[tag]([[a?A]][[b?B]][a][b][a]([a][b]([a]))[idt|tag][a]([a][b]([a]))[a][b][[a:a?NEW_A]])"
    );
    res = parser.parse(input, res.second);
    auto els = std::move(res.first);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");
    std::shared_ptr<CTBL_Item> elm;
    for(auto& c : els){
        if(CTBL_Item::traverse(c, [&elm](const std::shared_ptr<CTBL_Item> item){
            if(item->type == CTBL_ItemType::element){
                if(static_cast<CTBL_Element*>(item.get())->id == std::string("idt")){
                    elm = item;
                    return true;
                }
            }
            return false;
        })) break;
    }

    ArrayInputStream insert_before(
        "[[a?TA]][[tag]]{tag:false}[[b?TB]]"
    );
    parser.insert_before(els, elm, insert_before);

    ArrayInputStream insert_under(
        "[[a:a?UA]][[b?UB]][a][b]"
    );
    parser.append_under(std::dynamic_pointer_cast<CTBL_StructuralItem>(elm), insert_under);

    elm = *std::prev(elm->parent.lock()->children.end());

    ArrayInputStream insert_at_end(
        "[a?END]"
    );
    parser.insert_after(els, elm, insert_at_end);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test3(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
        "[]("
            "[[e1?E1]][[e2?E2]][[e3?E3]]"
            "[e1?O][e2?O][e3?O][e3?O]"
        ")"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");
    std::shared_ptr<CTBL_Item> elm;

    if(true){
        // elm is the e2 definition
        elm = static_cast<CTBL_StructuralItem*>(els[0].get())->children[1];

        ArrayInputStream insert_after(
            "[e2][[e2:e2?NEW]][e2]"
        );
        parser.insert_after(els, elm, insert_after);

        for(auto& c : els){
            CTBL_ElementPrinter().print(*c, sout);
            printf("\n");
        }
        printf("\n--NODE--\n");
        for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
            CTBL_ElementInstancePrinter().print(*instance, sout);
            printf("\n");
        }
    }

    if(true){
        // elm is the next-to-last element
        elm = static_cast<CTBL_StructuralItem*>(els[0].get())->children[static_cast<CTBL_StructuralItem*>(els[0].get())->children.size()-2];

        ArrayInputStream insert_before(
            "[[e3:e3?NEW]]"
        );
        parser.insert_after(els, elm, insert_before);

        for(auto& c : els){
            CTBL_ElementPrinter().print(*c, sout);
            printf("\n");
        }
        printf("\n--NODE--\n");
        for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
            CTBL_ElementInstancePrinter().print(*instance, sout);
            printf("\n");
        }
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test4(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
        "[[tag]]{tag:true}([[i]])"
        "[tag]( [idt|] )"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");
    std::shared_ptr<CTBL_Item> elm;
    for(auto& c : els){
        if(CTBL_Item::traverse(c, [&elm](const std::shared_ptr<CTBL_Item> item){
            if(item->type == CTBL_ItemType::element){
                if(static_cast<CTBL_Element*>(item.get())->id == std::string("idt")){
                    elm = item;
                    return true;
                }
            }
            return false;
        })) break;
    }

    ArrayInputStream insert_after_elm(
        "[?ELM]"
    );
    parser.insert_after(els, elm, insert_after_elm);

    ArrayInputStream insert_after_def(
        "[<1>?DEF]"
    );
    elm = static_cast<CTBL_StructuralItem*>(els[0].get())->children[0];
    parser.insert_after(els, elm, insert_after_def);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}


void ctbl_indirect_full_test5(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
        "[]("
            "[[ed1?ED1]]"
            "[[ed2?ED2]]"
            "[[ed1?ED1_2]]"
            "[ed1]("
                "[[ed2:ed2?ED2_2]]"
                "[ed2]"
                "[ed1?ED1_3]"
            ")"
        ")"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }

    printf("\n\n");
    std::shared_ptr<CTBL_Item> elm;
    elm = static_cast<CTBL_StructuralItem*>(els[0].get())->children[2];
    parser.remove(els, elm);

    ArrayInputStream replace_elm(
        "[[ed1:ed1?REPLACED]]"
    );
    elm = static_cast<CTBL_StructuralItem*>(static_cast<CTBL_StructuralItem*>(els[0].get())->children[2].get())->children[1];
    parser.replace(els, elm, replace_elm);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n");

    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test6(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
        "[]("
            "[[ed1?ED1]]"
            "[[ed2?ED2]]"
            "[[ed1?ED1_2]]"
            "[ed1]("
                "[[ed2:ed2?ED2_2]]"
                "[ed2]"
                "[ed1?ED1_3]"
            ")"
        ")"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);

    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }

    printf("\n\n");
    std::shared_ptr<CTBL_Item> elm;
    elm = static_cast<CTBL_StructuralItem*>(els[0].get())->children[3];
    ArrayInputStream insert_under_elm(
        "[[ed2:ed2?ED2_3]]"
        "[ed2][ed1]"
    );
    parser.replace_children(std::static_pointer_cast<CTBL_StructuralItem>(elm), insert_under_elm);

    ArrayInputStream insert_after_elm(
        "[ed2?after]"
    );

    parser.insert_after(els, std::static_pointer_cast<CTBL_StructuralItem>(elm), insert_after_elm);


    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n");

    printf("\n--NODE--\n");
    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test7(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, top_scope);
    auto snapshot = res.second->snapshot();
    ArrayInputStream input(
        "[[span?span]]"
        "[[section?section]]"
        "[[title?title]]"
        "[[br?br]]"
        "[[page?page]]("
            "[<1>section?header]{text:'DEFAULT_HEADER'} ([<2>]{text:'DEFAULT_SUBHEADER'})"
            "[title] ([<3>]{text:'DEFAULT_TITLE'} ([<>?sub]) )"
            "<4:5>"
            "[br]"
            "<~>"
            "[br]"
            "<-4:-3>"
            "[<~1>section?footer]{text:'DEFAULT_FOOTER'} ([<~2>]{text:'DEFAULT_SUBFOOTER'})"
        ")"
        "[page] ("
            "[]{text:'my_header'} ([?extra_child A])"
            "[]{text:'my_subheader'} ([?B])"
            "[]{text:'my_title'} ([?extra_child E])"
            "[span]{text:'FIRST'}"
            "[span]{text:'SECOND'}"
            "[span]{text:'THIRD'}"
            "(|"
                "[[span:span?SUBSCOPE]]"
                "[span]{text:'FOURTH'}"
                "[span]{text:'FIFTH'}"
            "|)"
            "[span]{text:'SIXTH'}"
            "[span]{text:'SEVENTH'}"
            "[span]{text:'EIGHTH'}"
            "[]{text:'my_subfooter'} ([?D])"
            "[]{text:'my_footer'} ([?extra_child C])"
        ")"
    );
    res = parser.parse(input, snapshot);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(std::move(*instance)), sout);
        printf("\n\n");
    }
    printf("--------\n\n");;
}


void ctbl_direct_full_test(){
    StdoutStream sout;
    using namespace CTBL_Direct;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, top_scope);
    auto snapshot = res.second->snapshot();
    ArrayInputStream input(
        "[[span?span]]"
        "[[section?section]]"
        "[[title?title]]"
        "[[br?br]]"
        "[[page?page]]("
            "[<1>section?header]{text:'DEFAULT_HEADER'} ([<2>]{text:'DEFAULT_SUBHEADER'})"
            "[title] ([<3>]{text:'DEFAULT_TITLE'} ([<>?sub]) )"
            "<4:5>"
            "[br]"
            "<~>"
            "[br]"
            "<-4:-3>"
            "[<~1>section?footer]{text:'DEFAULT_FOOTER'} ([<~2>]{text:'DEFAULT_SUBFOOTER'})"
        ")"
        "[page] ("
            "[]{text:'my_header'} ([?extra_child A])"
            "[]{text:'my_subheader'} ([?B])"
            "[]{text:'my_title'} ([?extra_child E])"
            "[span]{text:'FIRST'}"
            "[span]{text:'SECOND'}"
            "[span]{text:'THIRD'}"
            "(|"
                "[[span:span?SUBSCOPE]]"
                "[span]{text:'FOURTH'}"
                "[span]{text:'FIFTH'}"
            "|)"
            "[span]{text:'SIXTH'}"
            "[span]{text:'SEVENTH'}"
            "[span]{text:'EIGHTH'}"
            "[]{text:'my_subfooter'} ([?D])"
            "[]{text:'my_footer'} ([?extra_child C])"
        ")"
    );
    res = parser.parse(input, snapshot);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(const auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(std::move(*instance)), sout);
        printf("\n\n");
    }
    printf("--------\n\n");
}


void ctbl_direct_full_test_s(){
    StdoutStream sout;
    using namespace CTBL_Direct;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
       "[[tag]]([<>] {text1:'one'})"
       "[tag]([]{text2:'two'})"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_direct_full_test_s2(){
    StdoutStream sout;
    using namespace CTBL_Direct;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
       "[[tag]]([<2>]{text1:'one'} <>)"
       "[tag]([?E1][myid|]{text3:'three'}[?E2] [myid2|]{text4:'four'})"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n");
    }
    printf("--------\n\n");
}

void ctbl_indirect_full_test_s1(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input(
        "[[i?i1]][[tag]]"
        "[tag] ([i?EL1])"
    );
    auto res = parser.parse(input, top_scope);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(std::move(*instance)), sout);
        printf("\n\n");

    }
    printf("--------\n\n");
}

void ctbl_direct_context_test1(){
    StdoutStream sout;
    using namespace CTBL_Direct;

    CTBL_Context preamble;
    ArrayInputStream text_segments(
        "[[TEXT]][[TEXT_WS]][[TEXT_WM]][[TEXT_WE]][[TEXT_WSE]]"
        "[[TEXT_TS]][[TEXT_TM]][[TEXT_TE]][[TEXT_TSE]]"
        "[[TEXT_SPACE]]"
    );
    preamble.parse(text_segments);

    CTBL_Context context(preamble);

    ArrayInputStream input(
        "[[TEXT_SPACE:TEXT_SPACE]]{text:' '} [[TEXT_TM:TEXT_TM]] {text:'~'}"
        "[]((~ This is a neat pa~ra~graph ~))"
    );
    context.parse(input);
    for(auto& instance : context.element_instances){
        //CTBL_ElementInstancePrinter().print(*instance, sout);
        //printf("\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }

}

void ctbl_indirect_context_test1(){
    StdoutStream sout;
    using namespace CTBL_Indirect;
    CTBL_Context context;

    ArrayInputStream input(
        "[[i?i1]][[tag]]([?pre]<>[?mid]<>[?post])"
        "[tag] ([i?EL1] [i?EL2] [i?EL3] [i?EL4])"
    );
    context.parse(input);
    for(auto& instance : context.element_instances){
        //CTBL_ElementInstancePrinter().print(*instance, sout);
        //printf("\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }
    ArrayInputStream insert_input(
        "[i?EL99][[i:i?i2]]"
    );

    printf("\n-----------------------\n");

    CTBL_Modifications modifications;
    context.insert_after(modifications, *std::prev(context.element_instances[0]->children[2]->sources.end()), insert_input);
    //context.remove(modifications, static_cast<CTBL_StructuralItem*>(context.root_items[1].get())->children[3]);
    for(auto& c : context.root_items){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n-----------------------\n");
    for(auto& instance : context.element_instances){
        //CTBL_ElementInstancePrinter().print(*instance, sout);
        //printf("\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }
    printf("\n -- insertions --\n");
    for(auto& instance : modifications.element_instance_modifications.inserted_elements){
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }

    printf("\n -- modifications --\n");
    for(auto& instance : modifications.element_instance_modifications.modified_elements){
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }

    printf("\n -- deletions --\n");
    for(auto& instance : modifications.element_instance_modifications.deleted_elements){
        CTBL_NodePrinter().print(*CTBL_Node::build(*instance), sout);
        printf("\n");
    }

}

void ctbl_nested_placeholders_test(){
    StdoutStream sout;
    using namespace CTBL_Direct;
    auto top_scope = std::shared_ptr<CTBL_Scope>(new CTBL_Scope());
    CTBL_Parser parser;
    ArrayInputStream input_context(text_segment_elements);
    auto res = parser.parse(input_context, top_scope);
    auto snapshot = res.second->snapshot();
    ArrayInputStream input(
        "[[panel?panel]]("
            "[<>?ITEM]"
        ")"
        "[[multitab?multitab]]("
            "[<1>panel?PANEL]"
        ")"
        "[[panel:custompanel]]( [?I1][?I2] )"
        "[multitab]( [panel] ([?t1][?t2]) [?tab1] ([?child1]) [?tab2] ([?child2]))"
        /*"[[multitab?multitab]] {}("
            "[[multitab_panel]]("
                "[<>?tab-selector]{}(<!>)"
            ")"
            "[<1>multitab_panel] {}"
            "[<>?tab]{}"
        ")"
        "[multitab] ("
            "[] ([]{text:'tab 1'} []{text:'tab 2'})"
            //"[]{text:'TAB 1'} []{text:'tab 2'})"
            "[]{text:'TAB 1'} ([[label]] {sizing:{x:'fill', y:'self'}, align:{x:'fill', y:'start'}} [label]{text:'one'} [label]{text:'two'})"
            "[]{text:'TAB 2'}"
        ")"*/

    );
    res = parser.parse(input, snapshot);
    auto els = std::move(res.first);
    for(auto& c : els){
        CTBL_ElementPrinter().print(*c, sout);
        printf("\n");
    }
    printf("\n\n");

    for(const auto& instance : CTBL_Element_Instance_Builder().build_many(els)){
        CTBL_ElementInstancePrinter().print(*instance, sout);
        printf("\n\n");
        CTBL_NodePrinter().print(*CTBL_Node::build(std::move(*instance)), sout);
        printf("\n\n");
    }
    printf("--------\n\n");
}
