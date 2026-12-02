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


using namespace cpphjson;

#include <windows.h>

void json_all_tests();
void json_time_all_tests();
void JsonParser_Test();
void CJsonParser_Test();

void ctbl_indirect_no_validate_test();
void ctbl_indirect_validate_test();
void ctbl_indirect_full_test1();
void ctbl_indirect_full_test2();
void ctbl_indirect_full_test3();
void ctbl_indirect_full_test4();
void ctbl_indirect_full_test5();
void ctbl_indirect_full_test6();
void ctbl_indirect_full_test7();
void ctbl_direct_full_test();
void ctbl_direct_full_test_s();
void ctbl_direct_full_test_s2();
void ctbl_indirect_full_test_s1();

void ctbl_direct_context_test1();
void ctbl_indirect_context_test1();

void ctbl_nested_placeholders_test();

void CJson_Combiner_Test(const std::string& lhs_input, const std::string& rhs_input, const std::string& baseline_input);

int main()
{
    Sleep(100);
    //JsonParser_Test();
    //CJsonParser_Test();
    /*ctbl_indirect_no_validate_test();
    ctbl_indirect_validate_test();
    ctbl_indirect_full_test2();
    ctbl_indirect_full_test3();
    ctbl_indirect_full_test4();*/
    //ctbl_indirect_full_test5();
    //ctbl_indirect_full_test6();
    //ctbl_indirect_full_test7();
    //ctbl_direct_full_test();
    //ctbl_indirect_full_test_s1();
    //ctbl_direct_full_test_s();
    //ctbl_direct_full_test_s2();

    ctbl_indirect_context_test1();
    //ctbl_nested_placeholders_test();
    //return 0;

    //JsonParser_Test();
    //CJsonParser_Test();
    //json_time_all_tests();

    return 0;
}
