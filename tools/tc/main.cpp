#include "tc/Lexer/Lexer.h"
#include "tc/Parse/Parser.h"
#include "tc/Support/SourceMgr.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cerr << "Usage: tc <input-file> [-o output-file]\n";
    return 1;
  }

  tc::SourceMgr srcMgr;
  if (!srcMgr.loadFile(argv[1])) {
    std::cerr << "Error: Could not open source file: " << argv[1] << "\n";
    return 1;
  }

  tc::Lexer lexer(srcMgr);

  if (argc >= 4 && strcmp(argv[2], "-o") == 0) {
    tc::Token token = lexer.getToken();
    std::vector<tc::Token> result;

    while (token.type != tc::Token::ENDFILE) {
      result.push_back(token);
      token = lexer.getToken();
    }

    std::ofstream outputFile(argv[3]);
    if (!outputFile.is_open()) {
      std::cerr << "Error: Could not open the file!" << std::endl;
      return 1;
    }

    for (const auto &t : result) {
      outputFile << std::string_view(t.spelling.data(), t.spelling.size())
                 << ", " << tc::Token::getTokenName(t.type) << '\n';
    }
    return 0;
  }

  tc::Parser parser(lexer, srcMgr);
  auto root = parser.parseProgram();
  return root ? 0 : 1;
}
