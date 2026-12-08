#include "diagnostic_reporters.hpp"

#include <iostream>
#include <fmt/color.h>
#include <fmt/core.h>

void shader_precompiler::PrintDiagnostic::report(const shader_precompiler::Error& error) {
	fmt::dynamic_format_arg_store<fmt::format_context> store;

	store.push_back(fmt::arg("level", Error::levelToString(error.level)));
	store.push_back(fmt::arg("error_code", (std::size_t)error.code));
	store.push_back(fmt::arg("text", fmt::vformat(shader_precompiler::locales::getString(locale, error.code), error.args)));
	store.push_back(fmt::arg("location", error.location.transform([](auto& loc) {return static_cast<std::string>(loc); }).value_or("")));

	//store.push_back(fmt::arg("level_color", fmt::fg(Error::levelToColor(error.level))));
	//store.push_back(fmt::arg("white", fmt::fg(fmt::color::white)));

	fmt::vprint("{location} {level}: {error_code} {text}\n", store);
	
	hasErrors_ = true;
}