//
// Created by mtueih on 2026/10/16.
//

#ifndef NEXT_RANDOM_FILE_NEXT_RANDOM_FILE_HPP
#define NEXT_RANDOM_FILE_NEXT_RANDOM_FILE_HPP


#include <filesystem>
#include <functional>
#include <unordered_map>
#include <vector>


namespace next_random_file {
	namespace fs = std::filesystem;

	using FilterFn = std::function<bool(const fs::directory_entry &)>;


	class Picker {
		using StateTable = std::unordered_map<fs::path, bool>;
		using UnpickedFileList = std::vector<const fs::path*>;

		fs::path input_dir_path;              // 输入文件夹的路径。
		bool is_recursive = false;            // 是否递归获取目标文件夹下的文件。
		FilterFn filter;                      // 过滤器函数。用于过滤目标文件夹下的文件。
		fs::path state_file_path;             // 状态文件路径。
		StateTable state_map;                 // 状态表。存储每个文件的路径，以及对应状态（是否抽中过）。
		UnpickedFileList unpicked_files;      // 未抽中文件列表。存储未抽中文件。
		std::size_t unpicked_files_count = 0; // 未抽中文件的个数。

		void get_files();             // 从目标文件夹中，读取文件，并更新状态表。
		void parse_state_file();      // 解析状态文件，并更新状态表。
		void update_unpicked_files(); // 更新未抽中文件列表。

	public:
		// 构造函数。
		explicit Picker(
			const fs::path &input_dir_path,
			bool is_recursive = false,
			const FilterFn &filter = [](const fs::directory_entry &) { return true; },
			const fs::path &state_file_path = {}
		);


		void flash();             // 刷新。重新读取文件，以及重新解析状态文件。
		void reset();             // 重置。重置所有文件为未抽中状态。
		fs::path next();          // 抽取下一个随机文件。
		void update_state_file(); // 更新状态文件。
	};
} // next_random_file


#endif //NEXT_RANDOM_FILE_NEXT_RANDOM_FILE_HPP
