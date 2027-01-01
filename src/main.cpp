#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include "ast_printer.hpp"
#include "ir.hpp"
#include "parser.tab.hpp"
#include "scanner.hpp"
#include "semantic.hpp"

namespace
{
void usage(std::ostream &out)
{
    out << "Usage: compiler [--check] [--dot output.dot] [input.txt|-]\n"
           "No input argument: read ./read.txt or ../read.txt.\n"
           "Use - to read standard input; --check enables optional static checks.\n";
}
}

int main(int argc, char *argv[])
{
    try
    {
        bool check = false;
        std::string dot_path;
        std::string input_path;
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            if (arg == "--help")
            {
                usage(std::cout);
                return 0;
            }
            if (arg == "--check")
                check = true;
            else if (arg == "--dot")
            {
                if (++i == argc || !dot_path.empty())
                    throw std::runtime_error("--dot requires one output path");
                dot_path = argv[i];
            }
            else if (arg != "-" && !arg.empty() && arg[0] == '-')
                throw std::runtime_error("Unknown option: " + arg);
            else
            {
                if (!input_path.empty()) throw std::runtime_error("Only one input file is accepted");
                input_path = arg;
            }
        }

        if (input_path.empty())
        {
            input_path = std::filesystem::exists("read.txt") ? "read.txt" : "../read.txt";
        }
        if (!dot_path.empty() && input_path != "-")
        {
            const bool same_path = std::filesystem::weakly_canonical(dot_path) ==
                                   std::filesystem::weakly_canonical(input_path);
            const bool same_file = std::filesystem::exists(dot_path) &&
                                   std::filesystem::exists(input_path) &&
                                   std::filesystem::equivalent(dot_path, input_path);
            if (same_path || same_file)
                throw std::runtime_error("DOT output must differ from the input file");
        }

        std::ifstream file;
        std::istream *input = &std::cin;
        if (input_path != "-")
        {
            file.open(input_path, std::ios::binary);
            if (!file) throw std::runtime_error("Cannot open input file: " + input_path);
            input = &file;
        }
        std::ostringstream buffer;
        buffer << input->rdbuf();
        if (input->bad()) throw std::runtime_error("Cannot read input: " + input_path);

        const auto source = buffer.str();
        if (source.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() - 2))
            throw std::runtime_error("Input is too large for the scanner");
        std::unique_ptr<yy_buffer_state, decltype(&yy_delete_buffer)> scanner(
            yy_scan_bytes(source.data(), static_cast<int>(source.size())), &yy_delete_buffer);
        NodePtr root;
        yy::parser parser(root);
        if (parser.parse() != 0) return 1;
        if (check) check_semantics(root);
        const auto ir = IntermediateCodeGen(root).get();
        if (!dot_path.empty())
        {
            std::ofstream dot(dot_path);
            if (!dot) throw std::runtime_error("Cannot open DOT output: " + dot_path);
            write_ast_dot(root, dot);
            dot.close();
            if (!dot) throw std::runtime_error("Cannot write DOT output: " + dot_path);
        }
        print_ast(root, std::cout);
        std::cout << "\nIR\n";
        print_ir(ir, std::cout);
        if (!std::cout) throw std::runtime_error("Cannot write compiler output");
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
