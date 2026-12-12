#include "messages.hpp"

const std::map<shader_precompiler::Error::ErrorCodes, std::string> EN_MESSAGES
{
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_CHAR,
        "Unexpected char '{}'"
    },

    {
        shader_precompiler::Error::ErrorCodes::NO_NUMBER_AFTER_E,
        "Expected digits in the exponent"
    },

    {
        shader_precompiler::Error::ErrorCodes::LEVEL_DIRECTIVE,
        "{}"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_DIRECTIVE,
        "Unexpected directive '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_MACRO_NAME,
        "Unexpected macro name '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_TOKEN,
        "Unexpected token '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::CANT_OPEN_FILE,
        "Can`t open file '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_TOKEN_AFTER_INCLUDE,
        "Unexpected token after #include <>"
    },
    {
        shader_precompiler::Error::ErrorCodes::TOKENS_AFTER_DIRECTIVE_AND_BEFORE_NEW_LINE,
        "TOKENS_AFTER_DIRECTIVE_AND_BEFORE_NEW_LINE '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNEXPECTED_START_TOKEN,
        "Unexpected start token '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::NO_CLOSE_ATTRIBUTE_TOKEN,
        "No closed attribute token"
    },
    {
        shader_precompiler::Error::ErrorCodes::NO_CLOSE_BRACKET_TOKEN,
        "No closed bracket token"
    },
    {
        shader_precompiler::Error::ErrorCodes::MISSING_PERIOD_COMMA,
        "Missing period comma (;)"
    },
    {
        shader_precompiler::Error::ErrorCodes::TYPE_ALONE,
        "Type alone '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::IS_NOT_A_NUMBER,
        "Is not a number"
    },
    {
        shader_precompiler::Error::ErrorCodes::LARGER_THAN_NUMBER,
        "Larger than number"
    },
    {
        shader_precompiler::Error::ErrorCodes::PARSED_NOT_ALL_NUMBER,
        "Parsed not all number. Unexpected: {}"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNDEFINDED_TYPE,
        "Undefinded type '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNDEFINDED_VARIABLE,
        "Undefinded variable '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::UNDEFINDED_FUNCTION,
        "Undefinded function '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::TOKEN_IS_NULL,
        "Token is null '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::REDEFINITION_VARIABLE,
        "Redefinition variable '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::REDEFINITION_FUNCTION,
        "Redefinition function '{}'"
    },
    {
        shader_precompiler::Error::ErrorCodes::LAYOUT_IN_INVALID_PARAMS,
        "[[__glsl_layout_in(  )]] invalid params"
    },{
        shader_precompiler::Error::ErrorCodes::NO_DIRECTIVE_NAME,
        "Directive has no name"
    },
    {
        shader_precompiler::Error::ErrorCodes::DELETING_BY_DEFINE,
        "Macro '{}' expands to nothing"
    },
    {
        shader_precompiler::Error::ErrorCodes::MULTIPLE_ATTRIBUTES,
        "Multiple conflicting attributes on the same declaration"
    },
    {
        shader_precompiler::Error::ErrorCodes::VERTEX_LOG,
        "Vertex log: {} "
    },
    {
        shader_precompiler::Error::ErrorCodes::FRAGMENT_LOG,
        "Fragment log: {}"
    },
    {
        shader_precompiler::Error::ErrorCodes::PROGRAM_LOG,
        "Programm link log: {}"
    },
};

std::string shader_precompiler::locales::getString(shader_precompiler::locales::Locales locale, shader_precompiler::Error::ErrorCodes code) {
    try {
        return EN_MESSAGES.at(code);
    }
    catch (...) {
        return "invalid localization";
    }
}

bool shader_precompiler::locales::canBeTranslated(shader_precompiler::locales::Locales locale, shader_precompiler::Error::ErrorCodes code) {
    return EN_MESSAGES.contains(code);
}