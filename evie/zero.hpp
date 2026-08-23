/*
    author: Ilya Andronov <sni4ok@yandex.ru>
*/

#pragma once

struct zero_t
{
    template<typename type>
    constexpr operator type() const
    {
        return type();
    }
};

static constexpr zero_t z;

template<typename type>
constexpr bool operator<(type l, zero_t)
{
    return l < type();
}

template<typename type>
constexpr bool operator>(type l, zero_t)
{
    return l > type();
}

template<typename type>
constexpr bool operator<=(type l, zero_t)
{
    return l <= type();
}

template<typename type>
constexpr bool operator>=(type l, zero_t)
{
    return l >= type();
}

