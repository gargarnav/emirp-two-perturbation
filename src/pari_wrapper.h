#pragma once
#include <string>
#include <mutex>

void pari_global_init();

void pari_thread_start();
void pari_thread_stop();

enum class PrimalityResult { COMPOSITE, PRP, PRIME };

PrimalityResult fermat_prp(const std::string& num_str);

PrimalityResult miller_rabin(const std::string& num_str, int rounds = 1);

PrimalityResult proven_prime(const std::string& num_str, std::mutex& proof_mutex);
