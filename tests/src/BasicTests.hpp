#include "../common.hpp"

#include "shader_precompiler.hpp"

#include <ranges>
#include <algorithm>

#include <magic_enum/magic_enum.hpp>

namespace magic_enum::customize {
	template <>
	struct enum_range<shader_precompiler::Error::ErrorCodes> {
		static constexpr long min = 1000;
		static constexpr long max = 9999;
	};
}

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

		for (auto code : magic_enum::enum_values<shader_precompiler::Error::ErrorCodes>()) {
			EXPECT_TRUE(shader_precompiler::locales::canBeTranslated(shader_precompiler::locales::Locales::ENGLISH, code))
				<< "Cant find translate: " << magic_enum::enum_name(code)
				<< " (" << static_cast<int>(code) << ")";
		}

	}
};