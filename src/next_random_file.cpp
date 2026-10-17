//
// Created by mtueih on 2026/10/16.
//

#include "next_random_file/next_random_file.hpp"

#include <fstream>
#include <random>
#include <ranges>
#include <variant>

#include <ctre.hpp>


namespace next_random_file {
	static constexpr auto State_File_Line_Regex = ctll::fixed_string {
		R"regex(^"(.+)": 1$)regex"
	};

	// 从目标文件夹中，读取文件，并更新状态表。
	void Picker::get_files() {
		this->state_map.clear();

		using DirIter = std::variant<fs::directory_iterator, fs::recursive_directory_iterator>;

		const DirIter iter = this->is_recursive
							 ? DirIter(fs::recursive_directory_iterator(this->input_dir_path))
							 : DirIter(fs::directory_iterator(this->input_dir_path));

		std::visit(
			[this](const auto &it) {
				for (const auto &entry : it) {
					if (!entry.is_regular_file()) {
						continue;
					}

					if (!this->filter(entry)) {
						continue;
					}

					this->state_map[entry.path()] = false;
				}
			}, iter
		);
	}

	// 解析状态文件，并更新状态表。
	void Picker::parse_state_file() {
		/* 解析时，状态文件可以不存在，此时跳过解析即可，不视为错误。 */
		if (!fs::exists(this->state_file_path)) {
			return;
		}

		std::ifstream state_file(this->state_file_path);
		if (!state_file) {
			throw std::runtime_error("Could not open state file");
		}

		std::string line;
		while (std::getline(state_file, line)) {
			if (auto m = ctre::match<State_File_Line_Regex>(line)) {
				const auto path = fs::path { m.get<1>().to_view() };

				if (auto it = this->state_map.find(path); it != this->state_map.end()) {
					it->second = true;
				}
			}
		}
	}

	// 更新未抽中文件列表。
	void Picker::update_unpicked_files() {
		this->unpicked_files.resize(
			this->unpicked_files_count = this->state_map.size()
		);

		std::size_t count = 0;
		for (const auto &[path, is_picked] : this->state_map) {
			if (!is_picked) {
				// 未抽中过的放前面。
				this->unpicked_files[count++] = &path;
			} else {
				// 抽中过的放后面。
				this->unpicked_files[--this->unpicked_files_count] = &path;
			}
		}
	}

	// 构造函数。
	Picker::Picker(
		const fs::path &input_dir_path,
		const bool is_recursive,
		const FilterFn &filter,
		const fs::path &state_file_path
	) {
		if (!fs::is_directory(input_dir_path)) {
			throw std::invalid_argument("Input directory does not exist or not a directory");
		}

		this->input_dir_path = input_dir_path;
		this->is_recursive = is_recursive;
		this->filter = filter;
		this->state_file_path = state_file_path;

		this->flash();
	}

	// 刷新。重新读取文件，以及重新解析状态文件。
	void Picker::flash() {
		/* 重新读取文件。 */
		this->get_files();

		if (this->state_map.empty()) {
			throw std::invalid_argument("No matching files were found");
		}

		/* 重新解析状态文件。 */
		if (!this->state_file_path.empty()) {
			this->parse_state_file();
		}

		/* 重新更新未抽中文件列表。 */
		this->update_unpicked_files();
	}

	// 重置。重置所有文件为未抽中状态。
	void Picker::reset() {
		this->unpicked_files_count = this->state_map.size();

		for (auto &is_picked : this->state_map | std::views::values) {
			is_picked = false;
		}
	}

	// 抽取下一个随机文件。
	fs::path Picker::next() {
		if (this->unpicked_files_count == 0) {
			this->reset();
		}

		// 1. 创建随机设备，用于获取真随机种子。
		static std::random_device rd;
		// 2. 创建梅森旋转引擎，并用真随机种子初始化。
		static std::mt19937 gen(rd());
		// 3. 定义 [0, unpicked_files.size() - 1] 的均匀 size_t 整数分布。
		std::uniform_int_distribution<std::size_t> dist(0, this->unpicked_files_count - 1);

		const std::size_t picked_idx = dist(gen);
		const fs::path picked_path = *this->unpicked_files[picked_idx];
		this->state_map[picked_path] = true;

		this->unpicked_files_count--;
		if (picked_idx < this->unpicked_files_count) {
			std::swap(
				this->unpicked_files[picked_idx],
				this->unpicked_files[this->unpicked_files_count]
			);
		}

		return picked_path;
	}

	// 更新状态文件。
	void Picker::update_state_file() {
		if (this->state_file_path.empty()) {
			return;
		}

		std::ofstream state_file(this->state_file_path);
		if (!state_file) {
			throw std::runtime_error("Could not open state file");
		}

		for (const auto &[path, is_picked] : this->state_map) {
			state_file << "\"" << path.string() << "\": "
				<< (is_picked ? '1' : '0') << '\n';
		}
	}
} // next_random_file
