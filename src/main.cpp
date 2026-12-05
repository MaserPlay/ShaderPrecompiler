#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <ranges>

#include <argparse/argparse.hpp>

#include "shader_precompiler.hpp"
#include "lexer.hpp"
#include "precompiler.hpp"
#include "diagnostic_reporters.hpp"
#include "messages.hpp"
#include "minimazer.hpp"
#include "semantic.hpp"
#include "to_glsl.hpp"
#include "to_gles.hpp"

constexpr std::array<std::string, 2> SHADER_LANGUAGES_VALUES_STRINGS { "GLSL", "GLES" };

void createArgumentApi(argparse::ArgumentParser& program) {
	program.add_argument("--no_fail", "-nf").flag();
	auto& input = program.add_mutually_exclusive_group(true);
	input.add_argument("--input_file", "-if").help("Input by reading file");
	input.add_argument("--code", "-c").help("Input by input arg");
	input.add_argument("--std_cin", "-stdin").help("Input by std::cin").flag();


	std::string list = SHADER_LANGUAGES_VALUES_STRINGS
		| std::views::transform([](const std::string& s) {return ", " + s; })
		| std::views::join
		| std::ranges::to<std::string>();

	auto outLang = program.add_argument("--out_language", "-ol")
		.help("what shader language to use to output the result. One of" + list)
		.required();
	for (auto& i : SHADER_LANGUAGES_VALUES_STRINGS)
	{
		outLang.add_choice(i);
	}

	auto& output = program.add_mutually_exclusive_group();
	output.add_argument("--output_file", "-of").help("Output by writing file");
	output.add_argument("--std_cout", "-stdout").help("Output by std::cout").flag();

	// Precompiler include api
	program.add_argument("--include_dir", "-I")
		.help("Add include search directory")
		.append();
}

template<typename Callable>
	requires std::is_invocable_v<Callable, std::istream&, std::filesystem::path>
void collectInputCode(const argparse::ArgumentParser& program, Callable workWithStream) {

	// Collect Input Code
	if (auto file_name = program.present<std::string>("--input_file")) {
		std::ifstream file(*file_name);

		if (!file.is_open()) {
			std::cerr << "Failed to open file: " << *file_name << std::endl;
			std::abort();
		}
		std::invoke(workWithStream, file, std::filesystem::path(*file_name));

	}
	else if (program.get<bool>("--std_cin") == true) {
		std::invoke(workWithStream, std::cin, std::filesystem::path());
	}
	else if (auto code_arg = program.present<std::string>("--code")) {
		std::istringstream str(*code_arg);
		std::invoke(workWithStream, str, std::filesystem::path());
	}
	else {
		std::cerr << "Failed to get input_code" << std::endl;
		std::abort();
	}

}

static void processAll(std::istream& in, std::ostream& out, bool skipFail, std::vector<std::string> includeDirectories, std::filesystem::path currentPath, shader_precompiler::ShaderLanguages shl) {
	shader_precompiler::precompiler::Context preContext{};

	preContext.currentPath = currentPath;
	for (const auto& dir : includeDirectories) {
		preContext.includeDirectories.emplace_back(dir);
	}

	shader_precompiler::PrintDiagnostic prDa(shader_precompiler::locales::Locales::ENGLISH, std::cerr);

	shader_precompiler::CalcDiagnostic calcDa(prDa);

	shader_precompiler::lexer::LexerStream tokenStream(in, calcDa);

	shader_precompiler::precompiler::OpenFileFactory preFact = 
		[&calcDa](std::filesystem::path path) {
		return shader_precompiler::precompiler::fileStreamOpenFile(path, 
			[&calcDa](std::istream& in) {
				return std::make_unique<shader_precompiler::lexer::LexerStream>(in, calcDa);
			});
		};
	shader_precompiler::precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, calcDa, preFact, preContext);

	shader_precompiler::ast::AstParser ast(afterPreprocessor, calcDa);

	shader_precompiler::visitors::MinimazerVisitor min(ast, calcDa);
    shader_precompiler::SemanticVisitor sem(min, calcDa);
	sem.addShaderTypesFunctions();

	auto tree = sem.processTree();
	if (skipFail || calcDa.getErrorsCount(shader_precompiler::Error::Level::FATAL) == 0) {
		switch (shl) {
		case shader_precompiler::ShaderLanguages::GLSL: {
			shader_precompiler::GlslVisitor glsl(std::move(tree), calcDa, out);
			glsl.generate();
			break;
		}
		case shader_precompiler::ShaderLanguages::GLES: {
			shader_precompiler::GlesVisitor gles(std::move(tree), calcDa, out);
			gles.generate();
			break;
		}
		}
	}
}

shader_precompiler::ShaderLanguages getShaderLanguage(const argparse::ArgumentParser& program) {
	shader_precompiler::ShaderLanguages shl;
	std::string arg;
	try {
		arg = program.get<std::string>("--out_language");
	}
	catch (std::bad_any_cast e) {
		std::cerr << "-ol doesn`t set" << std::endl;
		std::cout << program; // printing help message
		std::exit(EXIT_FAILURE);
	}

	auto result = std::find(begin(SHADER_LANGUAGES_VALUES_STRINGS), end(SHADER_LANGUAGES_VALUES_STRINGS), arg);

	if (result == end(SHADER_LANGUAGES_VALUES_STRINGS))
	{
		std::cerr << "Value not found" << std::endl;
		std::exit(EXIT_FAILURE);
	}
	else {
		shl = (shader_precompiler::ShaderLanguages)(result - begin(SHADER_LANGUAGES_VALUES_STRINGS));
	}

	return shl;
}

template<typename Callable>
requires std::is_invocable_v<Callable, std::ostream&>
void outputResult(const argparse::ArgumentParser& program, Callable workWithStream) {
	if (program.get<bool>("--std_cout") == true) {
		std::invoke(workWithStream, std::cout);
	}
	else {
		std::string file_name = program.present<std::string>("--output_file")
			.value_or("out" + program.present<std::string>("--input_file")
				.value_or(".txt")
			);

		std::ofstream out;          // поток для записи
		out.open(file_name);      // открываем файл для записи

		if (out.is_open())
		{
			std::invoke(workWithStream, out);
		}
		else {
			std::cerr << "Failed to open output file: " << file_name << std::endl;
			std::abort();
		}

		out.close();
	}
}


int main(int argc, char* argv[]) {
	argparse::ArgumentParser program{ APPNAME, APPVERSION };
	createArgumentApi(program);

	try {
		program.parse_args(argc, argv);
	}
	catch (const std::exception& err) {
		std::cerr << err.what() << std::endl;
		std::cout << program; // printing help message
		return EXIT_FAILURE;
	}

	shader_precompiler::ShaderLanguages shl = getShaderLanguage(program);

	collectInputCode(program, [&program, shl](std::istream& in, std::filesystem::path inPath) {

		outputResult(program, [&in, &program, shl, inPath](std::ostream& out) {

			processAll(in, out, program.is_used("-nf"), program.get<std::vector<std::string>>("--include_dir"), inPath, shl);

			});
		}
	);

	return 0;
}