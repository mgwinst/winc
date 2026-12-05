#include "compiler/compiler.hpp"
#include "compiler/options.hpp"
#include "frontend/translation_unit.hpp"
#include "frontend/parser/parser.hpp"
#include "frontend/sema/analyzer.hpp"
#include "middleend/lowering/LoweringEngine.hpp"
#include "middleend/transforms/TransformPassManager.hpp"
#include "utils/temp_ir_naming.hpp"
#include "utils/print/print.hpp"
#include "utils/time_utils.hpp"

void Compiler::run(std::string_view input_file, const CompileOptions& options)
{
    TranslationUnit translation_unit{input_file};

    auto [ast, parse_time] = measure([&] {
        return parse(translation_unit);
    });

    auto sema_time = measure([&] {
        analyze(translation_unit, ast);
    });

    if (options.flags_ & DUMP_AST) {
        print(ast);
    }

    auto [ir_program, ir_lowering_time] = measure([&] {
        return lower(translation_unit, ast);
    });

    if (options.flags_ & DUMP_IR) {
        print(ir_program);
    }

    auto opt_time = measure([&] {
        optimize(ir_program);
    });

    if (options.flags_ & DUMP_OPT) {
        print(ir_program);
    }

    if (options.flags_ & PRINT_TIMES) {
        std::println(
            "Compiler passes:\n"
            "  Parsing:             \033[35m{:.3f}\033[0m ms\n"
            "  Semantic Analysis:   \033[35m{:.3f}\033[0m ms\n"
            "  IR Generation:       \033[35m{:.3f}\033[0m ms\n"
            "  Optimization:        \033[35m{:.3f}\033[0m ms\n",
            parse_time,
            sema_time,
            ir_lowering_time,
            opt_time
        );
    }


    // auto machine_ir_program = lower(ir_program);
    // outofssa -> in machine IR because we can have multiple definitions of virtual registers
}

AST Compiler::parse(TranslationUnit& translation_unit)
{
    auto ast = Parser{translation_unit}.run();
    translation_unit.diagnostics_.report();
    return ast;
}

void Compiler::analyze(TranslationUnit& translation_unit, AST& ast)
{
    SemanticAnalyzer{translation_unit, ast}.run();
    translation_unit.diagnostics_.report();
}

IRProgram Compiler::lower(TranslationUnit& translation_unit, AST& ast)
{
    auto program = LoweringEngine{translation_unit, ast}.run();
    name_values(program);
    return program;
}

void Compiler::optimize(IRProgram& program)
{
    TransformPassManager{{
        Transforms::TRIVIAL_DCE,
        Transforms::DSE,
        Transforms::CFG_CLEANUP,
        Transforms::MEM2REG,
        Transforms::CSE
        // Transforms::TRIVIAL_DCE
    }}.run(program);

    name_values(program);
}
