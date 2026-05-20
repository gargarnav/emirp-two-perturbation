#include "pfgw.h"
#include <stdexcept>
#include <algorithm>
#include <fstream>
#include <sstream>

PfgwWriter::PfgwWriter(const std::string& base) {
    p_file_.open(base + "_p.txt");
    rev_file_.open(base + "_rev.txt");
    meta_file_.open(base + "_meta.txt");
    if (!p_file_ || !rev_file_ || !meta_file_)
        throw std::runtime_error("Cannot open output files with base: " + base);

    meta_file_ << "# index\tn\tk\tm\ttemplate\n";
}

PfgwWriter::~PfgwWriter() {
    for (auto* f : {&p_file_, &rev_file_, &meta_file_})
        if (f->is_open()) f->close();
}

void PfgwWriter::write(int n, long k, int m,
                       const std::string& p_expr,
                       const std::string& rev_expr,
                       const std::string& label)
{
    std::lock_guard<std::mutex> lock(mtx_);
    p_file_   << p_expr   << "\n";
    rev_file_ << rev_expr << "\n";
    meta_file_ << count_ << "\t" << n << "\t" << k << "\t" << m
               << "\t" << label << "\n";
    ++count_;

    if (count_ % 100 == 0) {
        p_file_.flush();
        rev_file_.flush();
        meta_file_.flush();
    }
}

long long PfgwWriter::count() const {
    return count_;
}

std::vector<std::string> parse_pfgw_prp(const std::string& filepath) {
    std::ifstream f(filepath);
    if (!f.is_open())
        throw std::runtime_error("Cannot open PFGW output: " + filepath);

    std::vector<std::string> results;
    std::string line;
    while (std::getline(f, line)) {
        if (line.find("PRP") == std::string::npos) continue;

        auto pos = line.find(" is ");
        if (pos == std::string::npos) continue;
        std::string expr = line.substr(0, pos);

        while (!expr.empty() && expr.front() == ' ') expr.erase(0, 1);
        while (!expr.empty() && expr.back()  == ' ') expr.pop_back();
        results.push_back(expr);
    }
    return results;
}
