/*
   author: Ilya Andronov <sni4ok@yandex.ru>
*/

#pragma once

#include "../../evie/string.hpp"

#include <zlib.h>

template<typename alloc>
voidpf zlib_alloc_func(voidpf ze, uInt items, uInt size)
{
    return ((alloc*)(ze))->alloc(items, size);
}

void zlib_free_func(voidpf, voidpf)
{
}

struct zlib_alloc
{
    mvector<char> buf;
    u32 allocated;

    zlib_alloc() : buf(4 * 1024 * 1024), allocated()
    {
    }
    void* alloc(uInt items, uInt size)
    {
        u32 req = items * size;
        if(allocated + req > buf.size()) [[unlikely]]
            throw str_exception("zlibe::alloc, bad alloc");
        char_it ret = &buf[allocated];
        allocated += req;
        return (void*)ret;
    }
    void decompress_pre()
    {
        allocated = 0;
    }
};

struct zlib : zlib_alloc
{
    mvector<char> dest;
    z_stream strm;

    zlib() : dest(1024 * 1024), strm()
    {
        strm.zalloc = zlib_alloc_func<zlib_alloc>;
        strm.zfree = zlib_free_func;
        strm.opaque = this;
    }
    str_holder __decompress(char_it __dest, u64 __dest_size, char_cit p, u64 size)
    {
        decompress_pre();

        u64 isz = size;
        u64 osz = __dest_size;
        static const u32 max_sz = limits<u32>::max;

        strm.next_in = (Bytef*)p;

        auto set_avail_in = [&]()
        {
            strm.avail_in = min<u64>(max_sz, isz);
            isz -= strm.avail_in;
        };
        set_avail_in();

        strm.next_out = (Bytef*)(__dest);

        auto set_avail_out = [&]()
        {
            strm.avail_out = min<u64>(max_sz, osz);
            osz -= strm.avail_out;
        };
        set_avail_out();

        int err = inflateInit2(&strm, MAX_WBITS + 16);
        if(err != Z_OK) [[unlikely]]
            throw str_exception("inflateInit2 error");
        
rep:
        err = inflate(&strm, Z_SYNC_FLUSH);
        if(err == Z_STREAM_END)
            return str_holder(__dest, strm.total_out);

        if(err == Z_OK)
        {
            if(!strm.avail_in)
                set_avail_in();
            if(!strm.avail_out)
                set_avail_out();
            goto rep;
        }

        throw mexception(es() % "zlib::inflate error for size: " % size);
    }
    str_holder decompress(char_cit p, u64 size)
    {
        return __decompress(dest.begin(), dest.size(), p, size);
    }
};

