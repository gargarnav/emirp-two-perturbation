#include "sieve.h"
#include <stdexcept>
#include <algorithm>

std::vector<uint32_t> small_primes() {
    std::vector<bool> is_prime(SIEVE_LIMIT, true);
    is_prime[0] = is_prime[1] = false;
    for (int i = 2; (long long)i * i < SIEVE_LIMIT; ++i)
        if (is_prime[i])
            for (int j = i * i; j < SIEVE_LIMIT; j += i)
                is_prime[j] = false;
    std::vector<uint32_t> primes;
    primes.reserve(80000);
    for (int i = 2; i < SIEVE_LIMIT; ++i)
        if (is_prime[i]) primes.push_back(i);
    return primes;
}

uint64_t powmod(uint64_t base, uint64_t exp, uint64_t mod) {
    if (mod == 1) return 0;
    uint64_t result = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) result = (__uint128_t)result * base % mod;
        base = (__uint128_t)base * base % mod;
        exp >>= 1;
    }
    return result;
}

static int digit_count(long k) {
    if (k <= 0) return 1;
    int d = 0;
    while (k > 0) { k /= 10; ++d; }
    return d;
}

Sieve::Sieve(int n) : n_(n) {
    primes_ = small_primes();
    int nq = (int)primes_.size();

    pow10_n_.resize(nq);
    inv10_.resize(nq, 0);

    for (int qi = 0; qi < nq; ++qi) {
        uint64_t q = primes_[qi];
        pow10_n_[qi] = powmod(10, n, q);

        if (q != 2 && q != 5)
            inv10_[qi] = powmod(10, q - 2, q);  
    }
}

uint64_t Sieve::p10(int qi, int e) const {
    return powmod(10, (uint64_t)e, primes_[qi]);
}

void Sieve::init_rolling(int e, std::vector<uint64_t>& out) const {
    int nq = (int)primes_.size();
    out.resize(nq);
    for (int qi = 0; qi < nq; ++qi)
        out[qi] = p10(qi, e);
}

void Sieve::step_forward(std::vector<uint64_t>& tab) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi)
        tab[qi] = (__uint128_t)tab[qi] * 10 % primes_[qi];
}

void Sieve::step_backward(std::vector<uint64_t>& tab) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi) {
        if (inv10_[qi] == 0) {

            tab[qi] = 0;
        } else {
            tab[qi] = (__uint128_t)tab[qi] * inv10_[qi] % primes_[qi];
        }
    }
}

bool Sieve::passes_fast(long k, const std::vector<uint64_t>& pow10m) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi) {
        uint64_t q = primes_[qi];
        uint64_t km = (uint64_t)(k % (long)q) * pow10m[qi] % q;

        uint64_t v = (pow10_n_[qi] + 2 * q - km - 1) % q;
        if (v == 0) return false;
    }
    return true;
}

bool Sieve::passes_rev_fast(long k, const std::vector<uint64_t>& pow10rev) const {
    return passes_fast(k, pow10rev);  
}

bool Sieve::passes_single(long k, int m) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi) {
        uint64_t q = primes_[qi];
        uint64_t km = (uint64_t)(k % (long)q) * p10(qi, m) % q;
        uint64_t v = (pow10_n_[qi] + 2 * q - km - 1) % q;
        if (v == 0) return false;
    }
    return true;
}

bool Sieve::passes_rev_single(long k, int m) const {
    int rev_m = n_ - m - digit_count(k);
    if (rev_m < 0 || rev_m >= n_) return true;
    return passes_single(k, rev_m);
}

bool Sieve::passes_double(int a, int m1, int b, int m2) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi) {
        uint64_t q = primes_[qi];
        uint64_t t1 = (uint64_t)a * p10(qi, m1) % q;
        uint64_t t2 = (uint64_t)b * p10(qi, m2) % q;
        uint64_t v = (pow10_n_[qi] + 3 * q - t1 - t2 - 1) % q;
        if (v == 0) return false;
    }
    return true;
}

bool Sieve::passes_rev_double(int a, int m1, int b, int m2) const {
    int rm1 = n_ - m1 - 1;
    int rm2 = n_ - m2 - 1;
    if (rm1 < 0 || rm2 < 0 || rm1 >= n_ || rm2 >= n_) return true;
    return passes_double(a, rm1, b, rm2);
}

bool Sieve::passes_asym(int A, long k, int m) const {
    int nq = (int)primes_.size();
    for (int qi = 0; qi < nq; ++qi) {
        uint64_t q = primes_[qi];
        uint64_t base = (uint64_t)(A % (int)q) * pow10_n_[qi] % q;
        uint64_t sub  = (uint64_t)(k % (long)q) * p10(qi, m) % q;
        uint64_t v = (base + 2 * q - sub - 1) % q;
        if (v == 0) return false;
    }
    return true;
}

bool Sieve::passes_rev_asym(int A, long k, int m) const {
    (void)A; (void)k; (void)m;
    return true;
}
