#include "../common.hpp"

#include "shader_precompiler.hpp"

#include <magic_enum/magic_enum.hpp>

namespace tests::basic {

	template<typename E, typename Callable>
	requires std::is_enum_v<E> && std::is_invocable_v<Callable, E>
	void testAllEnum(Callable call) {
		for (auto& e : magic_enum::enum_values<E>())
		{
			std::invoke(call, e);
		}
	}

	TEST(BasicTests, ErrorAllEnumHas) {
		ASSERT_NO_THROW(testAllEnum<shader_precompiler::Error::Level>(shader_precompiler::Error::levelToLetter));
		ASSERT_NO_THROW(testAllEnum<shader_precompiler::Error::Level>(shader_precompiler::Error::levelToString));
		ASSERT_NO_THROW(testAllEnum<shader_precompiler::Error::Stage>(shader_precompiler::Error::stageToLetter));
		ASSERT_NO_THROW(testAllEnum<shader_precompiler::Error::Level>(shader_precompiler::Error::levelToColor));
	}
};