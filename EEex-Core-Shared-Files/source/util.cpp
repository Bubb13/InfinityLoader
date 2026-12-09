
#include "infinity_loader_common_api.h"

#ifdef _WIN32
#include <Windows.h>
#include <winternl.h>

typedef struct _THREAD_BASIC_INFORMATION {
	NTSTATUS ExitStatus;
	PVOID TebBaseAddress;
	CLIENT_ID ClientId;
	KAFFINITY AffinityMask;
	KPRIORITY Priority;
	KPRIORITY BasePriority;
} THREAD_BASIC_INFORMATION, *PTHREAD_BASIC_INFORMATION;

uintptr_t getStackBase() {

	THREAD_BASIC_INFORMATION basicInfo;

	NtQueryInformationThread(GetCurrentThread(),
		static_cast<THREADINFOCLASS>(0), // Undocumented ThreadBasicInformation
		&basicInfo,
		sizeof(THREAD_BASIC_INFORMATION),
		NULL);

	const NT_TIB& tib = *reinterpret_cast<NT_TIB*>(basicInfo.TebBaseAddress);
	return reinterpret_cast<uintptr_t>(tib.StackBase);
}
#else
#include <pthread.h>

uintptr_t getStackBase() {

	pthread_attr_t attributes;
	void* stackAddress = nullptr;
	size_t stackSize = 0;

	if (pthread_getattr_np(pthread_self(), &attributes) == 0) {
		pthread_attr_getstack(&attributes, &stackAddress, &stackSize);
		pthread_attr_destroy(&attributes);
	}
	return reinterpret_cast<uintptr_t>(stackAddress) + stackSize; // the stack grows down from here, like NT_TIB.StackBase
}
#endif
