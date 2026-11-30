#pragma once

#include <cstdio>
#include <print>

#define INFO(...)                                   \
	do {                                            \
		try {                                       \
			std::println(stdout, __VA_ARGS__);      \
		} catch (...) {}                            \
	} while (false)

#define WARN(...)                                   \
	do {                                            \
		try {                                       \
			std::println(stderr, __VA_ARGS__);      \
		} catch (...) {}                            \
	} while (false)
