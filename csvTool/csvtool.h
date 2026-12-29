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

#pragma once

#define CSVTOOL_VERSION "v26.12.29"

#include <fstream>
#include <iostream>
#include <memory>            // For unique_ptr
#include <string>
#include <vector>
#include <sys/stat.h>
#include <cstring>          // For strchr()

namespace CsvTool {

// Build options (csvtool.h):
//  #define USE_IBUFFER             // Custon input buffer
//  #define BUFFER_ENTIRE_FILE      // Use with USE_IBUFFER to buffer entire input csv file
#define SUPPORT_QUOTED_VALUES

#ifdef USE_IBUFFER
// ===============================================================================================
// Custom buffered input stream.
class IBuffer {
  
    std::ifstream in;
#ifdef BUFFER_ENTIRE_FILE
    size_t BUFFER_SIZE = 0;
    std::unique_ptr<char[]> mAllocBuffer;
    char* mBuffer = nullptr;
#else
    static constexpr size_t BUFFER_SIZE = 1024 * 128;
    char mBuffer[BUFFER_SIZE]{};
#endif
    size_t inPos = BUFFER_SIZE;
    size_t inLen = BUFFER_SIZE;
    bool mEof = false;
    
public:
    IBuffer(const char* file, std::ios_base::openmode flags) {
        in.open(file, flags);
#ifdef BUFFER_ENTIRE_FILE
        struct stat stat_buf;
        int rc = stat(file, &stat_buf);
        if  (rc == 0 &&  stat_buf.st_size > 0) {
            BUFFER_SIZE = stat_buf.st_size;
            mAllocBuffer = std::unique_ptr<char[]>(new char[BUFFER_SIZE]);
            mBuffer = mAllocBuffer.get();
        }
#endif
    }
    bool is_open() const {
        return in.is_open();
    }
    void close() {
        in.close();
    }
    bool eof() {
        return mEof;
    }
    bool get(char& ch) {
        if (inPos < inLen) {
            ch = mBuffer[inPos++];
            return true;
        }
        if (in) {
            inPos = 0;
            inLen = (size_t)in.read(mBuffer, BUFFER_SIZE).gcount();
            if (inLen > 0) {
                ch = mBuffer[inPos++];
                return true;
            }
        }
        mEof = true;
        return false;
    }
};
typedef IBuffer CsvStream;
#else
typedef std::ifstream CsvStream;
#endif

typedef std::vector<std::string> CsvFields;
typedef CsvFields CsvRow;


// ===============================================================================================
// Split string into (comma-separated-values) parts
// Support fields spanning rows, quoted fields and escaped quotes.
class CsvParser
{
  public:
    char delim = ',';
    const char* quotes = "'\"";
    const char space = ' ';
    char inEOL = '\n';
    bool keepQuotes = false;
    char ignoreEOL = '\r';
    
  public:

    // Parse a CSV row from input stream, store in fields using field as working storage.
    // Fields are appended, so caller should clear fields between calls.
    // A blank line returns true with no fields added. Returns false at end of input.
    bool getRow(CsvStream& istream, std::string& field, CsvFields& fields)  {
        char ch = '\0';
        bool afterDelim = false;
        while (true) {
            field.clear();
            
            // Remove unwanted leading characters.
            bool got;
            while ((got = !!istream.get(ch)) && ch != delim && ch != inEOL
                    && (ch == space || ch == ignoreEOL));
            if (!got || ch == inEOL) {
                // Delimiter at end of row is followed by an empty field.
                if (afterDelim)
                    fields.push_back(field);
                return got || afterDelim;
            }
           
#ifdef SUPPORT_QUOTED_VALUES
            if (ch != '\0' && strchr(quotes, ch) != nullptr)  {
                // Handle quoted field.
                char quote = ch;
                bool addQuote = keepQuotes;
                do {
                    if (addQuote)
                        field.push_back(quote);
                    while (istream.get(ch) && ch != quote) {
                        field.push_back(ch);
                    }
                    addQuote = true;
                    // Handle escaped field.
                } while ((got = !!istream.get(ch)) && ch == quote);
                // Ignore anything between closing quote and delimiter.
                while (got && ch != delim && ch != inEOL)
                    got = !!istream.get(ch);
                if (keepQuotes)
                    field.push_back(quote);
            }
            else
#endif
            {
                do {
                    if (ch == delim || ch == inEOL) {
                        break;
                    } else if (ch != ignoreEOL) {
                        field.push_back(ch);
                    }
                } while ((got = !!istream.get(ch)));
            }
            fields.push_back(field);
            if (!got || ch == inEOL)
                return true;
            afterDelim = true;
        }
    }
};

} // namespace
