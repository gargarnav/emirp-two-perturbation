#include "candidate_gen.h"
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cstring>

int digit_count(long k) {
    if (k <= 0) return 1;
    int d = 0;
    while (k > 0) { k /= 10; ++d; }
    return d;
}

static std::string repeat(char ch, int count) {
    if (count <= 0) return "";
    return std::string(count, ch);
}

static std::string build_repunit_minus(int n, long k, int m) {
    int lk = digit_count(k);
    if (m + lk > n) throw std::invalid_argument("m + len(k) > n");

    long mid_val = 1;
    for (int i = 0; i < lk; ++i) mid_val *= 10;
    mid_val = mid_val - 1 - k;

    std::string mid = std::to_string(mid_val);
    while ((int)mid.size() < lk) mid = "0" + mid;

    return repeat('9', n - m - lk) + mid + repeat('9', m);
}

std::string build_single(int n, long k, int m) {
    return build_repunit_minus(n, k, m);
}

std::string build_rev_single(int n, long k, int m) {
    int rev_m = n - m - digit_count(k);
    return build_repunit_minus(n, k, rev_m);
}

std::string build_double(int n, int a, int m1, int b, int m2) {
    if (m1 == m2) throw std::invalid_argument("m1 == m2");
    if (m1 < m2) { std::swap(a, b); std::swap(m1, m2); }  

    std::string s(n, '9');

    s[n - 1 - m1] = (char)('0' + 9 - a);
    s[n - 1 - m2] = (char)('0' + 9 - b);
    return s;
}

std::string build_rev_double(int n, int a, int m1, int b, int m2) {

    int rm1 = n - m1 - 1;
    int rm2 = n - m2 - 1;
    return build_double(n, a, rm1, b, rm2);
}

std::string build_asym(int A, int n, long k, int m) {

    std::ostringstream oss;
    oss << A << "*10^" << n << " - " << k << "*10^" << m << " - 1";
    return oss.str();
}

std::string build_rev_asym(int A, int n, long k, int m) {

    int lk = digit_count(k);
    long mid_val = 1;
    for (int i = 0; i < lk; ++i) mid_val *= 10;
    mid_val = mid_val - 1 - k;
    std::string mid = std::to_string(mid_val);
    while ((int)mid.size() < lk) mid = "0" + mid;

    std::string p_digits = std::to_string(A - 1)
                         + repeat('9', n - m - lk)
                         + mid
                         + repeat('9', m);

    std::string rev_digits = p_digits;
    std::reverse(rev_digits.begin(), rev_digits.end());
    return rev_digits;  
}
