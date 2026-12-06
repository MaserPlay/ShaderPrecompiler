#pragma once

#include <string>
#include <string_view>
#include <iostream>
#include <sstream>

#include "shader_precompiler.hpp"

namespace shader_precompiler {
	class Validator : protected StageReporter {
	public:
		Validator(IDiagnosticReporter& reporter);
		~Validator();

		enum class ShaderType
		{
			VERTEX,
			FRAGMENT
		};

		// return : isSuccess
		bool check(std::istream& vertex, std::istream& fragment);
		bool checkShader(std::istream& code, ShaderType type);
	};
}