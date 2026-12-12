#include "../common.hpp"

#include <vector>

#include "precompiler.hpp"
#include "diagnostic_reporters.hpp"

namespace tests::precompiler {

	using namespace shader_precompiler::lexer;

	struct OpenFileStruct : public shader_precompiler::precompiler::BaseOpenFileStruct {
		std::unique_ptr<std::istringstream> in;
		std::unique_ptr< shader_precompiler::lexer::BaseLexerStream> str;
		shader_precompiler::lexer::BaseLexerStream& getStream() override {
			return *str;
		};
	};

	static inline std::unique_ptr<shader_precompiler::precompiler::BaseOpenFileStruct> fileFactory(std::filesystem::path path, shader_precompiler::IDiagnosticReporter& rep) {
		if (path.filename() == "number.txt") {
			auto str = std::make_unique< OpenFileStruct>();
			str->in = std::make_unique<std::istringstream>("#define NUMBER 1");   // создаём поток из строки
			str->str = std::make_unique<shader_precompiler::lexer::LexerStream>(*str->in, rep);
			return std::move(str);
		}
		return NULL;
	}

	static std::vector<shader_precompiler::lexer::Token> processPrecompiler(std::string base) {
		std::istringstream iss(base);   // создаём поток из строки
		shader_precompiler::PrintDiagnostic printDia(shader_precompiler::locales::Locales::ENGLISH);

		shader_precompiler::lexer::LexerStream tokenStream(iss, printDia);

		shader_precompiler::precompiler::OpenFileFactory preFact =
			[&printDia](std::filesystem::path path) {
			return fileFactory(path, printDia);
			};

		shader_precompiler::precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, printDia, preFact, shader_precompiler::precompiler::Context{});

		std::vector<shader_precompiler::lexer::Token> outputVector{};

		while (auto next = afterPreprocessor.get()) {
			outputVector.push_back(*next);
		}
		return outputVector;
	}

	struct Params {
		std::string input;
		std::vector<Token> tokens;
	};

	class PrecompilerTokenTest : public ::testing::TestWithParam<Params> {};

	TEST_P(PrecompilerTokenTest, Test)
	{
		const auto& [input, tokensExpected] = GetParam();
		auto tokensCheck = processPrecompiler(input);

		ASSERT_EQ(tokensCheck.size(), tokensExpected.size()) << ::testing::PrintToString(tokensToDebugStrings(tokensCheck));
		for (const auto& [expected, check] : std::views::zip(tokensExpected, tokensCheck))
		{
			EXPECT_EQ(expected.text, check.text) << ::testing::PrintToString(check.toDebugString());
			EXPECT_EQ(expected.type, check.type) << ::testing::PrintToString(check.toDebugString());
		}
	}

	INSTANTIATE_TEST_SUITE_P(
		Precompiler,
		PrecompilerTokenTest,
		testing::Values(
			Params("1e4 1E-4 1e+12", {
					Token(Token::Type::Number, "1e4"),
					Token(Token::Type::Number, "1E-4"),
					Token(Token::Type::Number, "1e+12")
				}),
			Params("", {}),
			Params(R"(
			#ifdef UNKNOWN_DEFINE
			vec3 light = vec3(1.0);
			#endif
			)", {}),
			Params(R"(
#define TEST

#ifndef TEST
#ifndef NOT_FOUND
text
#endif
#endif
)", {}),
Params(R"(
#define TEST

#ifndef NOT_FOUND
#ifndef TEST
text
#endif
#endif
)", {}),
Params(R"(
#define TEST
#undef TEST

#ifdef TEST
int value = 1;
#endif
)", {}),
			Params("a = 2", {
					Token(Token::Type::Identifier, "a"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Number, "2"),
				}
			),
			Params(R"(
#define TEST text 2 3
TEST
#warning warning works!!!
#pragma
)", {
					Token(Token::Type::Identifier, "text"),
					Token(Token::Type::Number, "2"),
					Token(Token::Type::Number, "3"),
				}
				),
			Params("#include \"number.txt\"\na = NUMBER", {
					Token(Token::Type::Identifier, "a"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Number, "1"),
				}
			),
			Params(R"(
#define USE_LIGHT

#ifdef USE_LIGHT
vec3 light = vec3(1.0);
#endif
)", {
					Token(Token::Type::Identifier, "vec3"),
					Token(Token::Type::Identifier, "light"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Identifier, "vec3"),
					Token(Token::Type::Symbol, "("),
					Token(Token::Type::Number, "1.0"),
					Token(Token::Type::Symbol, ")"),
					Token(Token::Type::Symbol, ";"),
				}
				),
			Params(R"(
#ifndef DISABLED
float value = 1.0;
#endif
)", {
					Token(Token::Type::Identifier, "float"),
					Token(Token::Type::Identifier, "value"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Number, "1.0"),
					Token(Token::Type::Symbol, ";"),
				}
				),
			Params(R"(
#define A
#define B

#ifdef A
    #ifdef B
        int value = 1;
    #endif
#endif
)", {
					Token(Token::Type::Identifier, "int"),
					Token(Token::Type::Identifier, "value"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Number, "1"),
					Token(Token::Type::Symbol, ";"),
				}
				),
			Params(R"(
#define TEST text
#define TEST_TWO TEST
TEST_TWO
)", {
					Token(Token::Type::Identifier, "text")
				}
				),
			Params(R"(
#define MAX 100
int MAXIMUM = MAX;
)", {
					Token(Token::Type::Identifier, "int"),
					Token(Token::Type::Identifier, "MAXIMUM"),
					Token(Token::Type::Operator, "="),
					Token(Token::Type::Number, "100"),
					Token(Token::Type::Symbol, ";"),
				}
				)
		)
	);

	TEST(PrecompilerTests, PreserveSimpleCode)
	{
		auto tokens = processPrecompiler("void main() {//tetettet\ngl_Position = vec4(1.0);\n}");
		ASSERT_SIZE(tokens, 13)
	}

	TEST(PrecompilerTests, RemoveExtraNewLines)
	{
		auto tokens = processPrecompiler("void main() {\n\n\n"
			"gl_Position = vec4(1.0);\n\n"
			"}\n");

		ASSERT_SIZE(tokens, 13)
	}

	TEST(PrecompilerTests, ProcessElse)
	{
		auto tokens = processPrecompiler(R"(
#define MOBILE

#ifdef MOBILE
precision mediump float;
#else
precision highp float;
#endif
)");

		ASSERT_SIZE(tokens, 4)

			EXPECT_TEXT(tokens[0], "precision")
			EXPECT_TEXT(tokens[1], "mediump")
			EXPECT_TEXT(tokens[2], "float")
	}
}