//
// Read, Parse and Store CSV data.
//
// Created by Dennis Lang on 3-Jan-2020
//
// ---
// Copyright (C) 2019-2026 Dennis Lang (landenlabs@gmail.com)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "csvtool.h"

using namespace CsvTool;

// Build options (defines set in code or compile command):
//
// Default no special input buffer, use either USE_IBUFFER or one of these but not both:
//  #define USE_BIG_STACK_BUFFER    // 128K stack input buffer
//  #define USE_BIG_HEAP_BUFFER     // 128k heap input buffer
//
// Build options (csvtool.h):
//  #define USE_IBUFFER             // Custon input buffer
//  #define BUFFER_ENTIRE_FILE      // Use with USE_IBUFFER to buffer entire input csv file

typedef std::vector<CsvRow> CsvTable;

// ===============================================================================================
// Replace control characters so a field always displays on a single line.
static std::string printable(const std::string& field) {
    std::string out;
    out.reserve(field.size());
    for (char ch : field) {
        switch (ch) {
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                out += ((unsigned char)ch < ' ' || ch == 0x7f) ? '?' : ch;
        }
    }
    return out;
}

// Display width, counts UTF-8 characters by ignoring continuation bytes.
static size_t displayWidth(const std::string& str) {
    return (size_t)std::count_if(str.begin(), str.end(),
            [](char ch) { return ((unsigned char)ch & 0xC0) != 0x80; });
}

// Display rows in aligned columns, optionally underline first row.
static void printTable(CsvTable& table, bool header) {
    std::vector<size_t> widths;
    for (auto& row : table) {
        if (row.size() > widths.size())
            widths.resize(row.size(), 0);
        for (size_t col = 0; col < row.size(); col++) {
            row[col] = printable(row[col]);
            widths[col] = std::max(widths[col], displayWidth(row[col]));
        }
    }

    for (const auto& row : table) {
        for (size_t col = 0; col < row.size(); col++) {
            if (col != 0)
                std::cout << " | ";
            std::cout << row[col];
            if (col + 1 < row.size())
                std::cout << std::string(widths[col] - displayWidth(row[col]), ' ');
        }
        std::cout << '\n';
        if (header) {
            for (size_t col = 0; col < widths.size(); col++)
                std::cout << (col != 0 ? "-+-" : "") << std::string(widths[col], '-');
            std::cout << '\n';
            header = false;
        }
    }
}

// ===============================================================================================
static void usage(std::ostream& out) {
    out << "csvTool " CSVTOOL_VERSION " - parse a CSV file and display it as a table\n"
        "Copyright (c) 2019-2026 Dennis Lang, LanDen Labs. Apache License 2.0\n"
        "\n"
        "Usage: csvTool [options] file.csv\n"
        "\n"
        "  -d, --delim <char>   Field delimiter, default is comma. Use \\t or tab for a tab\n"
        "  -H, --header         Underline first row as column headers\n"
        "  -c, --count          Display only the number of rows\n"
        "  -k, --keep-quotes    Keep quotes around quoted fields\n"
        "      --cr             Rows end with CR, default is LF or CRLF\n"
        "  -h, --help           Display this help\n"
        "      --version        Display version\n";
}

static int usageError(const std::string& msg) {
    std::cerr << "csvTool: " << msg << "\n\n";
    usage(std::cerr);
    return 2;
}

// ===============================================================================================
int main(int argc, const char *argv[])
{
    CsvParser csvParser;
    const char* file = nullptr;
    bool header = false;
    bool countOnly = false;

    for (int idx = 1; idx < argc; idx++) {
        const std::string arg = argv[idx];
        if (arg == "-h" || arg == "--help") {
            usage(std::cout);
            return 0;
        } else if (arg == "--version") {
            std::cout << CSVTOOL_VERSION << '\n';
            return 0;
        } else if (arg == "-H" || arg == "--header") {
            header = true;
        } else if (arg == "-c" || arg == "--count") {
            countOnly = true;
        } else if (arg == "-k" || arg == "--keep-quotes") {
            csvParser.keepQuotes = true;
        } else if (arg == "--cr") {
            csvParser.inEOL = '\r';
        } else if (arg == "-d" || arg == "--delim") {
            if (++idx >= argc)
                return usageError(arg + " needs a value");
            const std::string value = argv[idx];
            if (value == "\\t" || value == "tab")
                csvParser.delim = '\t';
            else if (value.size() == 1)
                csvParser.delim = value[0];
            else
                return usageError("delimiter must be a single character: " + value);
        } else if (arg.size() > 1 && arg[0] == '-') {
            return usageError("unknown option: " + arg);
        } else if (file != nullptr) {
            return usageError("only one file can be displayed");
        } else {
            file = argv[idx];
        }
    }
    if (file == nullptr)
        return usageError("missing file name");

    CsvStream inFS(file, std::ifstream::binary);
    if (!inFS.is_open()) {
        std::cerr << "csvTool: unable to open " << file << '\n';
        return 1;
    }

    // Optional input buffering hacks
#ifdef USE_BIG_STACK_BUFFER
    static constexpr int BUFFER_SIZE = 1024 * 128;
    char bigBuffer[BUFFER_SIZE];
    inFS.rdbuf()->pubsetbuf(bigBuffer, BUFFER_SIZE);
#endif
#ifdef USE_BIG_HEAP_BUFFER
    static constexpr int BUFFER_SIZE = 1024 * 128;
    std::vector<char> bigBuffer(BUFFER_SIZE);
    inFS.rdbuf()->pubsetbuf(&bigBuffer[0], BUFFER_SIZE);
#endif

    std::string field;    // Reuse for better memory performance.
    CsvRow csvRow;
    CsvTable csvTable;
    size_t rowCount = 0;
    while (csvParser.getRow(inFS, field, csvRow))  {
        rowCount++;
        if (!countOnly) {
            CsvRow nextRow;
            nextRow.reserve(csvRow.size());
            nextRow.swap(csvRow);
            csvTable.push_back(std::move(nextRow));
        }
        csvRow.clear();
    }
    inFS.close();

    if (countOnly) {
        std::cout << rowCount << '\n';
        return 0;
    }

#ifdef _WIN32
    // Fields are assumed to be UTF-8, restore console code page when done.
    const UINT oldCodePage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif
    printTable(csvTable, header);
    std::cout.flush();
#ifdef _WIN32
    if (oldCodePage != 0)
        SetConsoleOutputCP(oldCodePage);
#endif
    return 0;
}
