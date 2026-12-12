#pragma once

#include <string>
#include <type_traits>
#include <variant>

#include "lexer.hpp"
#include "shader_precompiler.hpp"

namespace shader_precompiler::ast {

	namespace nodes {
		class CodeBlock;
		class Identifier;
		class Return;
		class Attribute;
		class VariableInitialization;
		class IfElse;
		class Operator;
		class FuncDeclaration;
		class FuncCall;
		class Func;
		class NumberExpr;
	};

	class VisitorBase {
	public:
		virtual void visit(nodes::CodeBlock& node) = 0;
		virtual void visit(nodes::Identifier& node) = 0;
		virtual void visit(nodes::Return& node) = 0;
		virtual void visit(nodes::Attribute& node) = 0;
		virtual void visit(nodes::VariableInitialization& node) = 0;
		virtual void visit(nodes::IfElse& node) = 0;
		virtual void visit(nodes::Operator& node) = 0;
		virtual void visit(nodes::FuncDeclaration& node) = 0;
		virtual void visit(nodes::FuncCall& node) = 0;
		virtual void visit(nodes::Func& node) = 0;
		virtual void visit(nodes::NumberExpr& node) = 0;
	};

	namespace nodes {
		struct Node {
			virtual ~Node() = default;
			virtual std::string toDebugString(std::size_t nesting) const = 0;
			template<class N>
			inline bool operator==(const N& b) const {
				static_assert(std::is_base_of_v<Node, N>);
				return this->equals(b);
			}
			template<class N>
			inline bool operator!=(const N& b) const {
				static_assert(std::is_base_of_v<Node, N>);
				return !this->equals(b);
			}
			virtual void accept(VisitorBase& base) = 0;

			Location location {};

		protected:
			virtual bool equals(const Node& other) const = 0;
			inline static std::string ident(const std::size_t nesting) {
				return std::string(nesting, '\t');
			}

			template<class N, class E>
			inline static bool nodeEq(const std::unique_ptr<N>& a,
				const std::unique_ptr<E>& b)
			{
				static_assert(std::is_base_of_v<Node, E>);
				static_assert(std::is_base_of_v<Node, N>);
				if (!a || !b)
					return a == b;

				return *a == *b;
			}
			template<class T>
			inline static std::string unique_ptr_to_debug_string(const std::unique_ptr<T>& input, const std::size_t nesting) {
				static_assert(std::is_base_of_v<Node, T>);
				if (input) {
					return input->toDebugString(nesting);
				}
				else {
					return ident(nesting) + "NULL";
				}
			}
			template<class T>
			inline static std::string unique_ptr_vector_to_debug_string(const std::vector<std::unique_ptr<T>>& input, const std::string name, const std::size_t nesting) {
				static_assert(std::is_base_of_v<Node, T>);
				std::string final;
				if (input.empty()) {
					final += (ident(nesting) + name + "_EMPTY\n");
				}
				else {
					final += (ident(nesting) + name + ":\n");
					for (auto& e : input)
					{
						if (e) {
							final += (unique_ptr_to_debug_string(e, nesting + 1) + '\n');
						}
					}
				}
				return final;
			}

			template<class T>
			inline static bool vectorEquals(const std::vector<std::unique_ptr<T>>& a,
				const std::vector<std::unique_ptr<T>>& b) {
				static_assert(std::is_base_of_v<Node, T>);

				if (a.size() != b.size())
					return false;

				for (size_t i = 0; i < a.size(); ++i) {
					if (!nodeEq(a[i], b[i]))
						return false;
				}
				return true;
			}
		};

		struct CodeBlock : Node {
			std::vector<std::unique_ptr<Node>> expressions;
			std::string toDebugString(std::size_t nesting) const override {
				std::string final{};
				final += unique_ptr_vector_to_debug_string(expressions, "CodeBlock", nesting + 1);
				return final;
			}
			CodeBlock() = default;
			CodeBlock(std::vector<std::unique_ptr<Node>> expressions) : expressions(std::move(expressions)) {};

			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const CodeBlock*>(&other);
				if (!p) return false;

