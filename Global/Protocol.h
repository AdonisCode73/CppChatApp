#pragma once

#include <iostream>
#include <string_view>

namespace protocol {
	inline void log_error(int errorCode, std::string_view whatError) {
		std::clog << "[ERROR] " << errorCode << " " << whatError << std::endl;
	}
}