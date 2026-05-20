#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <mutex>

class PfgwWriter {
public:
    explicit PfgwWriter(const std::string& base_path);
    ~PfgwWriter();

    void write(int n, long k, int m,
               const std::string& p_expr,
               const std::string& rev_expr,
               const std::string& label);

    long long count() const;

private:
    std::mutex mtx_;
    std::ofstream p_file_;
    std::ofstream rev_file_;
    std::ofstream meta_file_;
    long long count_ = 0;
};

std::vector<std::string> parse_pfgw_prp(const std::string& filepath);
