#include "../common.hpp"

#include "lexer.hpp"
#include "diagnostic_reporters.hpp"

#include <ranges>

namespace tests::lexer {

    using namespace shader_precompiler::lexer;

    static std::vector<shader_precompiler::lexer::Token> processLexer(std::string input) {
        shader_precompiler::PrintDiagnostic printDia(shader_precompiler::locales::Locales::ENGLISH);
        std::istringstream iss(input);   // создаём поток из строки
        std::vector<shader_precompiler::lexer::Token> outputVector{};
        auto stream = shader_precompiler::lexer::LexerStream(iss, printDia);

        while (auto next = stream.get()) {
            outputVector.push_back(*next);
        }
        return outputVector;
    }

    struct Params {
        std::string input;
        std::vector<Token> tokens;
    };

    class LexerTokenTest : public ::testing::TestWithParam<Params> {};

    TEST_P(LexerTokenTest, Test)
    {
        const auto& [input, tokensExpected] = GetParam();
        auto tokensCheck = processLexer(input);

        ASSERT_EQ(tokensCheck.size(), tokensExpected.size()) << ::testing::PrintToString(tokensToDebugStrings(tokensCheck));
        for (const auto& [expected, check] : std::views::zip(tokensExpected, tokensCheck))
        {
            EXPECT_EQ(expected.text, check.text) << ::testing::PrintToString(check.toDebugString());
            EXPECT_EQ(expected.type, check.type) << ::testing::PrintToString(check.toDebugString());
        }
    }

	INSTANTIATE_TEST_SUITE_P(
		Lexer,
		LexerTokenTest,
		testing::Values(
			Params("", {}),
			Params("hello", { Token(Token::Type::Identifier, "hello") }),
			Params("hello world", {
					Token(Token::Type::Identifier, "hello"),
					Token(Token::Type::Identifier, "world"),
				}),
				Params("////// texttexttext", {
					Token(Token::Type::Comment, "////// texttexttext")
					}),
			Params("/**** texttexttext\n\n\n\n\n\n\n**************/2", {
				Token(Token::Type::Comment, "/**** texttexttext\n\n\n\n\n\n\n**************/"),
				Token(Token::Type::Number, "2")
				}),
			Params("123", { Token(Token::Type::Number, "123") }),
			Params("1.5", { Token(Token::Type::Number, "1.5") }),
			Params("{", { Token(Token::Type::Symbol, "{") }),
			Params("{}();", std::string_view("{}();")
				| std::views::transform([](char c) { return Token(Token::Type::Symbol, std::string(1, c)); })
				| std::ranges::to<std::vector>()
			),
			Params("=", { Token(Token::Type::Operator, "=") }),
			Params("a = 2", {
				Token(Token::Type::Identifier, "a"),
				Token(Token::Type::Operator, "="),
				Token(Token::Type::Number, "2"),
				}
            ),
			Params("vec3 color = vec3(1.0);", {
				Token(Token::Type::Identifier, "vec3"),
                Token(Token::Type::Identifier, "color"),
				Token(Token::Type::Operator, "="),
				Token(Token::Type::Identifier, "vec3"),
                Token(Token::Type::Symbol, "("),
                Token(Token::Type::Number, "1.0"),
                Token(Token::Type::Symbol, ")"),
                Token(Token::Type::Symbol, ";"),
				}
            ),
            Params("#ifdef", {
                Token(Token::Type::Directive, "#ifdef")
                }
            ),
            Params("   hello     world   ", {
                    Token(Token::Type::Identifier, "hello"),
                    Token(Token::Type::Identifier, "world"),
                }
            ),
            Params("func_name().property[1];", {
                Token(Token::Type::Identifier, "func_name"),
                Token(Token::Type::Symbol, "("),
                Token(Token::Type::Symbol, ")"),
                Token(Token::Type::Operator, "."),
                Token(Token::Type::Identifier, "property"),
                Token(Token::Type::Operator, "["),
                Token(Token::Type::Number, "1"),
                Token(Token::Type::Operator, "]"),
                Token(Token::Type::Symbol, ";"),
                }
            ),
            Params("double a = class_name.func_name(.1, \"string\", property);", {
                Token(Token::Type::Identifier, "double"),
                Token(Token::Type::Identifier, "a"),
                Token(Token::Type::Operator, "="),
                Token(Token::Type::Identifier, "class_name"),
                Token(Token::Type::Operator, "."),
                Token(Token::Type::Identifier, "func_name"),
                Token(Token::Type::Symbol, "("),
                Token(Token::Type::Number, ".1"),
                Token(Token::Type::Symbol, ","),
                Token(Token::Type::String, "\"string\""),
                Token(Token::Type::Symbol, ","),
                Token(Token::Type::Identifier, "property"),
                Token(Token::Type::Symbol, ")"),
                Token(Token::Type::Symbol, ";"),
                }
            )
			)
		);

    TEST(Lexer, NumberWithMultipleDotsBug)
    {
        auto tokens = processLexer("1.52..2.2.2..2.2.2..2");

        ASSERT_GT(tokens.size(), 1) << ::testing::PrintToString(tokensToDebugStrings(tokens));

        EXPECT_TEXT(tokens[0], "1.52")
            EXPECT_TYPE(tokens[0], shader_precompiler::lexer::Token::Type::Number)
    }

    TEST(Lexer, IfdefBlock)
    {
        auto tokens = processLexer(
            "#ifdef LIGHTING\n"
            "vec3 color;\n"
            "#endif"
        );

        ASSERT_SIZE(tokens, 8)

            EXPECT_TEXT(tokens[0], "#ifdef")
            EXPECT_TEXT(tokens[1], "LIGHTING")

            EXPECT_TYPE(tokens[0], shader_precompiler::lexer::Token::Type::Directive)
            EXPECT_TYPE(tokens[1], shader_precompiler::lexer::Token::Type::Identifier)
    }

    TEST(Lexer, ShaderExample)
    {
        auto tokens = processLexer(
            "#version 330 core\n"
            "layout(location = 0) in vec3 aPos;"
        );

        ASSERT_SIZE(tokens, 14)

            EXPECT_TEXT(tokens[0], "#version")
            EXPECT_TYPE(tokens[0], shader_precompiler::lexer::Token::Type::Directive)
    }

};