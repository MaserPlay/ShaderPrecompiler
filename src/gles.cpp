#include "to_gles.hpp"

#include <charconv>

void shader_precompiler::GlesVisitor::generate() {
	out << "#version 300 es\nprecision mediump float;";
	for (auto& t : from)
	{
		t->accept(*this);
		if (dynamic_cast<shader_precompiler::ast::nodes::Func*>(t.get())) {

		}
		else {
			out << ";";
		}
	}
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::CodeBlock& node) {

	out << "{";
	for (auto& expr : node.expressions)
	{
		expr->accept(*this);
		out << ";";
	}
	out << "}";
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::Identifier& node) {
	out << node.name;
	// out << "precision mediump float";
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::Return& node) {
	if (node.value) {
		node.value->accept(*this);
	}
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::Attribute& node) {

}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::VariableInitialization& node) {
	bool haveAttribute = false;
	if (shader_precompiler::ast::haveAttribute(node.attributes, "__glsl_in")) {
		if (haveAttribute) {
			printError(Error::Level::WARNING, Error::ErrorCodes::MULTIPLE_ATTRIBUTES, Error::makeStore(), node.location);
		}
		haveAttribute = true;
		out << "in ";
	} 
	if (shader_precompiler::ast::haveAttribute(node.attributes, "__glsl_out")) {
		if (haveAttribute) {
			printError(Error::Level::WARNING, Error::ErrorCodes::MULTIPLE_ATTRIBUTES, Error::makeStore(), node.location);
		}
		haveAttribute = true;
		out << "out ";
	}
	if (shader_precompiler::ast::haveAttribute(node.attributes, "__glsl_uniform")) {
		if (haveAttribute) {
			printError(Error::Level::WARNING, Error::ErrorCodes::MULTIPLE_ATTRIBUTES, Error::makeStore(), node.location);
		}
		haveAttribute = true;
		out << "uniform ";
	}
	if (auto l = shader_precompiler::ast::getFuncAttribute(node.attributes, "__glsl_layout_in"); l != NULL) {
		if (haveAttribute) {
			printError(Error::Level::WARNING, Error::ErrorCodes::MULTIPLE_ATTRIBUTES, Error::makeStore(), node.location);
		}
		haveAttribute = true;
		if (l->params.size() != 1) {
			printError(Error::Level::WARNING, Error::ErrorCodes::LAYOUT_IN_INVALID_PARAMS, Error::makeStore(), l->location);
		}

		out << "layout(location=";

		for (auto& p : l->params)
		{
			if (auto n = dynamic_cast<shader_precompiler::ast::nodes::NumberExpr*>(p.get()); n == NULL) {
				printError(Error::Level::WARNING, Error::ErrorCodes::LAYOUT_IN_INVALID_PARAMS, Error::makeStore(), p->location);
			}
			p->accept(*this);
		}
		out << ")in ";
	}
	node.type->accept(*this);
	out << " ";
	node.name->accept(*this);
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::IfElse& node) {
	out << "if(";
	node.ifCondition->accept(*this);
	out << ")";

	node.thenBranch->accept(*this);
	if (node.elseBranch != NULL) {
		out << "else";

		node.elseBranch->accept(*this);
	}
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::Operator& node) {

	if (node.op == shader_precompiler::ast::nodes::Operator::Type::INDEX) {
		node.left->accept(*this);
		out << "[";
		node.right->accept(*this);
		out << "]";
	}
	else {
		node.left->accept(*this);
		out << shader_precompiler::ast::nodes::Operator::operatorTypeToString(node.op);
		node.right->accept(*this);
	}
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::FuncDeclaration& node) {
	node.returnType->accept(*this);
	out << " ";
	node.name->accept(*this);
	out << "(";
	bool placeComma = false;
	for (auto& param : node.params)
	{
		if (placeComma) {
			out << ",";
		}
		param->type->accept(*this);
		out << " ";
		param->name->accept(*this);
		placeComma = true;
	}
	out << ")";
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::FuncCall& node) {
	node.name->accept(*this);
	out << "(";
	bool placeComma = false;
	for (auto& param : node.params)
	{
		if (placeComma) {
			out << ",";
		}
		param->accept(*this);
		placeComma = true;
	}
	out << ")";
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::Func& node) {

	node.declaration->accept(*this);

	node.code->accept(*this);
}
void shader_precompiler::GlesVisitor::visit(shader_precompiler::ast::nodes::NumberExpr& node) {

	char buf[32];
	std::to_chars_result result;

	if (node.value.index() == 0) {
		result = std::to_chars(
			buf,
			buf + sizeof(buf),
			std::get<0>(node.value),
			std::chars_format::general);
	} else if (node.value.index() == 1) {
		result = std::to_chars(
			buf,
			buf + sizeof(buf),
			std::get<1>(node.value));
	}
	else {
		throw std::out_of_range("GlesVisitor::visit(shader_precompiler::ast::nodes::NumberExpr&) out_of_range");
	}
	auto [ptr, ec] = result;

	out << std::string(buf, ptr);
}