#include "minimazer.hpp"

#include "./utils/unique_ptr_casts.hpp"


using namespace shader_precompiler::visitors;
using namespace shader_precompiler::ast::nodes;

static std::string minimizate(std::size_t num) {
	const std::string letters = "qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM";
    const std::size_t base = letters.size();

    if (num == 0) return std::string(1, letters[0]);

    std::string result;
    while (num > 0) {
        result = letters[num % base] + result;
        num /= base;
    }
    return result;
}

template<typename N>
requires std::is_base_of_v<shader_precompiler::ast::nodes::Node, N>
static void checkAccept(std::unique_ptr<N>& node, MinimazerVisitor& th, shader_precompiler::visitors::MinimazerInfo& info, bool needCheck) {
    if (needCheck) {
        if (auto func = dynamic_unique_cast_ptr<shader_precompiler::ast::nodes::Func>(node)) {
            if (info.isUnusedFunc(func->declaration->name->name)) {
                info.deleteFunc(func->declaration->name->name);
                node = nullptr;
                func = nullptr;
            }
            else {
                node = std::move(func);
            }
        }
    }
    if (node) {
        node->accept(th);
    }
}
static void eraseEmpty(shader_precompiler::ast::TreeResult& vec) {
    vec.erase(
        std::remove_if(vec.begin(), vec.end(),
            [](const auto& p) {
                return !p;          // эквивалентно p == nullptr
            }),
        vec.end()
    );
}

shader_precompiler::ast::TreeResult MinimazerVisitor::processTree() {
    auto tree = from.processTree();

    stage = Stage::COLLECTING; // COLLECTING
    this->miniTable = NULL;
    insideFunc.reset();
    info = MinimazerInfo{};

    for (auto& t : tree)
    {
        t->accept(*this);
    }

    stage = Stage::MINIMAZING; // MINIMAZING
    info.markUnused();
     
    std::vector<std::string> miniTable{};

    auto _ = ScopeExit{ [this]() {return this->miniTable = nullptr; } };
    this->miniTable = &miniTable;

    for (auto& t : tree)
    {
        checkAccept(t, *this, info, stage == Stage::MINIMAZING);
    }
    eraseEmpty(tree);

    return tree;
}

void MinimazerVisitor::visit(shader_precompiler::ast::nodes::CodeBlock& node){

    if (stage == Stage::MINIMAZING) {
        auto baseLevel = this->miniTable;
        auto miniTable = *this->miniTable; // Need copy

        auto _ = ScopeExit{ [this, &baseLevel]() {return this->miniTable = baseLevel; } };
        this->miniTable = &miniTable;

        for (auto& expr : node.expressions)
        {
            checkAccept(expr, *this, info, stage == Stage::MINIMAZING);
        }
        eraseEmpty(node.expressions);
    }
    else {
        for (auto& expr : node.expressions)
        {
            checkAccept(expr, *this, info, stage == Stage::MINIMAZING);
        }
        eraseEmpty(node.expressions);
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::Identifier& node){
    if (stage == Stage::MINIMAZING) {
        auto currentFuncName = std::find(begin(*this->miniTable), end(*this->miniTable), node.name);
        if (end(*this->miniTable) != currentFuncName) {
            std::size_t currentFuncNamePosition = (currentFuncName - begin(*this->miniTable));

            node.name = minimizate(currentFuncNamePosition);
        }
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::Return& node) {
    if (node.value) {
        node.value->accept(*this);
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::Attribute& node){
    
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::VariableInitialization& node){
    if (stage == Stage::MINIMAZING) {

        if (!ast::haveAttribute(node.attributes, "__minimazer_skip")) {
            (*this->miniTable).push_back(node.name->name);

            node.name->name = minimizate((*this->miniTable).size() - 1);
        }
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::IfElse& node) {
    if (node.ifCondition) {
        node.ifCondition->accept(*this);
    }
    if (node.elseBranch) {
        node.elseBranch->accept(*this);
    }
    if (node.thenBranch) {
        node.thenBranch->accept(*this);
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::Operator& node) {
    if (node.left) {
        node.left->accept(*this);
    }
    if (node.op != shader_precompiler::ast::nodes::Operator::Type::MEMBER && node.right) {
        node.right->accept(*this);
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::FuncDeclaration& node){

    if (stage == Stage::COLLECTING) {
        info.addFunc(node.name->name);
        insideFunc = node.name->name;
    }
    if (node.name->name == "main") {
        // MAIN FUNC
    }
    else {
        if (stage == Stage::MINIMAZING) {
            if (!ast::haveAttribute(node.attributes, "__minimazer_skip")) {
                (*this->miniTable).push_back(node.name->name);

                node.name->name = minimizate((*this->miniTable).size() - 1);
            }
        }
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::FuncCall& node){
    if (stage == Stage::MINIMAZING) {
        auto currentFuncName = std::find(begin(*this->miniTable), end(*this->miniTable), node.name->name);
        if (end(*this->miniTable) != currentFuncName) {
            std::size_t currentFuncNamePosition = (currentFuncName - begin(*this->miniTable));

            node.name->name = minimizate(currentFuncNamePosition);
        }
    }
    if (stage == Stage::COLLECTING) {
        if (insideFunc) {
            info.addFuncUsing(*insideFunc, node.name->name);
        }
    }

    for (auto& param : node.params)
    {
        param->accept(*this);
    }
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::Func& node){
    node.declaration->accept(*this);
    node.code->accept(*this);
    insideFunc.reset();
}
void MinimazerVisitor::visit(shader_precompiler::ast::nodes::NumberExpr& node){
    
}