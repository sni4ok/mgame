/*
    author: Ilya Andronov <sni4ok@yandex.ru>
*/

#pragma once

#include "mtime.hpp"
#include "decimal.hpp"
#include "print.hpp"
#include "type_traits.hpp"

struct uint_fix
{
    u64 value;
    u32 size;
    bool zeros;

    constexpr str_holder str() const
    {
        ASSERT(size)
        u64 v = value;
        u32 idx = size - 1;

        while(v > 9 && idx)
        {
            v /= 10;
            --idx;
        }

        if(zeros)
            return str_holder("0000000000000", idx);
        else
            return str_holder("             ", idx);
    }
};

template<u32 sz, bool zero = true>
struct uint_fixed : uint_fix
{
    uint_fixed(u64 value) : uint_fix({value, sz, zero})
    {
        static_assert(sz > 0 && sz <= 13, "out of range");
    }
};

template<typename stream>
stream& operator<<(stream& log, const uint_fix& v)
{
    log << v.str() << v.value;
    return log;
}

typedef uint_fixed<2> print2chars;

struct crc32
{
    u32 *crc_table, crc;

    crc32(u32 init);
    void process_bytes(char_cit p, u32 len);
    u32 checksum() const;
};

struct read_time
{
    char cur_date[10] = {};
    u64 cur_date_time;

    template<u32 frac_size>
    ttime_t parse_time(char_cit& it);
};

template<typename stream, typename decimal>
stream& operator<<(stream& s, decimal d)
    requires(is_decimal<decimal>)
{
    decltype(decimal::value) i = d.value / frac<decimal>();
    decltype(decimal::value) f = d.value % frac<decimal>();

    if(d.value < 0)
    {
        i = -i;
        if constexpr(!decimal::exponent)
        {
            if(i > 0)
                s << '-';
        }
        else
            s << '-';
        f = -f;
    }

    s << i;
    if constexpr(decimal::exponent)
        s << "." << uint_fixed<-decimal::exponent>(f);
    return s;
}

struct counting_iterator
{
    i64 value;

    counting_iterator(i64 value) : value(value)
    {
    }
    i64 operator-(counting_iterator r) const
    {
        return value - r.value;
    }
    counting_iterator& operator++()
    {
        ++value;
        return *this;
    }
    counting_iterator operator+(i64 v) const
    {
        return counting_iterator(value + v);
    }
    bool operator==(counting_iterator r) const
    {
        return value == r.value;
    }
    i64 operator*() const
    {
        return value;
    }
};

template<char, u32, bool, typename iterator, typename func>
struct __print
{
    iterator from, to;
    func f;
};

template<typename stream, char sep, u32 tab, bool no_end_sep, typename iterator, typename func>
stream& operator<<(stream& s, const __print<sep, tab, no_end_sep, iterator, func>& p)
{
    for(iterator it = p.from; it != p.to; ++it)
    {
        if constexpr(no_end_sep && sep)
        {
            if(it != p.from)
                s << sep;
        }

        if constexpr(tab)
        {
            static_assert(tab <= 10);
            s.write("          ", tab);
        }

        p.f(s, *it);
        if constexpr(!no_end_sep && sep)
            s << sep;
    }
    return s;
}

template<char sep = ',', u32 tab = 0, bool no_end_sep = true,
    typename iterator, typename func = print_default>
__print<sep, tab, no_end_sep, iterator, func>
print(iterator from, iterator to, func f = func())
{
    return {from, to, f};
}

template<char sep = ',', u32 tab = 0, typename cont, typename func = print_default>
auto print(const cont& c, func f = func())
{
    return print<sep, tab, true>(::begin(c), ::end(c), f);
}

template<char sep = '\n', u32 tab = 0, typename cont, typename func = print_default>
auto print_csv(const cont& c, func f = func())
{
    return print<sep, tab, false>(::begin(c), ::end(c), f);
}

extern const date cur_day_date;
str_holder cur_day_date_str();

template<typename stream>
stream& operator<<(stream& s, date d)
{
    if(d == cur_day_date)
        s << cur_day_date_str();
    else
        s << d.year << '-' << print2chars(d.month) << '-' << print2chars(d.day);
    return s;
}

template<typename stream>
stream& operator<<(stream& s, time_duration t)
{
    return s << print2chars(t.hours) << ':' << print2chars(t.minutes)
        << ':' << print2chars(t.seconds)
        << "." << uint_fixed<6>(t.nanos / 1000);
}

template<typename stream>
stream& operator<<(stream& s, time_parsed p)
{
    return s << p.date << ' ' << p.duration;
}

template<typename stream>
stream& operator<<(stream& s, ttime_t v)
{
    return s << parse_time(v);
}

str_holder itoa_hex(u8 ch);

inline auto print_binary(str_holder str)
{
    auto f = [](auto& s, char c)
    {
        s << itoa_hex((u8)c);
    };

    return print<' '>(str, f);
}

