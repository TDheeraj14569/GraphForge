#pragma once

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace graphforge {

class TablePrinter {
public:
    static std::string print(const std::vector<std::string>& headers,
                             const std::vector<std::vector<std::string>>& rows) {
        std::vector<std::size_t> widths(headers.size(), 0);
        for (std::size_t i = 0; i < headers.size(); ++i) {
            widths[i] = headers[i].size();
        }
        for (std::size_t r = 0; r < rows.size(); ++r) {
            for (std::size_t c = 0; c < rows[r].size() && c < widths.size(); ++c) {
                widths[c] = std::max(widths[c], rows[r][c].size());
            }
        }

        std::ostringstream out;
        write_separator(out, widths);
        write_row(out, headers, widths);
        write_separator(out, widths);
        for (std::size_t r = 0; r < rows.size(); ++r) {
            write_row(out, rows[r], widths);
        }
        write_separator(out, widths);
        out << rows.size() << (rows.size() == 1 ? " row" : " rows");
        return out.str();
    }

private:
    static void write_separator(std::ostringstream& out, const std::vector<std::size_t>& widths) {
        out << '+';
        for (std::size_t i = 0; i < widths.size(); ++i) {
            out << std::string(widths[i] + 2, '-') << '+';
        }
        out << '\n';
    }

    static void write_row(std::ostringstream& out,
                          const std::vector<std::string>& row,
                          const std::vector<std::size_t>& widths) {
        out << '|';
        for (std::size_t i = 0; i < widths.size(); ++i) {
            std::string value = i < row.size() ? row[i] : "";
            out << ' ' << std::left << std::setw(static_cast<int>(widths[i])) << value << " |";
        }
        out << '\n';
    }
};

} // namespace graphforge

