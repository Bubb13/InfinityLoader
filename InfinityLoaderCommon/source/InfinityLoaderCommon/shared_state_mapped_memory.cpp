
#include "infinity_loader_common.h"
#include "shared_state_mapped_memory_types.h"
#include "shared_state_mapped_memory_impl.cpp"

/////////////////////////////
// SharedStateMappedMemory //
/////////////////////////////

OpaqueObjectBoilerplateImp(SharedStateMappedMemory, SharedStateMappedMemoryData)

DWORD SharedStateMappedMemory::Create(HANDLE& mappedMemoryHandleOut, SharedStateMappedMemory& mappedMemoryOut) {

	DWORD lastError = ERROR_SUCCESS;

	SharedStateMappedMemory toReturn {

		[&]() -> SharedStateMappedMemoryData* {

			constexpr std::size_t sharedMemSize = sizeof(SharedStateMappedMemoryData);
#ifdef _WIN32
			HANDLE mappedHandle = CreateFileMapping(
				INVALID_HANDLE_VALUE,
				0,                    // Default security
				PAGE_READWRITE,
#ifdef _WIN64
				sharedMemSize >> 32,
#else
				0,
#endif
				sharedMemSize & 0xFFFFFFFF,
				nullptr               // No name
			);

			if (mappedHandle == NULL) {
				lastError = GetLastError();
				FPrint("[!][InfinityLoaderCommon.dll] SharedStateMappedMemory::Create() - CreateFileMapping() failed (%d)\n", lastError);
				return nullptr;
			}

			mappedMemoryHandleOut = mappedHandle;

			SharedStateMappedMemoryData* mappedMemory = reinterpret_cast<SharedStateMappedMemoryData*>(MapViewOfFile(
				mappedHandle,
				FILE_MAP_ALL_ACCESS,
				0,                   // Offset to map (high)
				0,                   // Offset to map (low)
				0                    // Number of bytes to map (0 = to end of file)
			));

			if (mappedMemory == nullptr) {
				lastError = GetLastError();
				FPrint("[!][InfinityLoaderCommon.dll] SharedStateMappedMemory::Create() - MapViewOfFile() failed (%d)\n", lastError);
				return nullptr;
			}
#else
			// No MFD_CLOEXEC: the game inherits the fd across exec() and maps it in CreateFromHandle()
			const int fd = memfd_create("InfinityLoader", 0);

			if (fd == -1 || ftruncate(fd, sharedMemSize) == -1) {
				lastError = GetLastError();
				FPrint("[!][InfinityLoaderCommon.dll] SharedStateMappedMemory::Create() - memfd_create() failed (%d)\n", lastError);
				if (fd != -1) close(fd);
				return nullptr;
			}

			mappedMemoryHandleOut = reinterpret_cast<HANDLE>(static_cast<intptr_t>(fd));
			void *const mapped = mmap(nullptr, sharedMemSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0); // ftruncate() zero-fills

			if (mapped == MAP_FAILED) {
				lastError = GetLastError();
				FPrint("[!][InfinityLoaderCommon.dll] SharedStateMappedMemory::Create() - mmap() failed (%d)\n", lastError);
				return nullptr;
			}

			SharedStateMappedMemoryData *const mappedMemory = reinterpret_cast<SharedStateMappedMemoryData*>(mapped);
#endif

			return mappedMemory;
		},
		[&](SharedStateMappedMemoryData* data) {
#ifdef _WIN32
			UnmapViewOfFile(data);
#else
			munmap(data, sizeof(SharedStateMappedMemoryData));
#endif
		},
		OpaqueObject::AllocMode::NOW
	};

	if (lastError == ERROR_SUCCESS) {
		mappedMemoryOut = std::move(toReturn);
	}

	return lastError;
}

DWORD SharedStateMappedMemory::CreateFromHandle(HANDLE mappedMemoryHandle, SharedStateMappedMemory& mappedMemoryOut) {

	DWORD lastError = ERROR_SUCCESS;

	SharedStateMappedMemory toReturn {

		[&]() -> SharedStateMappedMemoryData* {

#ifdef _WIN32
			SharedStateMappedMemoryData *const mappedMemory = reinterpret_cast<SharedStateMappedMemoryData*>(
				MapViewOfFile(mappedMemoryHandle,
					FILE_MAP_ALL_ACCESS,
					0,                   // Offset to map (high)
					0,                   // Offset to map (low)
					0                    // Number of bytes to map (0 = to end of file)
				)
			);

			if (mappedMemory == nullptr) {
				lastError = GetLastError();
				MessageBoxFormatA("InfinityLoaderCommon.dll", MB_ICONERROR, "[!] SharedStateMappedMemory::CreateFromHandle() - MapViewOfFile() failed (%d)", lastError);
				return nullptr;
			}
#else
			const int fd = static_cast<int>(reinterpret_cast<intptr_t>(mappedMemoryHandle));
			void *const mapped = mmap(nullptr, sizeof(SharedStateMappedMemoryData), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

			if (mapped == MAP_FAILED) {
				lastError = GetLastError();
				MessageBoxFormatA("InfinityLoaderCommon.dll", MB_ICONERROR, "[!] SharedStateMappedMemory::CreateFromHandle() - mmap() failed (%d)", lastError);
				return nullptr;
			}

			fcntl(fd, F_SETFD, FD_CLOEXEC); // The game's own children don't need it
			SharedStateMappedMemoryData *const mappedMemory = reinterpret_cast<SharedStateMappedMemoryData*>(mapped);
#endif

			return mappedMemory;
		},
		[&](SharedStateMappedMemoryData* data) {
#ifdef _WIN32
			UnmapViewOfFile(data);
#else
			munmap(data, sizeof(SharedStateMappedMemoryData));
#endif
		},
		OpaqueObject::AllocMode::NOW
	};

	if (lastError == ERROR_SUCCESS) {
		mappedMemoryOut = std::move(toReturn);
	}

	return lastError;
}

EXPORT DWORD& SharedStateMappedMemory::ParentProcessId() {
	return data()->io.parentProcessId;
}

EXPORT HANDLE& SharedStateMappedMemory::StdIn() {
	return data()->io.hStdIn;
}

EXPORT HANDLE& SharedStateMappedMemory::StdOut() {
	return data()->io.hStdOut;
}

EXPORT HANDLE& SharedStateMappedMemory::StdErr() {
	return data()->io.hStdErr;
}

EXPORT bool& SharedStateMappedMemory::Debug() {
	return data()->options.debug;
}

EXPORT bool& SharedStateMappedMemory::Pause() {
	return data()->options.pause;
}

EXPORT bool& SharedStateMappedMemory::ProtonCompatibility() {
	return data()->options.protonCompatibility;
}

EXPORT bool& SharedStateMappedMemory::TargetSpawnsConsole() {
	return data()->options.targetSpawnsConsole;
}
