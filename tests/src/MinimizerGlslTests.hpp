#include "../common.hpp"

#include "minimazer.hpp"
#include "to_glsl.hpp"
#include "validator.hpp"
#include "semantic.hpp"
#include "diagnostic_reporters.hpp"

namespace tests::minimaser_glsl {

	using Params = std::pair<std::string, shader_precompiler::Validator::ShaderType>;

	class MinimazerGlslTest : public ::testing::TestWithParam<Params> {};

	TEST_P(MinimazerGlslTest, IsCompilatable) {

		const auto& [code, shaderType] = GetParam();

		shader_precompiler::PrintDiagnostic pr(shader_precompiler::locales::Locales::ENGLISH);
		shader_precompiler::CalcDiagnostic da(pr);

		std::istringstream iss(code);

		shader_precompiler::lexer::LexerStream tokenStream(iss, da);

		shader_precompiler::precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, da, emptyFileFactory, shader_precompiler::precompiler::Context{});

		shader_precompiler::ast::AstParser ast(afterPreprocessor, da);

		shader_precompiler::visitors::MinimazerVisitor min(ast, da);

		std::stringstream minmisatedCode;
		shader_precompiler::GlslVisitor glsl(min, da, minmisatedCode);

		glsl.generate();

		shader_precompiler::Validator validator(da);

		ASSERT_TRUE(validator.checkShader(minmisatedCode, shaderType)) << ::testing::PrintToString(minmisatedCode.str());
	}

	INSTANTIATE_TEST_SUITE_P(
		MinimizerGlsl,
		MinimazerGlslTest,
		testing::Values(
			Params("int ofpdsayuasdoahdsa = 1; void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s();}", shader_precompiler::Validator::ShaderType::FRAGMENT),
			Params("[[__minimazer_skip]] int ofpdsayuasdoahdsa = 1; [[__minimazer_skip]] void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s(); ofpdsayuasdoahdsa = 38658243;}", shader_precompiler::Validator::ShaderType::FRAGMENT),
			Params("int a = 1;void main(){}", shader_precompiler::Validator::ShaderType::FRAGMENT),
			Params("[[__glsl_in]] int a;[[__glsl_out]] int b;[[__glsl_uniform]] int c;[[__glsl_layout_in(0)]] int ausyadgt8asd87ads;void main(){}", shader_precompiler::Validator::ShaderType::VERTEX)
			)
	);
};