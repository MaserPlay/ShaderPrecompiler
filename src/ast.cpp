#include "ast.hpp"

#include <limits>
#include <ranges>
#include <algorithm>
#include <charconv>
#include <iomanip>

#include "utils/unique_ptr_casts.hpp"

shader_precompiler::ast::TreeResult shader_precompiler::ast::AstParser::processTree() {
	std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Node>> base {};

	while (auto next = from.peek()) {

		std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes = {};

		while (auto attr = parseAttributes()) {
			attributes.push_back(std::move(attr));
		}

		if (auto decl = parseDeclaration(std::move(attributes)))
		{
			base.push_back(std::move(decl));
		} else if (auto stmt = parseExpression(parsePrimary()))
		{
			base.push_back(std::move(stmt));
			parsePeriodComma(*next);
		}
		else {
			printError(shader_precompiler::Error::Level::WARNING, shader_precompiler::Error::ErrorCodes::UNEXPECTED_START_TOKEN, shader_precompiler::Error::makeStore(next->toDebugString()), *next);
			from.get();
		}
	}

	return base;
}

void shader_precompiler::ast::AstParser::parsePeriodComma(shader_precompiler::lexer::Token fallbackToken) {
	auto period_comma = from.peek();
	if (
		period_comma &&
		period_comma->type == shader_precompiler::lexer::Token::Type::Symbol &&
		period_comma->text == ";"
		)
	{
		from.get();
	}
	else {
		if (period_comma) {
			printError(shader_precompiler::Error::Level::WARNING, shader_precompiler::Error::ErrorCodes::MISSING_PERIOD_COMMA, shader_precompiler::Error::makeStore(), *period_comma);
		}
		else {
			printError(shader_precompiler::Error::Level::WARNING, shader_precompiler::Error::ErrorCodes::MISSING_PERIOD_COMMA, shader_precompiler::Error::makeStore(), fallbackToken);
		}
	}
}

static bool isSingle(shader_precompiler::lexer::Token::Type t) {
	return t == shader_precompiler::lexer::Token::Type::Identifier ||
		t == shader_precompiler::lexer::Token::Type::Number ||
		t == shader_precompiler::lexer::Token::Type::String;
}

static constexpr short k_index_precedence = 6;

static std::optional<shader_precompiler::ast::OperatorInfo> operatorTypeFromToken(const std::string& text) {
	for (const auto& info : shader_precompiler::ast::operatorsInfo) {
		if (info.symbol == text)
			return info;
	}
	return std::nullopt;
}

