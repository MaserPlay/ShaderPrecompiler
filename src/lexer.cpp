#include "lexer.hpp"

#include <cctype>
#include <ranges>
#include <algorithm>

static bool isOperator(char sym) {
	return std::ranges::any_of(std::string("+-*/=%&^|!?<>.[]"), [sym](const char& this_char) {return this_char == sym; });
}

static bool isSymbol(char sym) {
	return std::ranges::any_of(std::string(";,(){}\""), [sym](const char& this_char) {return this_char == sym; });
}

static bool isIdentifier(char sym) {
	return std::ranges::any_of(std::string("_$"), [sym](const char& this_char) {return this_char == sym; }) || std::isalpha(sym);
}

std::optional<shader_precompiler::lexer::Token> shader_precompiler::lexer::LexerStream::next() {

	char nextChar;

	// skip white space
	while (!eof()) {
		nextChar = peekChar();

		if (nextChar == '\n' || !std::isspace(nextChar)) {
			break;
		}
		else {
			getChar();
		}
	}

	if (eof()) return std::nullopt;
	if (nextChar == '#') return readDirective();
	if (nextChar == '\"') return readString();
	if (nextChar == '.') {
		getChar();

		if (std::isdigit(peekChar())) {
			return readNumber(".");
		}

		return readOperator(".");
	}
	if (nextChar == '/') {
		getChar();

		nextChar = peekChar();
		if (peekChar() == '/' || peekChar() == '*') {
			return readCommentStartSlash();
		}

		return readOperator("/");
	}
	if (nextChar == '\n') {
		getChar();
		return createToken(Token::Type::NewLine, "\n");
	}
	if (std::isdigit(nextChar)) return readNumber();
	if (isSymbol(nextChar)) return readSymbol();
	if (isOperator(nextChar)) return readOperator();
	if (isIdentifier(nextChar)) return readIdentifier();


	shader_precompiler::lexer::Token error( (shader_precompiler::lexer::Token::Type) - 1, std::string{ getChar() }, line, column );

	printError(shader_precompiler::Error::Level::WARNING, shader_precompiler::Error::ErrorCodes::UNEXPECTED_CHAR, shader_precompiler::Error::makeStore(nextChar), error);

	return error;
}

shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readCommentStartSlash() {
	std::string buffer = "/";
	bool isMultiLine = (peekChar() == '*');
	bool lastSymbolStar = false;
	char c = peekChar();

	if (isMultiLine) {
		while (!eof()) {

			buffer += getChar();

			if (lastSymbolStar && c == '/') {
				break;
			}

			lastSymbolStar = c == '*';

			c = peekChar();
		}
	}
	else {
		while (!eof()) {

			if (c == '\n') {
				break;
			}

			buffer += getChar();
			c = peekChar();
		}
	}

	return createToken(Token::Type::Comment, buffer);
}
shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readNumber(std::string_view prefix) {
	std::string buffer(prefix);
	bool wasDot = prefix.find('.') != std::string::npos;
	bool wasNumber = std::ranges::any_of(buffer, [](unsigned char ch) { return std::isdigit(ch) != 0; });

	auto createTkn = [&buffer, this]() {return createToken(Token::Type::Number, buffer); };

	char next = peekChar();

	while (!eof()) {
		next = peekChar();

		if (next == '.') {
			if (wasDot) {
				break;
			}
			wasDot = true;
		} else if (!std::isdigit(next)) {
			break;
		}

		wasNumber = true;
		buffer += getChar();
	}

	if (eof()) {
		return createTkn();
	}

	next = peekChar();
	if (std::tolower(next) != 'e') {
		return createTkn();
	}
	buffer += getChar();

	next = peekChar();
	if (std::tolower(next) == '-' || std::tolower(next) == '+') {
		buffer += getChar();
	}

	next = peekChar();
	if (!std::isdigit(next)) {
		printError(Error::Level::ERROR, Error::ErrorCodes::NO_NUMBER_AFTER_E, Error::makeStore(), Location(line, column));
	}
	while (!eof()) {
		next = peekChar();

		if (!std::isdigit(next)) {
			break;
		}

		buffer += getChar();
	}

	return createTkn();
}

shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readIdentifier() {
	std::string buffer{};

	while (!eof()) {
		char c = peekChar();

		if (!isIdentifier(c) && !std::isdigit(c)) {
			break;
		}

		buffer += getChar();
	}

	return createToken(Token::Type::Identifier, buffer);
}
shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readDirective() {
	std::string buffer{};

	buffer += getChar();

	while (!eof()) {
		char c = peekChar();

		if (!isIdentifier(c)) {
			break;
		}

		buffer += getChar();
	}

	return createToken(Token::Type::Directive, buffer);
}
shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readString() {
	std::string buffer{};

	buffer += getChar();

	while (!eof()) {
		char c = peekChar();

		buffer += getChar();

		if (c == '\"' || c == '\n') {
			break;
		}
	}

	return createToken(Token::Type::String, buffer);
}

shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readSymbol(std::string prefix) {
	if (prefix.empty()) {
		return createToken(Token::Type::Symbol, std::string{ getChar() });
	}
	else {
		return createToken(Token::Type::Symbol, prefix);
	}
}

shader_precompiler::lexer::Token shader_precompiler::lexer::LexerStream::readOperator(std::string prefix) {
	std::string buffer = prefix;

	while (!eof()) {
		char c = peekChar();

		if (!isOperator(c)) {
			break;
		}

		buffer += getChar();
	}

	return createToken(Token::Type::Operator, buffer);
}