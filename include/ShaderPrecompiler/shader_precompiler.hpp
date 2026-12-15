#pragma once

#include <string>
#include <functional>

#include <fmt/args.h>
#include <fmt/color.h>
#include <magic_enum/magic_enum.hpp>

namespace shader_precompiler {

	enum class ShaderLanguages {
		GLSL,
		GLES
	};

	struct Location {
		std::size_t line{};
		std::size_t column{};
		Location() = default;
		Location(std::size_t line, std::size_t column) : line(line), column(column) {}
		std::string toString() const
		{
			return std::to_string(line) + ":" + std::to_string(column);
		}

		operator std::string() const
		{
			return toString();
		}

		bool operator==(const Location& token) const = default;
		bool operator!=(const Location& token) const = default;
	};

#define __throw_out_of_range() throw std::out_of_range("out_of_range " + std::string(__func__))
#define __SWITCH_DEFAULT default: __throw_out_of_range();

	struct Error
	{
		enum class ErrorCodes {
			// LEXER
			UNEXPECTED_CHAR = 1000,
			NO_NUMBER_AFTER_E,

			//PRECOMPILER
			DELETING_BY_DEFINE = 2000,
			LEVEL_DIRECTIVE,
			UNEXPECTED_DIRECTIVE,
			NO_DIRECTIVE_NAME,
			UNEXPECTED_MACRO_NAME,
			UNEXPECTED_TOKEN,
			CANT_OPEN_FILE,
			UNEXPECTED_TOKEN_AFTER_INCLUDE,
			TOKENS_AFTER_DIRECTIVE_AND_BEFORE_NEW_LINE,

			//AST
			UNEXPECTED_START_TOKEN = 3000,
			NO_CLOSE_ATTRIBUTE_TOKEN,
			NO_CLOSE_BRACKET_TOKEN,
			MISSING_PERIOD_COMMA,
			TYPE_ALONE,
			IS_NOT_A_NUMBER,
			LARGER_THAN_NUMBER,
			PARSED_NOT_ALL_NUMBER,

			//SEMANTIC
			UNDEFINDED_TYPE = 4000,
			UNDEFINDED_VARIABLE,
			UNDEFINDED_FUNCTION,
			TOKEN_IS_NULL,
			REDEFINITION_VARIABLE,
			REDEFINITION_FUNCTION,

			//GLSL
			MULTIPLE_ATTRIBUTES = 5000,
			LAYOUT_IN_INVALID_PARAMS,

			//VALIDATOR
			VERTEX_LOG = 6000,
			FRAGMENT_LOG,
			PROGRAM_LOG,
		};

		enum class Stage
		{
			PREPROCESSOR,
			LEXER,
			AST,
			MINIMAZER,
			SEMANTIC_AMALIZITER,
			GLSL,
			VALIDATOR
		};
		enum class Level {
			INFO,
			WARNING,
			ERROR,
			FATAL
		};
		static constexpr std::string stageToLetter(const Stage& stage) {
			switch (stage) {
				case Stage::PREPROCESSOR: 
					return "P";
				case Stage::LEXER:
					return "L";
				case Stage::AST:
					return "A";
				case Stage::MINIMAZER:
					return "M";
				case Stage::SEMANTIC_AMALIZITER:
					return "SA";
				case Stage::GLSL:
					return "GLSL";
				case Stage::VALIDATOR:
					return "V";
					__SWITCH_DEFAULT
			}
		}
		static constexpr char levelToLetter(const Level& stage) {
			return magic_enum::enum_name(stage)[0];
		}
		static constexpr std::string_view levelToString(const Level& stage) {
			return magic_enum::enum_name(stage);
		}
		static constexpr fmt::color levelToColor(const Level& stage) {
			switch (stage) {
			case Level::ERROR: return fmt::color::red;
			case Level::WARNING: return fmt::color::yellow;
			case Level::FATAL: return fmt::color::medium_violet_red;
			case Level::INFO: return fmt::color::blue;
			__SWITCH_DEFAULT
			}
		}
		Stage stage{};
		Level level{};
		ErrorCodes code{};

		::fmt::dynamic_format_arg_store<fmt::format_context> args{};

		template<typename... Args>
		static constexpr inline auto makeStore(Args&&... args) {
			fmt::dynamic_format_arg_store<fmt::format_context> store;
			(store.push_back(args), ...);
			return store;
		}

		std::optional<Location> location{};

		Error() = default;

		Error(Level level, Stage stage, ErrorCodes code, ::fmt::dynamic_format_arg_store<fmt::format_context> args, std::optional<Location> location = std::nullopt) :
			code(code), stage(stage), args(std::move(args)), level(level), location(location) {};

		Error(Level level, Stage stage, ErrorCodes code, ::fmt::dynamic_format_arg_store<fmt::format_context> args, std::size_t line, std::size_t column) :
			Error(level, stage, code, std::move(args), Location(line, column)) {};

#define PRINT_ERROR_DEFINE(STAGE) \
		inline void printError(shader_precompiler::Error::Level level, shader_precompiler::Error::ErrorCodes code, ::fmt::dynamic_format_arg_store<fmt::format_context> args, shader_precompiler::Location location) { \
			reporter.report(shader_precompiler::Error{ \
				level, STAGE, code, std::move(args), location }); \
		} \
		inline void printError(shader_precompiler::Error::Level level, shader_precompiler::Error::ErrorCodes code, ::fmt::dynamic_format_arg_store<fmt::format_context> args, shader_precompiler::lexer::Token token) { \
			printError( \
				level, code, std::move(args), token.location \
			); \
		}
	};

	class IDiagnosticReporter {
	public:
		virtual ~IDiagnosticReporter() = default;

		virtual void report(const Error& error) = 0;
	};

	class StageReporter {
		IDiagnosticReporter& reporter;
		Error::Stage stage;
	protected:
		StageReporter(IDiagnosticReporter& reporter, Error::Stage stage) : reporter(reporter), stage(stage) {}

		inline void printError(shader_precompiler::Error::Level level, shader_precompiler::Error::ErrorCodes code, ::fmt::dynamic_format_arg_store<fmt::format_context> args, std::optional<Location> location = std::nullopt) {
			reporter.report(shader_precompiler::Error{
				level, stage, code, std::move(args), location });
		}
	};

	enum class ShaderType
	{
		VERTEX,
		FRAGMENT
	};


	template<std::invocable Callable>
	class ScopeExit {
	public:
		explicit ScopeExit(Callable call) : call(std::move(call)) {}
		~ScopeExit() {
			std::invoke(call);
		}
		ScopeExit(const ScopeExit&) = delete;
		ScopeExit& operator=(const ScopeExit&) = delete;

	private:
		Callable call;
	};
};