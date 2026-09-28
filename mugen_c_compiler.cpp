#include <cstdlib>
#include <string>
#include <string_view>
#include <iostream>
#include <fstream>
#include <sstream>
#include "lexer.hpp"

enum class CompilationStep {
    Lex,
    Parse,
    Codegen,
};

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "error: not enough arguments" << std::endl;
        return -1;
    }
    std::string input_file;
    std::string output_file = "default_output_file";
    std::string preprocessed_file = "preprocessed_file.i";
    CompilationStep compilation_step;


    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "--lex") {
            compilation_step = CompilationStep::Lex;
        }
        else if (arg == "--parse") {
            compilation_step = CompilationStep::Parse;
        }
        else if (arg == "--codegen") {
            compilation_step = CompilationStep::Codegen;
        }
        else if (arg == "-o") {
            if (i + 1 < argc) {
                output_file = argv[++i];
            } else {
                std::cerr << "error: insufficient nummber of arguments" << std::endl;
                return -1;
            }

        }
        else if (!arg.empty()  && arg[0] == '-') {
            std::cerr << "error: flag not found: " << arg << std::endl;
            return -1;
        }
        else {
            input_file = arg;
        }
    }
    if (input_file.empty()) {
        std::cerr << "error: file_name not found" << std::endl;
        return -1;
    }


    std::string system_command = "gcc -E -P " + input_file + " -o " + preprocessed_file;
    int status = std::system(system_command.c_str());



    std::ifstream file(preprocessed_file);
    if (!file.is_open()) {
        std::cerr << "error: could not open file: " << preprocessed_file << '\n';
        return -1;
    }


    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source_code = buffer.str();


    Lexer lexer(source_code.c_str());
    lexer.lex();
    lexer.print_tokens();


    // parsing




    // codegen


    // std::string assembly_file = "";
    // if (argc >= 3) {
    //     output_file = argv[3];
    // } else {
    //     output_file = "output_filename";
    // }
    // system_command = "gcc " + assembly_file + "-o" + output_file;
    status = std::system("rm preprocessed_file.i");
    // status = std::system(system_command.c_str());

    return 0;
}
