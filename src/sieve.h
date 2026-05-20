#pragma once
#include <vector>
#include <cstdint>
#include <cstddef>

constexpr int SIEVE_LIMIT = 1'000'000;

std::vector<uint32_t> small_primes();

uint64_t powmod(uint64_t base, uint64_t exp, uint64_t mod);

class Sieve {
public:
    explicit Sieve(int n);

    bool passes_single(long k, int m) const;
    bool passes_rev_single(long k, int m) const;
    bool passes_double(int a, int m1, int b, int m2) const;
    bool passes_rev_double(int a, int m1, int b, int m2) const;
    bool passes_asym(int A, long k, int m) const;
    bool passes_rev_asym(int A, long k, int m) const;

    int num_primes() const { return (int)primes_.size(); }

    void init_rolling(int e, std::vector<uint64_t>& out) const;

    void step_forward(std::vector<uint64_t>& tab) const;

    void step_backward(std::vector<uint64_t>& tab) const;

    bool passes_fast(long k, const std::vector<uint64_t>& pow10m) const;

    bool passes_rev_fast(long k, const std::vector<uint64_t>& pow10rev) const;

    int n() const { return n_; }

private:
    int n_;
    std::vector<uint32_t> primes_;
    std::vector<uint64_t> pow10_n_;   
    std::vector<uint64_t> inv10_;     

    uint64_t p10(int qi, int e) const;
};
