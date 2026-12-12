#pragma once

#include "ast.hpp"

namespace shader_precompiler {
	/// <summary>
	/// [[__glsl_in]] [[__glsl_out]] [[__glsl_uniform]] [[__glsl_layout_in(0)]]
	/// </summary>
	class GlVisitor : public shader_precompiler::ast::VisitorBase, public StageReporter {
		shader_precompiler::ast::TreeResult from;
		std::ostream& out;

		std::size_t indent = 0;

		void visit(shader_precompiler::ast::nodes::CodeBlock& node) override;
		void visit(shader_precompiler::ast::nodes::Identifier& node) override;
		void visit(shader_precompiler::ast::nodes::Return& node) override;
		void visit(shader_precompiler::ast::nodes::Attribute& node) override;
		void visit(shader_precompiler::ast::nodes::VariableInitialization& node) override;
		void visit(shader_precompiler::ast::nodes::IfElse& node) override;
		void visit(shader_precompiler::ast::nodes::Operator& node) override;
		void visit(shader_precompiler::ast::nodes::FuncDeclaration& node) override;
		void visit(shader_precompiler::ast::nodes::FuncCall& node) override;
		void visit(shader_precompiler::ast::nodes::Func& node) override;
		void visit(shader_precompiler::ast::nodes::NumberExpr& node) override;
		void insertNewLineNotMinimizate(std::size_t tabsCount = 0) {
			if (!minimizate) {
				out << "\n";
				for (std::size_t i = 0; i < tabsCount; i++)
				{
					out << "\t";
				}
			}
		}
		void insertSpaceNotMinimizate() {
			if (!minimizate) {
				out << " ";
			}
		}
	public:
		enum class Type {
			GLSL,
			GLES
		};
		bool minimizate = true;
		Type type;

		GlVisitor(shader_precompiler::ast::TreeResult from, IDiagnosticReporter& reporter, std::ostream& to, Type type) : from(std::move(from)), StageReporter(reporter, Error::Stage::GLSL), out(to), type(type){};
		GlVisitor(shader_precompiler::ast::BaseAstProcessor& from, IDiagnosticReporter& reporter, std::ostream& to, Type type) : GlVisitor(std::move(from.processTree()), reporter, to, type) {};
		void generate();
	};
}