/*
    author: Ilya Andronov <sni4ok@yandex.ru>
*/

#include "mfile.hpp"
#include "string.hpp"
#include "mstring.hpp"

#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>

#include <sys/stat.h>
#include <sys/file.h>

mfile::mfile(int hfile) : hfile(hfile)
{
}

mfile::mfile(char_cit file)
{
    hfile = ::open(file, O_RDONLY);
    if(hfile <= 0)
        throw_system_failure(es() % "open file " % _str_holder(file) % " error");
}

void mfile::swap(mfile& r)
{
    simple_swap(hfile, r.hfile);
}

u64 mfile::size() const
{
    struct stat st;
    if(::fstat(hfile, &st))
        throw_system_failure("fstat() error");
    return st.st_size;
}

void mfile::seekg(u64 pos)
{
    if(::lseek(hfile, pos, SEEK_SET) < 0)
        throw_system_failure("lseek() error");
}

void mfile::read(char_it ptr, u64 size)
{
    u64 read_bytes = 0;
    while(read_bytes != size)
    {
        ssize_t r = ::read(hfile, ptr + read_bytes, size - read_bytes);
        if(r <= 0)
            throw_system_failure(es() % "read() error, read_bytes: " % read_bytes % ", required: " % size);
        read_bytes += r;
    }
}

mfile::~mfile()
{
    if(hfile)
        ::close(hfile);
}

inline bool __read_file(int hfile, bool trunc, mvector<char>& buf, char_cit fname, bool can_empty)
{
    bool ret = false;
    u64 buf_size = buf.size();
    if(hfile > 0)
    {
        mfile f(hfile);
        u64 size = f.size();
        buf.resize(buf_size + size);
        f.read(buf.begin() + buf_size, size);
        ret = true;
        if(trunc && buf_size != buf.size())
        {
            if(ftruncate(hfile, 0))
                throw_system_failure(es() % "ftruncate file " % _str_holder(fname) % " error");
        }
    }
    if(!can_empty && buf_size == buf.size())
        throw mexception(es() % "read \"" % _str_holder(fname) % "\" error");
    return ret;
}

bool read_file(mvector<char>& buf, char_cit fname, bool can_empty)
{
    int hfile = ::open(fname, O_RDONLY);
    return __read_file(hfile, false, buf, fname, can_empty);
}

bool read_file_and_truncate(mvector<char>& buf, char_cit fname, bool can_empty)
{
    int hfile = ::open(fname, O_RDWR);
    if(flock(hfile, LOCK_EX))
        throw_system_failure(es() % "lock file " % _str_holder(fname) % " error");
    return __read_file(hfile, true, buf, fname, can_empty);
}

mvector<char> read_file(char_cit fname, bool can_empty)
{
    mvector<char> buf;
    read_file(buf, fname, can_empty);
    return buf;
}

void write_file(char_cit fname, char_cit buf, u64 size, bool trunc, u64 offset)
{
    int flags = O_CREAT | O_APPEND | O_RDWR;
    if(trunc)
        flags |= O_TRUNC;
    int hfile = ::open(fname, flags, S_IWRITE | S_IREAD | S_IRGRP | S_IWGRP);
    if(hfile <= 0)
        throw_system_failure(es() % "write_file open, " % _str_holder(fname));

    if(offset && lseek(hfile, offset, SEEK_SET) < 0)
        throw_system_failure(es() % "write_file lseek, " % _str_holder(fname));

    u64 write_bytes = 0;
    while(write_bytes != size)
    {
        ssize_t w = ::write(hfile, buf + write_bytes, size - write_bytes);
        if(w <= 0)
            break;
        write_bytes += w;
    }
    ::close(hfile);
    if(write_bytes != size)
        throw_system_failure(es() % "write_file, " % _str_holder(fname) % ", size: " % size);
}

bool get_file_stat(char_cit fname, struct stat& st)
{
    int hfile = ::open(fname, O_RDONLY);
    if(hfile < 0)
        return false;

    bool ret = !(::fstat(hfile, &st));
    ::close(hfile);

    if(!ret)
        throw_system_failure(es() % "fstat() error for " % _str_holder(fname));

    return ret;
}

bool is_file_exist(char_cit fname, u64* fsize)
{
    struct stat st;
    if(!get_file_stat(fname, st))
        return false;

    int ret = S_ISREG(st.st_mode);
    if(fsize && ret)
        *fsize = st.st_size;

    return ret;
}

u64 file_size(char_cit fname)
{
    return mfile(fname).size();
}

void remove_file(char_cit fname)
{
    if(unlink(fname))
        throw_system_failure(es() % "unlink file error, " % _str_holder(fname));
}

void rename_file(char_cit from, char_cit to)
{
    if(rename(from, to) == -1)
        throw_system_failure(es() % "rename_file error from " % _str_holder(from) % ", to " % _str_holder(to));
}

bool create_directory(char_cit fname)
{
    return !(mkdir(fname, 0777));
}

u32 create_directories(char_cit fname)
{
    mstring buf(_str_holder(fname));
    char_it it = (char_it)buf.c_str(), ie = buf.end();
    u32 ret = 0;
    while(it != ie)
    {
        it = find(it, ie, '/');
        if(it != ie)
        {
            *it = char();
            ret += create_directory(&buf[0]);
            *it = '/';
            ++it;
        }
    }
    ret += create_directory(&buf[0]);
    return ret;
}

bool is_directory(char_cit fname)
{
    struct stat st;
    bool ret = get_file_stat(fname, st);
    if(!ret)
        return false;

    return S_ISDIR(st.st_mode);
}

ttime_t get_file_mtime(char_cit fname)
{
    struct stat st;
    bool ret = get_file_stat(fname, st);
    if(!ret)
        throw_system_failure(es() % "fstat() error for " % _str_holder(fname));

    return {st.st_mtim.tv_sec * frac<ttime_t>() + st.st_mtim.tv_nsec};
}

