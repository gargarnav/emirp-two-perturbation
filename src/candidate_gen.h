#pragma once
#include <string>
#include <functional>

enum class SearchMode { SINGLE, DOUBLE, ASYM };

struct Candidate {
    std::string p_str;       
    std::string rev_str;     
    std::string label;       
    int n;
    int digits;              
};

int digit_count(long k);

std::string build_single(int n, long k, int m);

std::string build_rev_single(int n, long k, int m);

std::string build_double(int n, int a, int m1, int b, int m2);

std::string build_rev_double(int n, int a, int m1, int b, int m2);

std::string build_asym(int A, int n, long k, int m);

std::string build_rev_asym(int A, int n, long k, int m);
