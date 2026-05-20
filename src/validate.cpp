#include <iostream>
#include <string>
#include "candidate_gen.h"

int main() {
    constexpr int N = 111956;
    constexpr int K = 7;
    constexpr int M = 53855;

    std::cout << "=== Emirp World Record Digit-String Validation ===\n";
    std::cout << "p  = 10^" << N << " - " << K << "*10^" << M << " - 1\n\n";

    std::string p_str   = build_single(N, K, M);
    std::string rev_str = build_rev_single(N, K, M);

    std::cout << "p  digits : " << p_str.size()   << " (expected " << N << ")\n";
    std::cout << "rp digits : " << rev_str.size() << " (expected " << N << ")\n";
    if ((int)p_str.size() != N || (int)rev_str.size() != N) {
        std::cerr << "FAIL: wrong digit count\n"; return 1;
    }

    std::cout << "p  first10: " << p_str.substr(0, 10)             << "...\n";
    std::cout << "rp first10: " << rev_str.substr(0, 10)           << "...\n";
    std::cout << "p  last10 : ..." << p_str.substr(N - 10)         << "\n";
    std::cout << "rp last10 : ..." << rev_str.substr(N - 10)       << "\n\n";

    char expected_hole = '2';
    char p_hole   = p_str[N - 1 - M];       
    char rev_hole = rev_str[N - 1 - (N - M - 1)]; 
    std::cout << "p  hole digit  (pos " << M       << " from LSB): "
              << p_hole   << " (expected " << expected_hole << ")\n";
    std::cout << "rp hole digit  (pos " << (N-M-1) << " from LSB): "
              << rev_hole << " (expected " << expected_hole << ")\n\n";

    if (p_hole != expected_hole || rev_hole != expected_hole) {
        std::cerr << "FAIL: wrong hole digit\n"; return 1;
    }

    std::string p_reversed = p_str;
    std::reverse(p_reversed.begin(), p_reversed.end());
    if (p_reversed != rev_str) {
        std::cerr << "FAIL: rev_str is not the reversal of p_str\n"; return 1;
    }
    std::cout << "Reversal check: rev(p_str) == rev_str  PASS\n\n";

    int rev_m = N - M - digit_count(K);
    std::cout << "rev_m = " << rev_m << " (expected 58100)\n\n";
    if (rev_m != 58100) { std::cerr << "FAIL: wrong rev_m\n"; return 1; }

    std::cout << "VALIDATION PASSED digit construction is correct.\n";
    std::cout << "Run PFGW to confirm primality:\n";
    std::cout << "  echo '10^111956-7*10^53855-1' | pfgw64 -f /dev/stdin\n";
    std::cout << "  echo '10^111956-7*10^58100-1' | pfgw64 -f /dev/stdin\n";
    return 0;
}
