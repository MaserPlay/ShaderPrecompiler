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
#include "to_gl.hpp"

#if SHADER_PRECOMPILER_WITH_VALIDATOR
	#include "validator.hpp"
#endif // SHADER_PRECOMPILER_WITH_VALIDATOR
using namespace shader_precompiler;

enum CheckerType {
	SEMANTIC,
#if SHADER_PRECOMPILER_WITH_VALIDATOR
	GLSLANG,
#endif // SHADER_PRECOMPILER_WITH_VALIDATOR
};

struct Arguments {
	bool skipFail;
	std::vector<std::string> includeDirectories;
	std::filesystem::path currentPath;
	ShaderLanguages shl;
	CheckerType checkerType;
	ShaderType shaderType;
	bool noMini;
};

template<typename E>
	requires std::is_enum_v<E>
void addEnumArgument(argparse::Argument& arg) {

	for (auto& i : magic_enum::enum_names<E>())
	{
		arg.add_choice(i);
	}
}
template<typename E>
	requires std::is_enum_v<E>
E getEnumArgument(argparse::ArgumentParser& program, std::string_view name) {
	auto argName = program.get<std::string>(name);
	auto enumCasted = magic_enum::enum_cast<E>(argName);
	return *enumCasted;
}


template<typename E>
	requires std::is_enum_v<E>
std::string enumToEnumerate() {
	return magic_enum::enum_names<E>()
		| std::views::join_with(std::string_view(", "))
		| std::ranges::to<std::string>();
}

static void createArgumentApi(argparse::ArgumentParser& program) {
	program.add_argument("--no_fail", "-nf").flag();
	
	program.add_argument("--include_dir", "-I")
		.help("Add include search directory")
		.append();

	program.add_argument("--no_minificate", "-nomini")
		.help("Disable minificating shader")
		.flag();

	addEnumArgument<ShaderLanguages>(
		program.add_argument("--out_language", "-ol")
		.help("what shader language to use to output the result. One of " + enumToEnumerate<ShaderLanguages>())
		.required()
	);

	addEnumArgument<ShaderType>(
		program.add_argument("--shader_type", "-st")
		.help("what shader type. One of " + enumToEnumerate<ShaderType>())
		.required()
	);

	addEnumArgument<CheckerType>(
		program.add_argument("--checker_type", "-ct")
		.help("what checker are used: internal, SemanticVistor or external (from glslang). One of " + enumToEnumerate<CheckerType>())
#if SHADER_PRECOMPILER_WITH_VALIDATOR
		.default_value(std::string(magic_enum::enum_name(CheckerType::GLSLANG)))
#else // SHADER_PRECOMPILER_WITH_VALIDATOR
		.default_value(std::string(magic_enum::enum_name(CheckerType::SEMANTIC)))
#endif // SHADER_PRECOMPILER_WITH_VALIDATOR
	);

	auto& input = program.add_mutually_exclusive_group(true);
	input.add_argument("--input_file", "-if").help("Input by reading file");
	input.add_argument("--code", "-c").help("Input by input arg");
	input.add_argument("--std_cin", "-stdin").help("Input by std::cin").flag();

	auto& output = program.add_mutually_exclusive_group(true);
	output.add_argument("--output_file", "-of").help("Output by writing file");
	output.add_argument("--std_cout", "-stdout").help("Output by std::cout").flag();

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


static void processAll(std::istream& in, std::ostream& out, std::filesystem::path currentPath, const Arguments& args) {
	precompiler::Context preContext{};

	ast::TreeResult tempTree;

	preContext.currentPath = currentPath;
	for (const auto& dir : args.includeDirectories) {
		preContext.includeDirectories.emplace_back(dir);
	}

	PrintDiagnostic prDa(locales::Locales::ENGLISH, std::cerr);

	CalcDiagnostic calcDa(prDa);

	lexer::LexerStream tokenStream(in, calcDa);

	precompiler::OpenFileFactory preFact = 
		[&calcDa](std::filesystem::path path) {
		return precompiler::fileStreamOpenFile(path, 
			[&calcDa](std::istream& in) {
				return std::make_unique<lexer::LexerStream>(in, calcDa);
			});
		};
	precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, calcDa, preFact, preContext);

	ast::AstParser ast(afterPreprocessor, calcDa);


	if (!args.noMini) {
		visitors::MinimazerVisitor min(ast, calcDa);
		tempTree = min.processTree();
	}
	else {
		tempTree = ast.processTree();
	}

	if (args.checkerType == CheckerType::SEMANTIC) {
		SemanticVisitor sem(std::move(tempTree), calcDa);
		sem.addShaderTypesFunctions();
		tempTree = sem.processTree();
	}

	if (args.skipFail || calcDa.getErrorsCount(Error::Level::FATAL) == 0) {

		GlVisitor::Type type;
		switch (args.shl) {
		case ShaderLanguages::GLSL: {
			type = GlVisitor::Type::GLSL;
			break;
		}
		case ShaderLanguages::GLES: {
			type = GlVisitor::Type::GLES;
			break;
		}
		}

#if SHADER_PRECOMPILER_WITH_VALIDATOR
		if (args.checkerType == CheckerType::GLSLANG) {
			std::stringstream codeStream;
			GlVisitor glsl(std::move(tempTree), calcDa, codeStream, type);
			glsl.minimizate = !args.noMini;
			glsl.generate();
			Validator valid(calcDa);
			valid.checkShader(codeStream, args.shaderType);
			out << codeStream.str();
		}
#else // SHADER_PRECOMPILER_WITH_VALIDATOR
		if (false) {}
#endif // SHADER_PRECOMPILER_WITH_VALIDATOR
		else {
			GlVisitor glsl(std::move(tempTree), calcDa, out, type);
			glsl.generate();
		}
	}
}

int main(int argc, char* argv[]) {
	argparse::ArgumentParser program{ APPNAME, APPVERSION };
	createArgumentApi(program);

	//for (int i = 1; i < argc; ++i)
	//	std::cerr << i << ": [" << argv[i] << "]\n";

	try {
		program.parse_args(argc, argv);
	}
	catch (const std::exception& err) {
		std::cerr << err.what() << std::endl;
		std::cout << program; // printing help message
		std::exit(EXIT_FAILURE);
	}

	const Arguments args{
		.skipFail = program.is_used("-nf"),
		.includeDirectories = program.get<std::vector<std::string>>("-I"),
		.shl = getEnumArgument<ShaderLanguages>(program, "-ol"),
		.checkerType = getEnumArgument<CheckerType>(program, "-ct"),
		.shaderType = getEnumArgument<ShaderType>(program, "-st"),
		.noMini = program.is_used("-nomini")
	};

	collectInputCode(program, [&program, &args](std::istream& in, std::filesystem::path inPath) {

		outputResult(program, [&in, &program, &args, inPath](std::ostream& out) {

			processAll(in, out, inPath, args);

			});
		}
	);

	return 0;
}