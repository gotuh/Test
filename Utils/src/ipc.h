#pragma once

namespace Utils
{
	class IPC
	{
	public:
		~IPC();

		static inline size_t buf_size = 10000;

		// when writing
		bool CreateMappedFile(std::string_view name);

		// when reading
		bool OpenMappedFile(std::string_view name);
		void* MapData();
		void UnMapData();
		bool CloseFileMap();

		void* GetMappedData() const { return mapped_data; }

	private:
		HANDLE file_handle = NULL;
		void* mapped_data = nullptr;
	};
}
