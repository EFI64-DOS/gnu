#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
set -e
mkdir /tmp/cxx-$$
cd /tmp/cxx-$$
cat > add.S <<'ASM'
.text
.globl add_bias
add_bias:
    leal BIAS(%rcx), %eax
    ret
ASM
cat > twice.s <<'ASM'
.text
.globl twice
twice:
    leal (%rcx,%rcx), %eax
    ret
ASM
cat > divide.c <<'C'
unsigned long long divide(unsigned long long divisor) {
    return (((unsigned __int128)1 << 64) + 2) / divisor;
}
C
cat > worker.cpp <<'CPP'
#include <stdexcept>
extern int live;
struct Guard {
    Guard() { ++live; }
    ~Guard() { --live; }
};
Guard global;
void work() {
    Guard local;
    throw std::runtime_error("cross-unit exception");
}
CPP
cat > main.cpp <<'CPP'
#include <iostream>
#include <string>
#include <typeinfo>
#include <vector>
extern "C" int twice(int), add_bias(int);
extern "C" unsigned long long divide(unsigned long long);
void work();
int live;
struct Base { virtual ~Base() = default; };
struct Derived : Base {};
bool derived(Base *p) {
    return dynamic_cast<Derived *>(p) && typeid(*p) == typeid(Derived);
}
int main() {
    Base a;
    Derived b;
    if (derived(&a) || !derived(&b)) return 1;
    std::vector<int> values{twice(20), add_bias(0)};
    if (values.at(0) + values.at(1) != 42) return 2;
    if (divide(3) != 6148914691236517206ULL) return 3;
    try { work(); }
    catch (const std::exception &e) {
        if (live != 1 || std::string(e.what()) != "cross-unit exception") return 4;
        std::cout << "PASS: libgcc, libstdc++, RTTI, unwind, assembly 42" << std::endl;
        return 0;
    }
    return 5;
}
CPP
echo "Building assembly and C"
gcc -DBIAS=2 -c add.S twice.s divide.c
echo "Building C++"
g++ -std=c++17 -O1 -c worker.cpp main.cpp
echo "Linking EDOS"
g++ main.o worker.o add.o twice.o divide.o -o project.exe
./project.exe
echo "Project exited successfully"
cat > extra.cpp <<'CPP'
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <thread>
#include <immintrin.h>

struct alignas(64) Data { double d; };
int main() {
    auto data = std::make_unique<Data>(Data{4});
    if (reinterpret_cast<uintptr_t>(data.get()) % alignof(Data)) return 1;
    std::map<std::string, int> m{{"a", 1}};
    std::thread t([&] {
        try { throw 10; }
        catch (int i) { m["a"] += i; }
    });
    t.join();
    std::ofstream("cpp.txt") << m.at("a") << std::endl;
    std::ifstream f("cpp.txt");
    int v = 0;
    if (!(f >> v) || v != 11 || std::filesystem::file_size("cpp.txt") != 3)
        return 2;
    char buf[32];
    auto result = std::to_chars(buf, buf + sizeof buf, data->d);
    if (result.ec != std::errc{} || buf[0] != '4') return 3;
    std::cout << "PASS: threads, alignment, files, charconv" << std::endl;
}
CPP
g++ -std=c++17 -pthread -O2 extra.cpp -o extra.exe
./extra.exe
