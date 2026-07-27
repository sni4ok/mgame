/*
    author: Ilya Andronov <sni4ok@yandex.ru>
*/

#pragma once

#include "stdint.hpp"

template<typename f, typename s>
struct pair
{
    f first;
    s second;

    f begin() const
    {
        return first;
    }
    f end() const
    {
        return second;
    }
    static constexpr size_t tuple_size()
    {
        return 2;
    }
    template<unsigned i>
    auto& get()
    {
        if constexpr(i == 0)
            return first;
        else if constexpr(i == 1)
            return second;
        else
            static_assert(false && i > 1);
    }
    template<unsigned i>
    const auto& get() const
    {
        return const_cast<pair*>(this)->template get<i>();
    }
};

template<typename stream, typename f, typename s>
stream& operator<<(stream& str, const pair<f, s>& p)
{
    str << p.first << ',' << p.second;
    return str;
}

template<unsigned i, typename f, typename s>
const auto& get(const ::pair<f, s>& p)
{
    return p.template get<i>();
}

template<unsigned i, typename f, typename s>
auto& get(::pair<f, s>& p)
{
    return p.template get<i>();
}

template<typename type>
using pair2 = pair<type, type>;