std::unique_ptr<shader_precompiler::ast::nodes::CodeBlock> shader_precompiler::ast::AstParser::parseCodeBlock() {

	auto first = from.peek();
	if (!(first && (first->type == shader_precompiler::lexer::Token::Type::Symbol &&
		first->text == "{"))) {
		return NULL;
	}
	from.get();

	auto block = std::make_unique< shader_precompiler::ast::nodes::CodeBlock>();
	block->location = first->location;

	while (auto next = from.peek()) {

		if (next->type == shader_precompiler::lexer::Token::Type::Symbol &&
			next->text == "}") {
			from.get();
			break;
		}

		if (auto re = parseIfElse())
		{
			block->expressions.push_back(std::move(re));
		}
		else if (auto re = parseReturn(*next))
		{
			block->expressions.push_back(std::move(re));
		}
		else if (auto stmt = parseExpressionPeriodComma(parsePrimary(), *next))
		{
			block->expressions.push_back(std::move(stmt));
		}
		else if (auto decl = parseDeclaration())
		{
			block->expressions.push_back(std::move(decl));
		}
		else {
			printError(shader_precompiler::Error::Level::WARNING, shader_precompiler::Error::ErrorCodes::UNEXPECTED_START_TOKEN, shader_precompiler::Error::makeStore(next->toDebugString()), *next);
			from.get();
		}
	}

	return block;
}
std::unique_ptr<shader_precompiler::ast::nodes::Return> shader_precompiler::ast::AstParser::parseReturn(shader_precompiler::lexer::Token fallbackToken) {
	auto token = from.peek();
	if (!(token &&
		token->type == shader_precompiler::lexer::Token::Type::Identifier &&
		token->text == "return")) {
		return NULL;
	}
	from.get();

	auto return_ = std::make_unique<shader_precompiler::ast::nodes::Return>();

	return_->value = parseExpression(parsePrimary());

	parsePeriodComma(fallbackToken);

	return (return_);
}
std::unique_ptr<shader_precompiler::ast::nodes::NumberExpr> shader_precompiler::ast::AstParser::parseNumber(shader_precompiler::lexer::Token token) {
	bool isFloat = std::ranges::any_of(token.text, [](const char& ch) {return ch == '.' || std::tolower(ch) == 'e'; });
	
	shader_precompiler::ast::nodes::NumberExpr::Number num{};
	auto tryParse = [&token, &num, this]<typename T>
		requires std::integral<T> || std::floating_point<T>
		(T start) {
		num = start;
		auto [ptr, ec] = std::from_chars(token.text.data(), token.text.data() + token.text.size(), std::get<T>(num));

		if (ptr != (token.text.data() + token.text.size())) 
		{
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::PARSED_NOT_ALL_NUMBER, shader_precompiler::Error::makeStore(std::string(ptr)), token);
		} 
		else if (ec == std::errc::invalid_argument)
		{
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::IS_NOT_A_NUMBER, shader_precompiler::Error::makeStore(), token);
		}
		else if (ec == std::errc::result_out_of_range)
		{
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::LARGER_THAN_NUMBER, shader_precompiler::Error::makeStore(), token);
		}
	};

	if (isFloat) {
		tryParse(0.f);
	}
	else {
		tryParse(std::size_t(0));
	}

	auto ret = std::make_unique<
		shader_precompiler::ast::nodes::NumberExpr
	>(num);
	ret->location = token.location;
	return ret;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseSingle() {
	auto token = from.peek();
	std::unique_ptr<shader_precompiler::ast::nodes::Node> ret = NULL;

	if (token && isSingle(token->type)) {
		from.get();

		if (token->type == shader_precompiler::lexer::Token::Type::Number) {
			ret = std::move(parseNumber(*token));
		}
		else {
			ret = std::make_unique<
				shader_precompiler::ast::nodes::Identifier
			>(token->text);
			ret->location = token->location;
		}
	}
	return ret;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseDeclaration(std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes) {

	auto firstToken = from.peek();

	if (!firstToken ||
		firstToken->type != shader_precompiler::lexer::Token::Type::Identifier) {
		return NULL;
	}

	auto first = parseSingle();

	auto secondToken = from.peek();

	if (!secondToken ||
		secondToken->type != shader_precompiler::lexer::Token::Type::Identifier) {
		// first уже съеден из потока — доразбираем его здесь как вызов функции
	// или обычное выражение, а не теряем.
		auto id = dynamic_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(first);
		if (id) {
			if (auto call = parseFunctionCall(id)) {
				return parseExpressionPeriodComma(std::move(call), *firstToken);
			}
			return parseExpressionPeriodComma(std::move(id), *firstToken);
		}
		return parseExpressionPeriodComma(std::move(first), *firstToken);
	}

	auto second = parseSingle();

	auto thirdToken = from.peek();

	if (!thirdToken ||
		*thirdToken == shader_precompiler::lexer::Token(shader_precompiler::lexer::Token::Type::Symbol, ";")) {
		return parseVariableInitializationPeriodComma(*secondToken, std::move(first), std::move(second), std::move(attributes));
	}

	if (thirdToken->type == shader_precompiler::lexer::Token::Type::Symbol &&
		thirdToken->text == "(") {
		return parseFunction(std::move(first), std::move(second), std::move(attributes));
	}
	else {
		return parseExpressionPeriodComma(parseVariableInitialization(std::move(first), std::move(second), std::move(attributes)), *thirdToken);
	}
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseFunction(std::unique_ptr<shader_precompiler::ast::nodes::Node> returnType, std::unique_ptr<shader_precompiler::ast::nodes::Node> name , std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes) {
	auto funcDeclInit = std::make_unique<shader_precompiler::ast::nodes::FuncDeclaration>();
	funcDeclInit->location = returnType->location;
	funcDeclInit->returnType = static_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(returnType);
	funcDeclInit->name = static_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(name);
	funcDeclInit->attributes = std::move(attributes);

	auto nextToken = from.peek();

	if (!nextToken || *nextToken != shader_precompiler::lexer::Token(shader_precompiler::lexer::Token::Type::Symbol, "(")) {
		return funcDeclInit;
	}
	from.get();

	while (true) {
		auto firstToken = from.peek();

		if (firstToken && firstToken->type == shader_precompiler::lexer::Token::Type::Identifier) {
		}
		else {
			break;
		}

		auto first = parseSingle();

		auto secondToken = from.peek();

		if (secondToken && secondToken->type == shader_precompiler::lexer::Token::Type::Identifier) {
		}
		else {
			printError(shader_precompiler::Error::Level::INFO, shader_precompiler::Error::ErrorCodes::TYPE_ALONE, shader_precompiler::Error::makeStore(firstToken->toDebugString()), *firstToken);
			return funcDeclInit;
		}

		auto second = parseSingle();

		funcDeclInit->params.push_back(parseVariableInitialization(std::move(first), std::move(second)));

		auto commaToken = from.peek();
		if (!(commaToken && commaToken->type == shader_precompiler::lexer::Token::Type::Symbol &&
			commaToken->text == ",")) {
			break;
		}
		from.get();
	}

	auto bracketToken = from.peek();
	if (!bracketToken || *bracketToken != shader_precompiler::lexer::Token(shader_precompiler::lexer::Token::Type::Symbol, ")")) {
		if (bracketToken) {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *bracketToken);
		}
		else {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *nextToken);
		}
	}
	from.get();

	auto code = parseCodeBlock();

	if (!code) {
		parsePeriodComma(*bracketToken);
		return funcDeclInit;
	}

	auto funcInit = std::make_unique<shader_precompiler::ast::nodes::Func>();

	funcInit->declaration = std::move(funcDeclInit);
	funcInit->location = code->location;
	funcInit->code = std::move(code);

	return funcInit;
}
std::unique_ptr<shader_precompiler::ast::nodes::VariableInitialization> shader_precompiler::ast::AstParser::parseVariableInitialization(std::unique_ptr<shader_precompiler::ast::nodes::Node> type, std::unique_ptr<shader_precompiler::ast::nodes::Node> name, std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes) {
	auto varInit = std::make_unique<shader_precompiler::ast::nodes::VariableInitialization>();
	varInit->location = type->location;
	varInit->type = static_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(type);
	varInit->name = static_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(name);
	varInit->attributes = std::move(attributes);

	return varInit;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseBrackets() {

	auto open = from.peek();

	if (!(open &&
		open->type == shader_precompiler::lexer::Token::Type::Symbol &&
		open->text == "(")) {
		return NULL;
	}
	from.get();

	auto expr = parseExpression(parsePrimary());

	auto close = from.peek();

	if (!(close &&
		close->type == shader_precompiler::lexer::Token::Type::Symbol &&
		close->text == ")")) {
		if (close) {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *close);
		}
		else {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *open);
		}
	}
	else {
		from.get();
	}

	return expr;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseIfElse() {

	auto ifToken = from.peek();
	if (!(ifToken &&
		ifToken->type == shader_precompiler::lexer::Token::Type::Identifier &&
		ifToken->text == "if")) {
		return NULL;
	}
	from.get();

	auto node = std::make_unique<shader_precompiler::ast::nodes::IfElse>();

	node->location = ifToken->location;
	node->ifCondition = parseBrackets();
	node->thenBranch = parseCodeBlock();

	auto elseToken = from.peek();
	if (!(elseToken &&
		elseToken->type == shader_precompiler::lexer::Token::Type::Identifier &&
		elseToken->text == "else")) {
		return node;
	}
	from.get();

	auto elseIfToken = from.peek();
	if (elseIfToken &&
		elseIfToken->type == shader_precompiler::lexer::Token::Type::Identifier &&
		elseIfToken->text == "if") {
		node->elseBranch = parseIfElse();
	}
	else {
		node->elseBranch = parseCodeBlock();
	}

	return node;
}
std::unique_ptr<shader_precompiler::ast::nodes::Attribute> shader_precompiler::ast::AstParser::parseAttributes() {
	auto open = from.peek();
	if (!(open &&
		open->type == shader_precompiler::lexer::Token::Type::Operator &&
		open->text == "[[")) {
		return NULL;
	}
	from.get();

	auto node = std::make_unique<shader_precompiler::ast::nodes::Attribute>();

	node->location = open->location;
	auto value = parsePrimary();

	if (auto idValue = dynamic_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(value); idValue != NULL) {
		node->value = parseFunctionCall(idValue);
		if (node->value == NULL) {
			node->value = std::move(idValue);
		}
	}
	else {
		node->value = std::move(value);
	}

	auto close = from.peek();
	if (!(close &&
		close->type == shader_precompiler::lexer::Token::Type::Operator &&
		close->text == "]]")) {
		if (close) {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_ATTRIBUTE_TOKEN, shader_precompiler::Error::makeStore(), *close);
		}
		else {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_ATTRIBUTE_TOKEN, shader_precompiler::Error::makeStore(), *open);
		}
		return node;
	}
	from.get();
	return node;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parsePrimary() {
	if (auto curr = parseBrackets())
	{
		return (std::move(curr));
	}

	if (auto curr = parseSingle())
	{
		if (auto id = dynamic_unique_cast_ptr<shader_precompiler::ast::nodes::Identifier>(std::move(curr)); id != NULL) {
			auto ret = parseFunctionCall(id);
			if (ret != NULL) {
				return ret;
			}
			auto next = from.peek();
			if (next && next->type == shader_precompiler::lexer::Token::Type::Identifier) {
				return parseVariableInitialization(std::move(id), parseSingle());
			}
			return id;
		}
		else {
			return std::move(curr);
		}
	}
	return NULL;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseFunctionCall(std::unique_ptr<shader_precompiler::ast::nodes::Identifier>& name) {

	if (!name) return NULL;

	auto nextToken = from.peek();

	auto func = std::make_unique<shader_precompiler::ast::nodes::FuncCall>();

	if (!nextToken || *nextToken != shader_precompiler::lexer::Token(shader_precompiler::lexer::Token::Type::Symbol, "(")) {
		return NULL;
	}
	from.get();
	func->location = name->location;
	func->name = std::move(name);

	while (true) {
		auto firstToken = from.peek();

		if (firstToken) {
		}
		else {
			break;
		}

		auto first = parseExpression(parsePrimary());

		if (first != NULL)
		{
			func->params.push_back(std::move(first));
		}

		auto commaToken = from.peek();
		if (!(commaToken && commaToken->type == shader_precompiler::lexer::Token::Type::Symbol &&
			commaToken->text == ",")) {
			break;
		}
		from.get();
	}

	auto bracketToken = from.peek();
	if (!bracketToken || *bracketToken != shader_precompiler::lexer::Token(shader_precompiler::lexer::Token::Type::Symbol, ")")) {
		if (bracketToken) {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *bracketToken);
		}
		else {
			printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *nextToken);
		}
	}
	from.get();

	return func;
}
std::unique_ptr<shader_precompiler::ast::nodes::Node> shader_precompiler::ast::AstParser::parseExpression(std::unique_ptr<shader_precompiler::ast::nodes::Node> left_, int minPrec) {

	if (!left_) return NULL;

	std::unique_ptr<shader_precompiler::ast::nodes::Node> left = std::move(left_);

	while (true)
	{
		auto op1 = from.peek();
		if (!op1) {
			break;
		}
		
		if (op1->type != shader_precompiler::lexer::Token::Type::Operator) {
			break;
		}

		if (op1->text == "[") {
			if (k_index_precedence < minPrec) break;

			from.get(); // eat '['

			auto indexExpr = parseExpression(parsePrimary());

			auto closeToken = from.peek();
			if (!closeToken || closeToken->text != "]") {
				if (closeToken) {
					printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *closeToken);
				}
				else {
					printError(shader_precompiler::Error::Level::ERROR, shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN, shader_precompiler::Error::makeStore(), *op1);
				}
			}
			else {
				from.get(); // eat ']'
			}

			auto operator_ = std::make_unique<shader_precompiler::ast::nodes::Operator>();
			operator_->op = shader_precompiler::ast::nodes::Operator::Type::INDEX;
			operator_->left = std::move(left);
			operator_->right = std::move(indexExpr);
			operator_->location = op1->location;

			left = std::move(operator_);
			continue;
		}

		auto opInfo = operatorTypeFromToken(op1->text);
		if (!opInfo) {
			break;
		}

		left->location = op1->location;

		auto& op = op1->text;

		short prec = opInfo->precedence;

		if (prec < minPrec) break;

		from.get();

		auto right = parseExpression(parsePrimary(), prec + 1);

		auto operator_ = std::make_unique<shader_precompiler::ast::nodes::Operator>();


		operator_->op = opInfo->type;
		operator_->left = std::move(left);
		operator_->right = std::move(right);

		left = std::move(operator_);
	}
	return left;
}