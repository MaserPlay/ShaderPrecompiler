#pragma once

#include "ast.hpp"
#include <vector>
#include <unordered_set>

namespace shader_precompiler::visitors {

	struct MinimazerFuncInfo {
		std::string funcName;
		std::unordered_set<std::string> usingInFuncs;
		bool unused = false;

		void tryDeleteInUsings(const std::string& name) {
			usingInFuncs.erase(name);
		}
	};

	struct MinimazerInfo {
		std::unordered_map<std::string, MinimazerFuncInfo> funcDetails;

		void addFunc(const std::string& name) {
			funcDetails.emplace(name, MinimazerFuncInfo{ .funcName = name });
		}
		void addFuncUsing(const std::string& name, const std::string& used) {
			funcDetails.at(name).usingInFuncs.emplace(used);
		}
		void deleteFunc(const std::string& name) {
			for (auto& [funcName, func] : funcDetails)
			{
				func.tryDeleteInUsings(name);
			}
			funcDetails.erase(name);
		}
		
		bool isUnusedFunc(const std::string& name) {
			return funcDetails.contains(name) &&
				funcDetails.at(name).unused;
		}
		inline void markUnused() {
			const auto anyUsedFunc = [this](const std::string& name) -> bool {
				for (auto& [funcName, func] : funcDetails)
				{
					if (func.usingInFuncs.contains(name) &&
						!func.unused) {
						return true;
					}
				}
				return false;
			};
			const auto checkDeleteFunc = [this, &anyUsedFunc](const std::string& name) -> bool {
				return funcDetails.contains(name) &&
					(!anyUsedFunc(name) ||
					funcDetails.at(name).unused) &&
					name != "main";
			};
			const auto setNextUnused = [this, &checkDeleteFunc]() {
				for (auto& [funcName, func] : funcDetails)
				{
					bool futureUnusedMark = checkDeleteFunc(funcName);
					bool unusedMark = func.unused;
					if (futureUnusedMark != unusedMark) {
						func.unused = futureUnusedMark;
						return true;
					}
				}
				return false;
			};
			while(setNextUnused()){}
		}
	};

	/// <summary>
	/// [[__minimazer_skip]] to skip
	/// </summary>
	class MinimazerVisitor : public ast::VisitorBase, public ast::BaseAstProcessor, StageReporter {
		enum class Stage
		{
			COLLECTING,
			MINIMAZING
		};

		Stage stage;
		MinimazerInfo info{};
		std::vector<std::string>* miniTable;
		std::optional<std::string> insideFunc;

		ast::BaseAstProcessor& from;

		void visit(ast::nodes::CodeBlock& node) override;
		void visit(ast::nodes::Identifier& node) override;
		void visit(ast::nodes::Return& node) override;
		void visit(ast::nodes::Attribute& node) override;
		void visit(ast::nodes::VariableInitialization& node) override;
		void visit(ast::nodes::IfElse& node) override;
		void visit(ast::nodes::Operator& node) override;
		void visit(ast::nodes::FuncDeclaration& node) override;
		void visit(ast::nodes::FuncCall& node) override;
		void visit(ast::nodes::Func& node) override;
		void visit(ast::nodes::NumberExpr& node) override;

	public:
		MinimazerVisitor(ast::BaseAstProcessor& from, IDiagnosticReporter& reporter) : from(from), miniTable(NULL), StageReporter(reporter, Error::Stage::MINIMAZER) {};
		ast::TreeResult processTree() override;
	};
};