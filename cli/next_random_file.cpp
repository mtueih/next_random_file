#include "next_random_file/next_random_file.hpp"

#include <iostream>
#include <string>
#include <vector>

#include <CLI/CLI.hpp>


namespace fs = std::filesystem;

static bool ends_with_ignore_case(const std::string_view str, std::string_view suffix) {
	if (suffix.size() > str.size()) return false;

	// 只取字符串末尾与后缀等长的部分进行比较。
	auto str_suffix = str.substr(str.size() - suffix.size());

	return std::equal(
		str_suffix.begin(), str_suffix.end(),
		suffix.begin(),
		[](const char a, const char b) {
			return std::tolower(static_cast<unsigned char>(a))
				== std::tolower(static_cast<unsigned char>(b));
		}
	);
}


int main(const int argc, char *argv[]) {
	CLI::App app { CLI_DESCRIPTION, CLI_NAME };

	app.set_version_flag("-v,--version", CLI_VERSION);

	std::string input_dir_path;
	bool is_recursive = false;
	std::vector<std::string> accepted_suffixes;
	std::string state_file_path;

	app.add_option(
		"-i,--input", input_dir_path,
		"Input folder path (required)."
	)->required();
	app.add_flag(
		"-r,--recursive", is_recursive,
		"Whether to read recursively."
	);
	app.add_option(
		"--suffix", accepted_suffixes,
		"File extensions used for filtering (multiple extensions allowed)."
	);
	app.add_option(
		"--state-file", state_file_path,
		"Path to the state file. Specify this to prevent duplicate extraction."
	);

	try {
		app.parse(argc, argv);
	} catch (const CLI::ParseError &e) {
		return app.exit(e);
	}


	next_random_file::FilterFn filter;

	if (!accepted_suffixes.empty()) {
		filter = [accepted_suffixes](const fs::directory_entry &entry) {
			const auto filename = entry.path().filename().string();
			return std::ranges::any_of(
				accepted_suffixes,
				[&filename](const auto &suffix) {
					return ends_with_ignore_case(filename, suffix);
				}
			);
		};
	} else {
		filter = [](const fs::directory_entry &) { return true; };
	}

	try {
		next_random_file::Picker picker {
			input_dir_path, is_recursive, filter, state_file_path
		};

		std::cout << picker.next().string() << std::endl;

		picker.update_state_file();
	} catch (const std::exception &e) {
		std::cerr << e.what() << std::endl;
		return 1;
	}

	return 0;
}
