csvTool

### C++ CSV Parser and Table Display <!-- VERSION -->v26.12.29 - <!-- DATE -->29-Dec-2026

Visit the [LanDen Labs website](https://landenlabs.com) for more programs.

## Author / credits
![LanDen Labs](screens/landenlabs.webp)

Author:
  Dennis Lang 2019-2026
  https://landenlabs.com

## Description

csvTool is a command line program which reads a CSV (comma separated values) file and displays it
as a table with aligned columns. It can also just count the rows.

The parser is a small, fast, single header file, [csvtool.h](csvTool/csvtool.h), which you can use in your own C++11 programs.
See [CSV Parser](#csv).

### Features include:
 * Display a CSV file as an aligned table, optionally with an underlined header row
 * Custom field delimiter, such as tab or semicolon
 * LF, CRLF or CR line endings
 * Quoted fields, using single or double quotes
 * Escaped (doubled) quotes inside quoted fields
 * Quoted fields which span multiple lines
 * UTF-8 text

## Usage

```
csvTool [options] file.csv
```

| Option | Description |
|--|--|
| `-d`, `--delim <char>` | Field delimiter, a single character. Default is comma. Use `\t` or `tab` for a tab |
| `-H`, `--header` | Underline first row as column headers |
| `-c`, `--count` | Display only the number of rows |
| `-k`, `--keep-quotes` | Keep quotes around quoted fields |
| `--cr` | Rows end with CR. Default is LF or CRLF |
| `-h`, `--help` | Display help |
| `--version` | Display version |

Exit code is 0 for success, 1 if the file cannot be opened and 2 for invalid options.

### Examples

Display with column headers:
```
csvTool --header data/comma_in_quotes.csv

first | last | address     | city        | zip
------+------+-------------+-------------+------
John  | Doe  | 120 any st. | Anytown, WW | 08123
```

Semicolon delimiter (quote it, because `;` is special to most shells):
```
csvTool -d ";" data/delimiter.csv

a | b | c
1 | 2 | 3
4 | 5 | ,
```

Count rows:
```
csvTool --count data/test1.csv

110
```

### Notes
 * Line breaks and tabs inside a field are displayed as `\n`, `\r` and `\t`, so each row stays on one line.
 * Columns containing wide characters, such as Chinese or emoji, may not line up.
 * A field starting with an apostrophe is treated as a quoted field.

## Build

With CMake (Windows, macOS, Linux):
```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```
`ctest --test-dir` needs CMake 3.20 or newer, otherwise run `ctest -C Release` inside the build directory.

Or with make:
```
cd csvTool
make
make test
```

<a name="csv"></a>  
## CSV Parser 
  
  Example usage to read, parse and store CSV table.
  
  [![Build status](https://travis-ci.org/landenlabs/csvTool.svg?branch=master)](https://travis-ci.org/landenlabs/csvTool)
  
```cpp
#include "csvtool.h"
using namespace CsvTool;

int main(int argc, const char *argv[])
{
    std::string field;    // Reuse for better memory performance.
    typedef std::vector<CsvRow> CsvTable;
    CsvTable csvTable;
    CsvRow csvRow;
    CsvParser csvParser;
    
    // Read and Parse CSV
    CsvStream inFS(argv[1], std::ifstream::binary);
    while (csvParser.getRow(inFS, field, csvRow))  {
        CsvRow nextRow;
        nextRow.reserve(csvRow.capacity());
        nextRow.swap(csvRow);
        csvTable.push_back(std::move(nextRow));
        csvRow.clear();
    }
    inFS.close();
    
    // Dump out CSV table
    for (auto &row: csvTable) {
        bool sep = false;
        for (auto &col: row) {
            if (sep) std::cout << ",";
            std::cout << col;
            sep = true;
        }
        std::cout << std::endl;
    }
    return 0;
}
```

Alternate version to read header and then rows.
```cpp
int readCsvHeaderThenRows(int argc, const char *argv[])
{
    std::string field;    // Reuse for better memory performance.
    typedef std::vector<CsvRow> CsvTable;
    CsvTable csvTable;
    CsvRow csvHeader;
    CsvRow csvRow;
    CsvParser csvParser;

    CsvStream inFS(argv[1], std::ifstream::binary);
    if (csvParser.getRow(inFS, field, csvHeader))  {
        while (csvParser.getRow(inFS, field, csvRow))  {
            CsvRow nextRow;
            nextRow.reserve(csvRow.capacity());
            nextRow.swap(csvRow);
            csvTable.push_back(std::move(nextRow));
            csvRow.clear();
        }
    }

    inFS.close();
    return 0;
}

```


The CSV parser  adjustments:
```cpp
    char delim = ',';             // field delimiters
    const char* quotes = "'\"";   // quoting characters
    char inEOL = '\n';            // input End-Of-Line character
    bool keepQuotes = false;	  // keep quotes in parsed fields
    char ignoreEOL = '\r';        // Ignore End-Of-Line character
```

Example adjusting the parser:
```cpp
    CsvParser csvParser;
    csvParser.keepQuotes = true;
    csvParser.delim = '\t';
    
    while (csvParser.getRow(inFS, field, csvRow))  {
       . . . 
    } 
```

[To Top](#csv)  


### CSV Compare to other parsers

***Lines of code***
 
|Author| Lines of code |
|--|--|
| [Dennis csvTool](https://github.com/landenlabs/csvTool) | 60  |
| [Dennis csvTool](https://github.com/landenlabs/csvTool) | 100 with custom IBuffer  |
|[AriaFallah csvParser](https://github.com/AriaFallah/csv-parser)|331|
|[Chris Welshman/cwcsv](https://github.com/cwzx/cwcsv) | ~340 (6 files)|

[To Top](#csv)  

### CSV Performance

These measurements were made with v20.01.06, which only counted rows. Use `--count` for the same behavior.

Comparing performance of CsvTool and AriaFallah's parser:

**Compare compiled code size**

clang++ -std=c++11 csvtool.cpp -o csvtool
clang++ -std=c++11 -O2 csvtool.cpp -o csvtoolO2

     72,688  csvTool     ; Default compilation
     29,916  csvToolO2   ; Optimized

[AriaFallah csv parser](https://github.com/AriaFallah/csv-parser)

     79,076  csvparser     ; AriaFallah's csv parser
     30,304  csvparserO2   ; AriaFallah's csv parser optimized

---
 **Compare memory usage and speed**
 
 The cpu performance is similar between the two implementations,
 The memory usage is lower with this parser. 
 
 
 ***Dennis CsvTool***
 ```
usr/bin/time -l dennis/csvTool  data/benchtest-nl.csv
        0.13 real         0.13 user         0.00 sys
    782,336  maximum resident set size
```
         
  Enable custom input buffer and (similar to AriaFallah's):
  clang++ -std=c++11 -DUSE_IBUFFER  main.cpp -o dennis/csvToolIB
  ```
/usr/bin/time -l dennis/csvToolIB data/benchtest-nl.csv
        0.10 real         0.10 user         0.00 sys
    905,216  maximum resident set size
```
  
 ***AriaFallah CsvParser***
```
/usr/bin/time -l AriaFallah/main.o data/benchtest-nl.csv
        0.10 real         0.09 user         0.00 sys
    913,408  maximum resident set size
```

---
***Optimized code***
Now compare both programs compiled with optimization
   clang++ -std=c++11 -O2 -DUSE_IBUFFER  main.cpp -o dennis/csvToolIBO2

Performance is similar for both cpu and memory, so call it a tie.

```
/usr/bin/time -l dennis/csvToolIBO2 data/benchtest-nl.csv
        0.03 real         0.03 user         0.00 sys
    884,736  maximum resident set size
```


```
/usr/bin/time -l AriaFallah/mainO2 data/benchtest-nl.csv
        0.04 real         0.03 user         0.00 sys
    888,832  maximum resident set size
```
[To Top](#csv)  

### Test / Validate

I used AriaFallah test suite and validate the parser.
Run it from the project root, so it can find the data directory.

```
clang++ -std=c++11 csvTool/tester.cpp -o csvTool/tester

csvTool/tester
===============================================================================
All tests passed (17 assertions in 16 test cases)
```

[To Top](#csv) 

### Code details

The main.cpp source file and csvtool.h  have a collection of pre-compiler switches to adjust the csv tool behavior.

Example compiler commands:
```
clang++ -std=c++11 -O2 -DUSE_IBUFFER  main.cpp -o bin/csvTool
clang++ -std=c++11 -O2 -DUSE_IBUFFER -DBUFFER_ENTIRE_FILE  main.cpp -o bin/csvTool
```


Code comment block listing all the pre-compiler switches:
```cpp
// Build options (defines set in code or compile command):
//
// Default no special input buffer, use either USE_IBUFFER or one of these but not both:
//  #define USE_BIG_STACK_BUFFER    // 128K stack input buffer
//  #define USE_BIG_HEAP_BUFFER     // 128k heap input buffer
//
// Build options (csvtool.h):
//  #define USE_IBUFFER             // Custon input buffer
//  #define BUFFER_ENTIRE_FILE      // Use with USE_IBUFFER to buffer entire input csv file

```

If you have very large files, or poor file system performance and have adequate memory you can adjust the input buffer.
You can provide a private buffer either on the Stack or Heap.
```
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
```

I also provide a custom input stream which includes buffering, see `IBuffer` in csvtool.h.
Enable it with `USE_IBUFFER`.

[To Top](#csv)

### Related implementations

* [stackoverflow discussion on CSV parser](https://stackoverflow.com/questions/1120140/how-can-i-read-and-parse-csv-files-in-c)
* [AriaFallah/csv-parser](https://github.com/AriaFallah/csv-parser)
* [ben-strasser/fast-cpp-csv-parser](https://github.com/ben-strasser/fast-cpp-csv-parser)
* [Chris Welshman/cwcsv](https://github.com/cwzx/cwcsv)
* [What is the Fastest CSV Parser](http://datahunters.us/fastest-csv-parser)
* [CSV command line tool](https://github.com/BurntSushi/xsv)

## License

Copyright (c) 2019-2026 Dennis Lang, LanDen Labs

csvTool is open source under the [Apache License 2.0](LICENSE).

The test program includes [Catch2](https://github.com/catchorg/Catch2), which has its own license (Boost Software License 1.0).

## Privacy

csvTool collects no data and makes no network connections.

[Top](#top)