				return vectorEquals(expressions, p->expressions);
			}
		};

		struct Identifier : Node {
			std::string name;
			Identifier() = default;
			Identifier(std::string name) : name(name) {}
			std::string toDebugString(std::size_t nesting) const override {
				return ident(nesting) + name;
			}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				if (auto p = dynamic_cast<const Identifier*>(&other))
					return name == p->name;
				return false;
			}
		};

		struct Return : Node {
			std::unique_ptr<Node> value;
			Return() = default;
			Return(std::unique_ptr<Node> value) : value(std::move(value)) {}
			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "Return:\n";
				final += unique_ptr_to_debug_string(value, nesting + 1) + '\n';
				return final;
			}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				if (auto p = dynamic_cast<const Return*>(&other))
				{
					return nodeEq(p->value, this->value);
				}
				return false;
			}
		};

		struct Attribute : Node {
			std::unique_ptr<Node> value;
			Attribute() = default;
			Attribute(std::unique_ptr<Node> value) : value(std::move(value)) {}
			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "Attribute:\n";
				final += unique_ptr_to_debug_string(value, nesting + 1) + '\n';
				return final;
			}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				if (auto p = dynamic_cast<const Attribute*>(&other))
				{
					return nodeEq(p->value, this->value);
				}
				return false;
			}
		};

		struct VariableInitialization : Node {
			std::unique_ptr<Identifier> type;
			std::unique_ptr<Identifier> name;
			std::vector<std::unique_ptr<Attribute>> attributes{};
			VariableInitialization() = default;
			VariableInitialization(std::unique_ptr<Identifier> type, std::unique_ptr<Identifier> name, std::vector<std::unique_ptr<Attribute>> attributes) : type(std::move(type)), name(std::move(name)), attributes(std::move(attributes)) {}
			VariableInitialization(std::unique_ptr<Identifier> type, std::unique_ptr<Identifier> name) : type(std::move(type)), name(std::move(name)) {}
			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "VariableInitialization:\n";

				final += unique_ptr_vector_to_debug_string(attributes, "ATTRIBUTES", nesting + 1);

				final += unique_ptr_to_debug_string(type, nesting + 1) + '\n';
				final += unique_ptr_to_debug_string(name, nesting + 1);
				return final;
			}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				if (auto p = dynamic_cast<const VariableInitialization*>(&other))
				{
					return nodeEq(p->name, this->name) && nodeEq(p->type, this->type) &&
						vectorEquals(attributes, p->attributes);
				}
				return false;
			}
		};

		struct IfElse : Node {
			std::unique_ptr<Node> ifCondition;
			std::unique_ptr<Node> thenBranch;
			std::unique_ptr<Node> elseBranch;

			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "IfElse:\n";

				final += unique_ptr_to_debug_string(ifCondition, nesting + 1) + '\n';
				final += unique_ptr_to_debug_string(thenBranch, nesting + 1) + '\n';
				final += unique_ptr_to_debug_string(elseBranch, nesting + 1);

				return final;
			}
			IfElse() = default;
			IfElse(std::unique_ptr<Node> ifCondition, std::unique_ptr<Node> thenBranch, std::unique_ptr<Node> elseBranch) : ifCondition(std::move(ifCondition)), thenBranch(std::move(thenBranch)), elseBranch(std::move(elseBranch)) {}

			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const IfElse*>(&other);
				if (!p) return false;

				return nodeEq(ifCondition, p->ifCondition) &&
					nodeEq(thenBranch, p->thenBranch) &&
					nodeEq(elseBranch, p->elseBranch);
			}
		};

		struct Operator : Node {
			enum class Type
			{
				ADD, // +
				SUBTRACT, // -
				MULTIPLY, // *
				DIVIDE, // /
				MEMBER,   // .
				INDEX, // []
				EQUALS, // =
				IS_EQUALS, // ==
				NOT_IS_EQUALS, // !=
				MORE, // >
				MORE_OR_IS_EQUALS, // >=
				LESS, // <
				LESS_OR_IS_EQUALS, // <=
				ADD_EQUALS, // +=
				MULTIPLY_EQUALS, // *=
				SUBTRACT_EQUALS, // -=
				DIVIDE_EQUALS, // /=
			};
			std::unique_ptr<Node> left;
			Type op;
			std::unique_ptr<Node> right;
			
			static std::string_view operatorTypeToString(Type t) {
				switch (t) {
				case Type::ADD:      return "+";
				case Type::SUBTRACT: return "-";
				case Type::MULTIPLY: return "*";
				case Type::DIVIDE:   return "/";
				case Type::MEMBER:   return ".";
				case Type::INDEX:    return "[]";
				case Type::EQUALS:    return "=";
				case Type::IS_EQUALS:    return "==";
				case Type::MORE:    return ">";
				case Type::MORE_OR_IS_EQUALS:    return ">=";
				case Type::LESS_OR_IS_EQUALS:    return "<=";
				case Type::LESS:    return "<";
				case Type::NOT_IS_EQUALS:    return "!=";
				case Type::ADD_EQUALS:    return "+=";
				case Type::MULTIPLY_EQUALS:    return "*=";
				case Type::SUBTRACT_EQUALS:    return "-=";
				case Type::DIVIDE_EQUALS:    return "/=";
					__SWITCH_DEFAULT
				}
				return "?";
			}

			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "Operator:\n";

				final += unique_ptr_to_debug_string(left, nesting + 1) + '\n';

				final += ident(nesting + 1) + std::string(operatorTypeToString(op)) + '\n';

				final += unique_ptr_to_debug_string(right, nesting + 1);

				return final;
			}
			Operator() = default;			
			Operator(std::unique_ptr<Node> left, Type op, std::unique_ptr<Node> right)
				: left(std::move(left)), op(op), right(std::move(right)) {
			}

			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const Operator*>(&other);
				if (!p) return false;

				return op == p->op &&
					nodeEq(left, p->left) &&
					nodeEq(right, p->right);
			}
		};

		struct FuncDeclaration : Node {
			std::unique_ptr<Identifier> name;
			std::unique_ptr<Identifier> returnType;
			std::vector<std::unique_ptr<VariableInitialization>> params;
			std::vector<std::unique_ptr<Attribute>> attributes{};

			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "FuncDeclaration:\n";

				final += unique_ptr_vector_to_debug_string(attributes, "ATTRIBUTES", nesting + 1);

				final += unique_ptr_to_debug_string(returnType, nesting + 1) + '\n';
				final += unique_ptr_to_debug_string(name, nesting + 1) + '\n';

				final += unique_ptr_vector_to_debug_string(params, "PARAMS", nesting + 1);

				return final;
			}

			FuncDeclaration() = default;
			FuncDeclaration(std::unique_ptr<Identifier> returnType, std::unique_ptr<Identifier> name, std::vector<std::unique_ptr< VariableInitialization>> params, std::vector<std::unique_ptr<Attribute>> attributes) :
				returnType(std::move(returnType)), name(std::move(name)), params(std::move(params)), attributes(std::move(attributes)) {}
			FuncDeclaration(std::unique_ptr<Identifier> returnType, std::unique_ptr<Identifier> name, std::vector<std::unique_ptr< VariableInitialization>> params) :
				returnType(std::move(returnType)), name(std::move(name)), params(std::move(params)) {}

			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const FuncDeclaration*>(&other);
				if (!p) return false;

				return nodeEq(name, p->name) &&
					nodeEq(returnType, p->returnType) &&
					vectorEquals(params, p->params) &&
					vectorEquals(attributes, p->attributes);
			}
		};

		struct FuncCall : Node {
			std::unique_ptr<Identifier> name;
			std::vector<std::unique_ptr< Node>> params;

			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "FuncCall:\n";
				final += unique_ptr_to_debug_string(name, nesting + 1) + '\n';

				final += unique_ptr_vector_to_debug_string(params, "PARAMS", nesting + 1);

				return final;
			}

			FuncCall() = default;
			FuncCall(std::unique_ptr<Identifier> name, std::vector<std::unique_ptr< Node>> params) :
				name(std::move(name)), params(std::move(params)) {}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const FuncCall*>(&other);
				if (!p) return false;

				return nodeEq(name, p->name) &&
					vectorEquals(params, p->params);
			}
		};

		struct Func : Node {
			std::unique_ptr<FuncDeclaration> declaration;
			std::unique_ptr<CodeBlock> code;

			std::string toDebugString(std::size_t nesting) const override {
				std::string final = ident(nesting) + "Func:\n";
				final += unique_ptr_to_debug_string(declaration, nesting + 1);
				final += unique_ptr_to_debug_string(code, nesting + 1);
				return final;
			}

			Func() = default;
			Func(std::unique_ptr<FuncDeclaration> declaration, std::unique_ptr<CodeBlock> code) :
				code(std::move(code)), declaration(std::move(declaration)) {}
			void accept(VisitorBase& base) override {
				base.visit(*this);
			}
		protected:
			bool equals(const Node& other) const override {
				auto p = dynamic_cast<const Func*>(&other);
				if (!p) return false;

				return nodeEq(code, p->code) &&
					nodeEq(declaration, p->declaration);
			}
		};

		struct NumberExpr : Node {
			using Number = std::variant<float, std::size_t>;
			Number value;
			NumberExpr(Number v) : value(v) {}
			NumberExpr(float v) : value(v) {}
			NumberExpr(std::size_t v) : value(v) {}

			std::string toDebugString(std::size_t nesting) const override {
				if (value.index() == 0) {
					return ident(nesting) + std::to_string(std::get<0>(value));
				}
				if (value.index() == 1) {
					return ident(nesting) + std::to_string(std::get<1>(value));
				}
				__throw_out_of_range();
			}

			void accept(VisitorBase& base) override {
				base.visit(*this);
			}

		protected:
			bool equals(const Node& other) const override {
				if (auto p = dynamic_cast<const NumberExpr*>(&other))
					return value == p->value;
				return false;
			}
		};
	};

	struct OperatorInfo {
		std::string_view   symbol;
		short              precedence;
		shader_precompiler::ast::nodes::Operator::Type type;
	};

	inline constexpr OperatorInfo operatorsInfo[] = {
			{ ".",  5, shader_precompiler::ast::nodes::Operator::Type::MEMBER   },

			{ "*",  4, shader_precompiler::ast::nodes::Operator::Type::MULTIPLY },
			{ "/",  4, shader_precompiler::ast::nodes::Operator::Type::DIVIDE   },

			{ "+",  3, shader_precompiler::ast::nodes::Operator::Type::ADD      },
			{ "-",  3, shader_precompiler::ast::nodes::Operator::Type::SUBTRACT },

			{ "=",  1, shader_precompiler::ast::nodes::Operator::Type::EQUALS },
			{ "+=",  1, shader_precompiler::ast::nodes::Operator::Type::ADD_EQUALS },
			{ "-=",  1, shader_precompiler::ast::nodes::Operator::Type::SUBTRACT_EQUALS },
			{ "/=",  1, shader_precompiler::ast::nodes::Operator::Type::DIVIDE_EQUALS },
			{ "*=",  1, shader_precompiler::ast::nodes::Operator::Type::MULTIPLY_EQUALS },

			{ "==",  2, shader_precompiler::ast::nodes::Operator::Type::IS_EQUALS },
			{ ">",  2, shader_precompiler::ast::nodes::Operator::Type::MORE },
			{ ">=",  2, shader_precompiler::ast::nodes::Operator::Type::MORE_OR_IS_EQUALS },
			{ "<",  2, shader_precompiler::ast::nodes::Operator::Type::LESS },
			{ "<=",  2, shader_precompiler::ast::nodes::Operator::Type::LESS_OR_IS_EQUALS },
			{ "!=",  2, shader_precompiler::ast::nodes::Operator::Type::NOT_IS_EQUALS },
	};

	inline bool haveAttribute(std::vector<std::unique_ptr<nodes::Attribute>>& attributes, std::string name) {
		for (auto& attr : attributes)
		{
			if (auto id = dynamic_cast<nodes::Identifier*>(attr->value.get())) {
				if (id->name == name) {
					return true;
				}
			}
		}
		return false;
	}

	inline nodes::FuncCall* getFuncAttribute(std::vector<std::unique_ptr<nodes::Attribute>>& attributes, std::string name) {
		for (auto& attr : attributes)
		{
			if (auto func = dynamic_cast<nodes::FuncCall*>(attr->value.get())) {
				if (func->name->name == name) {
					return func;
				}
			}
		}
		return NULL;
	}

	inline std::string toDebugString(const std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Node>>& a) {
		std::string out{};
		for (auto& ai : a)
		{
			out += ai->toDebugString(0);
		}
		return out;
	}

	using TreeResult = std::vector<std::unique_ptr<nodes::Node>>;
	class BaseAstProcessor{
	public:
		virtual TreeResult processTree() = 0;
	};

	class AstParser : public BaseAstProcessor {
		shader_precompiler::lexer::BaseLexerStream& from;

		std::unique_ptr<nodes::Node> parseExpression(std::unique_ptr<shader_precompiler::ast::nodes::Node> left, int minPrec = 0);
		inline std::unique_ptr<nodes::Node> parseExpressionPeriodComma(std::unique_ptr<shader_precompiler::ast::nodes::Node> left, shader_precompiler::lexer::Token fallbackToken) {
			auto expr = parseExpression(std::move(left), 0);
			parsePeriodComma(fallbackToken);
			return std::move(expr);
		}
		std::unique_ptr<nodes::Node> parseSingle();
		std::unique_ptr<nodes::NumberExpr> parseNumber(shader_precompiler::lexer::Token token);
		std::unique_ptr<nodes::Return> parseReturn(shader_precompiler::lexer::Token fallbackToken);
		std::unique_ptr<nodes::Node> parsePrimary();
		std::unique_ptr<nodes::Node> parseIfElse();
		std::unique_ptr<nodes::Attribute> parseAttributes();
		std::unique_ptr<nodes::Node> parseFunctionCall(std::unique_ptr<nodes::Identifier>& name);
		std::unique_ptr<nodes::VariableInitialization> parseVariableInitialization(std::unique_ptr<shader_precompiler::ast::nodes::Node> first, std::unique_ptr<shader_precompiler::ast::nodes::Node> second, std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes = {});
		std::unique_ptr<nodes::VariableInitialization> parseVariableInitializationPeriodComma(shader_precompiler::lexer::Token fallbackToken, std::unique_ptr<shader_precompiler::ast::nodes::Node> first, std::unique_ptr<shader_precompiler::ast::nodes::Node> second, std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes = {}) {
			auto result = parseVariableInitialization(std::move(first), std::move(second), std::move(attributes));
			parsePeriodComma(fallbackToken);
			return std::move(result);
		}
		std::unique_ptr<nodes::Node> parseFunction(std::unique_ptr<shader_precompiler::ast::nodes::Node> first, std::unique_ptr<shader_precompiler::ast::nodes::Node> second, std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes = {});
		std::unique_ptr<nodes::Node> parseDeclaration(std::vector<std::unique_ptr<shader_precompiler::ast::nodes::Attribute>> attributes = {});
		std::unique_ptr<nodes::Node> parseBrackets();
		std::unique_ptr<nodes::CodeBlock> parseCodeBlock();

		void parsePeriodComma(shader_precompiler::lexer::Token fallbackToken);

		IDiagnosticReporter& reporter;

		PRINT_ERROR_DEFINE(shader_precompiler::Error::Stage::AST)
	public:
		AstParser(shader_precompiler::lexer::BaseLexerStream& stream, IDiagnosticReporter& reporter) : from(stream), reporter(reporter) {}
		shader_precompiler::ast::TreeResult processTree() override;
	};
}