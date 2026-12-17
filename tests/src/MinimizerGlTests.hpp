#include "../common.hpp"

#include "minimazer.hpp"
#include "to_gl.hpp"
#include "validator.hpp"
#include "semantic.hpp"
#include "diagnostic_reporters.hpp"

namespace tests::minimaser_glsl {

	using Params = std::tuple<std::string, shader_precompiler::ShaderType, std::size_t>;

	class MinimazerGlTest : public ::testing::TestWithParam<std::tuple<Params, shader_precompiler::GlVisitor::Type>> {};

	TEST_P(MinimazerGlTest, IsCompilatable) {

		const auto& [params, visitorType] = GetParam();
		const auto& [code, shaderType, minimazedSize] = params;

		shader_precompiler::PrintDiagnostic pr(shader_precompiler::locales::Locales::ENGLISH);
		shader_precompiler::CalcDiagnostic da(pr);

		std::istringstream iss(code);

		shader_precompiler::lexer::LexerStream tokenStream(iss, da);

		shader_precompiler::precompiler::PrecompilerLexerStream afterPreprocessor(tokenStream, da, emptyFileFactory, shader_precompiler::precompiler::Context{});

		shader_precompiler::ast::AstParser ast(afterPreprocessor, da);

		shader_precompiler::visitors::MinimazerVisitor min(ast, da);

		std::stringstream minmisatedCode;
		shader_precompiler::GlVisitor glsl(min, da, minmisatedCode, visitorType);

		glsl.generate();

		shader_precompiler::Validator validator(da);

		ASSERT_TRUE(validator.checkShader(minmisatedCode, shaderType)) << ::testing::PrintToString(minmisatedCode.str());
		ASSERT_GE(minimazedSize, minmisatedCode.str().size());
	}

	INSTANTIATE_TEST_SUITE_P(
		MinimizerGl,
		MinimazerGlTest,
		testing::Combine(
			testing::Values(
				Params(
					"int ofpdsayuasdoahdsa = 1; void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s();}", 
					shader_precompiler::ShaderType::FRAGMENT,
					86
				),
				Params(
					"[[__minimazer_skip]] int ofpdsayuasdoahdsa = 1; [[__minimazer_skip]] void dosihaa8ysdgayd8s(){ofpdsayuasdoahdsa = 10100101;} void main(){dosihaa8ysdgayd8s(); ofpdsayuasdoahdsa = 38658243;}", 
					shader_precompiler::ShaderType::FRAGMENT,
					177
				),
				Params(
					"void dosihaa8ysdgayd8s(){} void main(){}",
					shader_precompiler::ShaderType::FRAGMENT,
					53
				),
				Params(
					"int a = 1;void main(){}", 
					shader_precompiler::ShaderType::FRAGMENT,
					61
				),
				Params(
					"void a(){}void b(){a();}void main(){}",
					shader_precompiler::ShaderType::FRAGMENT,
					53
				),
				Params(
					"[[__glsl_in]] int a;[[__glsl_out]] float b;[[__glsl_uniform]] int c;[[__glsl_layout_in(0)]] int ausyadgt8asd87ads;void main(){}", 
					shader_precompiler::ShaderType::VERTEX,
					177
				)
			),
			testing::ValuesIn(magic_enum::enum_values<shader_precompiler::GlVisitor::Type>())
		)
	);
};