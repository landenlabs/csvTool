#define CATCH_CONFIG_MAIN
#define CATCH_CONFIG_NO_POSIX_SIGNALS   // Bundled Catch signal code fails to compile with glibc 2.34+

#include <fstream>
#include "catch.hpp"
#include "csvtool.h"

using namespace CsvTool;
typedef std::vector<CsvRow> CSV;

CSV read_all(CsvStream& inFS, char d=',', char inEOL='\n') {
  std::string field;
  CsvParser p;
  CSV csv;
  CsvRow row;
  p.delim = d;
  p.inEOL = inEOL;
  while (p.getRow(inFS, field, row))  {
    CsvRow nextRow;
    nextRow.swap(row);
    csv.push_back(std::move(nextRow));
    row.clear();
  }
  return csv;
}


TEST_CASE("comma in quotes") {
  CsvStream f("./data/comma_in_quotes.csv", std::ifstream::binary);
  CSV expected = {
    { "first", "last", "address", "city", "zip" },
    { "John", "Doe", "120 any st.", "Anytown, WW", "08123" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("empty") {
  CsvStream f("./data/empty.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "", "" },
    { "2", "3", "4" }
  };
  CHECK(read_all(f) == expected);
}

// Data file has CR only line endings.
TEST_CASE("empty crlf") {
  CsvStream f("./data/empty_crlf.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "", "" },
    { "2", "3", "4" }
  };
  CHECK(read_all(f, ',', '\r') == expected);
}

TEST_CASE("escaped quotes") {
  CsvStream f("./data/escaped_quotes.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b" },
    { "1", R"(ha "ha" ha)" },
    { "3", "4" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("json") {
  CsvStream f("./data/json.csv", std::ifstream::binary);
  CSV expected = {
    { "key","val" },
    { "1", R"({"type": "Point", "coordinates": [102.0, 0.5]})" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("newlines") {
  CsvStream f("./data/newlines.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" },
    { "Once upon \na time", "5", "6" },
    { "7", "8", "9" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("newlines crlf") {
  CsvStream f("./data/newlines_crlf.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" },
    { "Once upon \r\na time", "5", "6" },
    { "7", "8", "9" }
  };
  CHECK(read_all(f, ',') == expected);
}

TEST_CASE("quotes and newlines") {
  CsvStream f("./data/quotes_and_newlines.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b" },
    { "1", "ha \n\"ha\" \nha" },
    { "3", "4" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("simple") {
  CsvStream f("./data/simple.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("simple crlf") {
  CsvStream f("./data/simple_crlf.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" }
  };
  CHECK(read_all(f, ',') == expected);
}

TEST_CASE("utf8") {
  CsvStream f("./data/utf8.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" },
    { "4", "5", "ʤ" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("different delimiter") {
  CsvStream f("./data/delimiter.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" },
    { "4", "5", "," }
  };
  CHECK(read_all(f, ';') == expected);
}

TEST_CASE("different terminator") {
  CsvStream f("./data/terminator.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "2", "3" },
    { "4", "5", "6\n" }
  };
  CHECK(read_all(f, ',', ';') == expected);
}

TEST_CASE("different quote") {
  CsvStream f("./data/quote.csv", std::ifstream::binary);
  CSV expected = {
    { "1, 2, 3", "4, 5, 6", "\n7\n8\n9" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("trailing empty fields") {
  CsvStream f("./data/trailing_empty.csv", std::ifstream::binary);
  CSV expected = {
    { "a", "b", "c" },
    { "1", "", "" },
    { "", "", "" },
    { "4", "5", "" }
  };
  CHECK(read_all(f) == expected);
}

TEST_CASE("missing file") {
  CsvStream f("./data/no-such-file.csv", std::ifstream::binary);
  CHECK_FALSE(f.is_open());
  CHECK(read_all(f).empty());
}
