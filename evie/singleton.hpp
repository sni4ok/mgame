/*
    author: Ilya Andronov <sni4ok@yandex.ru>
*/

#pragma once

#include "assert.hpp"

template<typename base, bool reinit_en = true>
class stack_singleton
{
    static base*& __get()
    {
        static base* value = 0;
        return value;
    }
    stack_singleton(const stack_singleton&) = delete;

public:
    static void set_instance(base* instance)
    {
        ASSERT((!__get() || __get() == instance) && "singleton already initialized")
        __get() = instance;
    }
    static base& instance()
    {
        return *__get();
    }
    stack_singleton()
    {
        set_instance(static_cast<base*>(this));
    }
    ~stack_singleton()
    {
        if constexpr(reinit_en)
            __get() = 0;
        else
            __get() = (base*)1;
    }
};

