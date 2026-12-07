#include "validator.hpp"

#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>

shader_precompiler::Validator::Validator(IDiagnosticReporter& reporter) : StageReporter(reporter, Error::Stage::VALIDATOR) {
	if (!glslang::InitializeProcess()) {
		throw std::runtime_error("Can`t initializate glsllang");
	}
}
shader_precompiler::Validator::~Validator() {
	glslang::FinalizeProcess();
}

EShLanguage constexpr shaderTypeToEshLanguage(shader_precompiler::Validator::ShaderType type) {
    switch (type) {
    case shader_precompiler::Validator::ShaderType::FRAGMENT:
        return EShLangFragment;
    case shader_precompiler::Validator::ShaderType::VERTEX:
        return EShLangVertex;
    }
    throw std::out_of_range("shaderTypeToEshLanguage out_of_range");
}

shader_precompiler::Error::ErrorCodes constexpr shaderTypeToLogErrorCode(shader_precompiler::Validator::ShaderType type) {
    switch (type) {
    case shader_precompiler::Validator::ShaderType::FRAGMENT:
        return shader_precompiler::Error::ErrorCodes::FRAGMENT_LOG;
    case shader_precompiler::Validator::ShaderType::VERTEX:
        return shader_precompiler::Error::ErrorCodes::VERTEX_LOG;
    }
    throw std::out_of_range("shaderTypeToLogErrorCode out_of_range");
}

bool shader_precompiler::Validator::check(std::istream& vertex, std::istream& fragment) {

    std::string vertexSourceStr{ std::istreambuf_iterator<char>{vertex},
                   std::istreambuf_iterator<char>{} };

    std::string fragmentSourceStr{ std::istreambuf_iterator<char>{fragment},
                   std::istreambuf_iterator<char>{} };

    const char* vertSource = vertexSourceStr.c_str();
    const char* fragSource = fragmentSourceStr.c_str();

    glslang::TShader vert(EShLangVertex);
    glslang::TShader frag(EShLangFragment);
    vert.setStrings(&vertSource, 1);
    frag.setStrings(&fragSource, 1);

    const auto* limits = GetDefaultResources();

    bool isVertexOk = vert.parse(limits, -1, false, EShMsgDefault);
    std::string_view vertLog = vert.getInfoLog();

    if (!vertLog.empty()) {
        printError(shader_precompiler::Error::Level::INFO, shader_precompiler::Error::ErrorCodes::VERTEX_LOG, Error::makeStore(vertLog));
    }

    bool isFragmentOk = frag.parse(limits, -1, false, EShMsgDefault);
    std::string_view fragmentLog = frag.getInfoLog();

    if (!fragmentLog.empty()) {
        printError(shader_precompiler::Error::Level::INFO, shader_precompiler::Error::ErrorCodes::FRAGMENT_LOG, Error::makeStore(fragmentLog));
    }

    glslang::TProgram program;
    program.addShader(&vert);
    program.addShader(&frag);

    bool isLinkOk = program.link(EShMsgDefault);
    std::string_view linkLog = program.getInfoLog();

    if (!linkLog.empty()) {
        printError(shader_precompiler::Error::Level::INFO, shader_precompiler::Error::ErrorCodes::PROGRAM_LOG, Error::makeStore(linkLog));
    }

    return isLinkOk && isVertexOk && isFragmentOk;
}

bool shader_precompiler::Validator::checkShader(std::istream& code, ShaderType type) {

    std::string source{ std::istreambuf_iterator<char>{code},
                   std::istreambuf_iterator<char>{} };

    const char* codeSource = source.c_str();
    glslang::TShader shader(shaderTypeToEshLanguage(type));
    shader.setStrings(&codeSource, 1);

    const auto* limits = GetDefaultResources();

    bool isOk = shader.parse(limits, -1, false, EShMsgDefault);
    std::string_view vertLog = shader.getInfoLog();

    if (!vertLog.empty()) {
        printError(shader_precompiler::Error::Level::INFO, shaderTypeToLogErrorCode(type), Error::makeStore(vertLog));
    }

    return isOk;
}