#include <cstdlib>
#include <string>
#include <string_view>
#include <iostream>
#include <fstream>
#include <sstream>
#include <exception>
#include <optional>
#include "assembly_constructs.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "semantic_analysis.hpp"
#include "tacky.hpp"
#include "code_emission.hpp"

using namespace parser;
using namespace code_emission;
using namespace tacky;

enum class CompilationStep {
    Lex,
    Parse,
    Semantic_analysis,
    Tacky,
    Codegen,
    Object_file,
};

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "error: not enough arguments" << std::endl;
        return -1;
    }
    std::string input_file;
    std::string assembly_file = "asm_file.s";
    std::string output_file = "default_output_file";
    std::string preprocessed_file = "preprocessed_file.i";
    CompilationStep compilation_step = CompilationStep::Codegen;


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
        } else if (arg == "--tacky") {
            compilation_step = CompilationStep::Tacky;
        } else if (arg == "-c") {
            compilation_step = CompilationStep::Object_file;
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

    system_command = "rm " + preprocessed_file;
    status = std::system(system_command.c_str());


    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source_code = buffer.str();



    std::vector<TokenData> tokens;
    std::optional<parser::Program> parser_prog;
    try {
        // lexer
        Lexer lexer(source_code.c_str());
        tokens = lexer.lex();
        // lexer.print_tokens();

        if (compilation_step == CompilationStep::Lex) {
            return 0;
        }

        // parsing

        Parser parser(tokens);
        parser_prog = parser.parse_program();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    if (compilation_step == CompilationStep::Parse) {
        return 0;
    }

    try {
        // semantic analysis
        auto s_m = SemanticAnalyser();
        s_m.AnalyseProgramSemantics(*parser_prog);
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    // tacky

    tacky::TackyGenerator tacky_gen;
    auto tacky_program = tacky_gen.emit_tacky(*parser_prog);

    if (compilation_step == CompilationStep::Tacky) {
        return 0;
    }

    // codegen

    AssemblyGen asm_gen;
    assembly_gen::Program asm_prog = asm_gen.generate_program(tacky_program);

    code_emission::CodeEmitter emitter;
    std::string program_str = emitter.emit_program(asm_prog);

    std::ofstream asm_file(assembly_file);

    if (!asm_file.is_open()) {
        std::cerr << "error: unable to open destination file: " << output_file << std::endl;
        return 1;
    }

    asm_file << program_str;
    asm_file.close();


    if (compilation_step == CompilationStep::Object_file) {
        std::string obj = output_file != "default_output_file"
            ? output_file
            : input_file.substr(0, input_file.rfind('.')) + ".o";
        system_command = "gcc -arch x86_64 -c " + assembly_file + " -o " + obj;
    } else {
        system_command = "gcc -arch x86_64 " + assembly_file + " -o " + output_file;
    }
    status = std::system(system_command.c_str());

    return status == 0 ? 0 : 1;
}
