/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Evangelos Karageorgos */

#pragma once
#ifndef CPPHJSON_COMMON_HPP
#define CPPHJSON_COMMON_HPP
#include <stddef.h>
namespace cpphjson{
    class ArrayInputStream {
    public:
        ArrayInputStream(unsigned char* data, size_t size, bool owns_data) : m_data(data), m_data_size(size), m_index(0), m_owns_data(owns_data){};
        ArrayInputStream(unsigned char* data, size_t size) : m_data(data), m_data_size(size), m_index(0), m_owns_data(false){};
        ArrayInputStream(const char* str) : m_data((unsigned char*)(str)), m_data_size(strlen(str)), m_index(0), m_owns_data(false){};
        ~ArrayInputStream(){
            if(m_owns_data)
                delete [] m_data;
        };
        size_t read(unsigned char* data, size_t size) noexcept{
            size_t sz = m_index + size > m_data_size ? m_data_size - m_index : size;
            memcpy((void*)(data), (void*)(&(this->m_data[m_index])), sz);
            m_index += sz;
            return sz;
        }
        bool eof() const noexcept {
            return m_index == m_data_size;
        }
        size_t size() const noexcept {
            return m_data_size;
        }
        bool seek(size_t offset) noexcept {
            if(offset>m_data_size)
                return false;
            m_index = offset;
            return true;
        }
    private:
        unsigned char* m_data;
        size_t m_data_size;
        size_t m_index;
        bool m_owns_data;
    };

    class StdoutStream {
    public:
        size_t write(unsigned char* data, size_t size){
            if(size > 0 && !m_eof_sent){
                std::cout.write((char*)data, size);
                return size;
            } else {
                return 0;
            }
        };
        size_t write(const std::string& str){
            if(!m_eof_sent){
                std::cout.write(str.c_str(), str.size());
                return str.size();
            } else {
                return 0;
            }
        };
        size_t write(const char* str){
            if(!m_eof_sent){
                auto sz = strlen(str);
                std::cout.write(str, strlen(str));
                return sz;
            } else {
                return 0;
            }
        };
        size_t write(char c){
            if(!m_eof_sent){
                std::cout.write(&c, 1);
                return 1;
            } else {
                return 0;
            }
        };

        bool eof(){
            return m_eof_sent || std::cout.eof();
        };
        void send_eof(){
            m_eof_sent=true;
        };
    private:
        bool m_eof_sent=false;
    };



    /* CHJSON_Input_Buffer_Fill_Func implementation */
    inline size_t ArrayInputStream_Fill(void* array_input_stream_ptr, unsigned char * buffer, size_t n_bytes){
        ArrayInputStream* input_stream = static_cast<ArrayInputStream*>(array_input_stream_ptr);
        return input_stream->read(buffer, n_bytes);
    }

    /* CHJSON_Input_Buffer_Eof_Func implementation */
    inline int ArrayInputStreamFiller_EOF(void* array_input_stream_ptr){
        ArrayInputStream* input_stream = static_cast<ArrayInputStream*>(array_input_stream_ptr);
        if(input_stream->eof())
            return 1;
        else
            return 0;
    }
}
#endif
