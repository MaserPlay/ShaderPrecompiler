#include "../common.hpp"

#include "minimazer.hpp"
#include "to_glsl.hpp"
#include "validator.hpp"
#include "semantic.hpp"
#include "diagnostic_reporters.hpp"

namespace tests::minimaser {

	using Params = std::string;

	class MinimazerGlslTest : public ::testing::TestWithParam<Params> {};

	TEST_P(MinimazerGlslTest, IsCompilatable) {

		const auto& code = GetParam();

		shader_precompiler::PrintDiagnostic pr(shader_precompiler::locales::Locales::ENGLISH);
		shader_precompiler::CalcDiagnostic da(pr);

		std::istringstream iss(code);

		shader_precompiler::lexer::LexerStream tokenStream(iss, da);

		shader_precompiler::precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, da, emptyFileFactory, shader_precompiler::precompiler::Context{});

		shader_precompiler::ast::AstParser ast(afterPreprocessor, da);

		shader_precompiler::visitors::MinimazerVisitor min(ast, da);

		std::stringstream minmisatedCode;
		shader_precompiler::GlslVisitor glsl(min, da, minmisatedCode);

		shader_precompiler::Validator validator(da);

		ASSERT_TRUE(validator.checkShader(minmisatedCode, shader_precompiler::Validator::ShaderType::FRAGMENT));
	}

	INSTANTIATE_TEST_SUITE_P(
		MinimizerGlsl,
		MinimazerGlslTest,
		testing::Values(
			"int ofpdsayuasdoahdsa = 1; void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s()}",
			"[[__minimazer_skip]] int ofpdsayuasdoahdsa = 1; [[__minimazer_skip]] void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s(); ofpdsayuasdoahdsa = 38658243;}",
			"int a = 1;void main(){}",
			"[[__glsl_in]] int a;[[__glsl_out]] int b;[[__glsl_uniform]] int c;[[__glsl_layout_in(0)]] int ausyadgt8asd87ads;void main(){}"
			)
	);
};