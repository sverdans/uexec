#pragma once

#include <sstream>

#include <boost/program_options.hpp>

#include <common/log.hpp>

namespace benchmark {

namespace po = boost::program_options;

inline po::variables_map parse_options(int argc, char** argv, const po::options_description& desc) {
	po::variables_map values;
	const auto style = po::command_line_style::default_style & ~po::command_line_style::allow_guessing;
	po::store(po::command_line_parser(argc, argv).options(desc).style(style).run(), values);
	return values;
}

inline void print_help(const po::options_description& options) {
	std::ostringstream stream;
	stream << options;
	auto help = stream.str();
	if (help.ends_with('\n')) {
		help.pop_back();
	}
	INFO("{}", help);
}

} // namespace benchmark
