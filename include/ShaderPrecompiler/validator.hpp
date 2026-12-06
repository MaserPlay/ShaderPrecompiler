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

		Validator(Validator&&) noexcept = default;
		Validator(const Validator&) = delete;

		Validator& operator=(Validator&&) noexcept = default;
		Validator& operator=(const Validator&) = delete;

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