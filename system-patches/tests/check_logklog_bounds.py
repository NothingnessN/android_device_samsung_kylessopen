#!/usr/bin/env python3
"""Exercise the actual CM13 tag parser against a guard page. Host check only."""
import pathlib
import subprocess
import sys
import tempfile

source = pathlib.Path(sys.argv[1]).read_text()
block = source[source.index("    start = p;", source.index("int LogKlog::log(")):
               source.index("    // Suppress additional stutter in tag:")]
prefix = r'''
#include <cassert>
#include <cctype>
#include <cstring>
#include <strings.h>
#include <sys/mman.h>
#include <unistd.h>
#include <random>
#include <string>
template<int (*fn)(const char*,const char*,size_t)>
int fast(const char *a, const char *b, size_t n) { return fn(a,b,n); }
static void parse(const char *buf, size_t len) {
    const char *p=buf, *start;
'''
suffix = r'''
    assert(p >= buf && p <= buf+len);
    assert(etag-tag >= 0 && static_cast<size_t>(etag-tag) <= len);
}
int main() {
    const size_t page=sysconf(_SC_PAGESIZE);
    char *mem=static_cast<char*>(mmap(nullptr,page*2,PROT_READ|PROT_WRITE,
                                    MAP_ANONYMOUS|MAP_PRIVATE,-1,0));
    assert(mem!=MAP_FAILED);
    assert(mprotect(mem+page,page,PROT_NONE)==0);
    auto check=[&](const std::string &s) {
        char *buf=mem+page-s.size();
        memcpy(buf,s.data(),s.size());
        parse(buf,s.size());
    };
    // No trailing NUL: the parser receives an explicit length.
    for (const char *s : {"[", "foo [", "foo [bar", "[INFO]", "x", "foo f",
                         "foo foo", "abc a:", "abc abc:", "h_host h.0 : a",
                         "[INFO]foo: ok", "[BATT] driver: value"}) check(s);
    std::mt19937 rng(7560);
    const char chars[]="[] :._hostINFOabc123456789\t";
    for(int i=0;i<200000;i++) {
        std::string s; size_t n=1+rng()%255;
        for(size_t j=0;j<n;j++) s+=chars[rng()%(sizeof(chars)-1)];
        check(s);
    }
    munmap(mem,page*2);
}
'''
with tempfile.TemporaryDirectory(prefix="logklog-", dir="/tmp/opencode") as tmp:
    path = pathlib.Path(tmp)
    (path / "check.cpp").write_text(prefix + block + suffix)
    subprocess.run(["clang++", "-std=c++11", "-O1", "-g",
                    "-fsanitize=address,undefined", str(path / "check.cpp"),
                    "-o", str(path / "check")], check=True)
    subprocess.run([str(path / "check")], check=True)
print("PASS: actual tag parser, guard-page boundaries and 200000 generated lines")
