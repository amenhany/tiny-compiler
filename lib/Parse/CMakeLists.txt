add_library(tcParse
  Parser.cpp
)

target_include_directories(tcParse
  PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(tcParse
  PUBLIC
    tcAST
    tcLexer
    tcSupport
)
