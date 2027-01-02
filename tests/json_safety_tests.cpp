#include "json.h"
#include <iostream>
#include <stdexcept>
#include <string>

static void check(bool value,const char* message) {
    if(!value) throw std::runtime_error(message);
}
static void rejects(const std::string& text) {
    try { (void)json::Parse(text); }
    catch(const std::runtime_error&) { return; }
    throw std::runtime_error("Malformed JSON accepted");
}
int main() {
    try {
        check(json::Parse("42").i32()==42,"Integer");
        check(json::Parse("2147483648").i32(73)==73,"int upper bound");
        check(json::Parse("-2147483649").i32(73)==73,"int lower bound");
        check(json::Parse("9223372036854775808").i64(73)==73,"int64 upper bound");
        check(json::Parse("-9223372036854775808").i64()==INT64_MIN,"int64 minimum");
        check(json::Parse("1e999").i64(73)==73,"overflowing exponent");
        check(json::Parse("Infinity").i32(73)==73,"legacy decoded non-finite field");
        check(json::Parse(R"("\uD83D\uDE80")").str()=="\xf0\x9f\x9a\x80","Unicode surrogate pair");
        check(json::Parse(json::Quote("test\n\t\"\\")).str()=="test\n\t\"\\","Escaped round trip");
        rejects(R"("\uXXXX")");
        rejects(R"("\uD800\u0041")");
        rejects(R"("\uDC00")");
        rejects(R"("\z")");
        rejects("\"line\nfeed\"");
        auto deep=std::string(140,'[')+"0"+std::string(140,']');
        rejects(deep);
        auto normal=std::string(12,'[')+"0"+std::string(12,']');
        check(json::Parse(normal).isArr(),"Normal nested array");
        std::cout<<"JSON safety tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n";
        return 1;
    }
}
