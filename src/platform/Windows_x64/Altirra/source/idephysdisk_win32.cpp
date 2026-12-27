// Native Windows physical disk capacity. GPL v2 or later.
#include <windows.h>
#include <winioctl.h>
#include <cwchar>
#include <vd2/system/error.h>
#include <idephysdisk.h>

bool ATIDEIsPhysicalDiskPath(const wchar_t *path) {
	return path && wcsncmp(path, L"\\\\?\\", 4) == 0;
}

sint64 ATIDEGetNativePhysicalDiskSize(const VDFile& file) {
	const HANDLE handle = static_cast<HANDLE>(file.getRawHandle());
	GET_LENGTH_INFORMATION info {};
	DWORD actual = 0;
	if (DeviceIoControl(handle, IOCTL_DISK_GET_LENGTH_INFO, nullptr, 0, &info, sizeof info, &actual, nullptr))
		return info.Length.QuadPart;
	// Ordinary files provide a portable fixture for the same read-only block path.
	LARGE_INTEGER size {};
	if (GetFileSizeEx(handle, &size)) return size.QuadPart;
	throw MyWin32Error("Cannot get size of physical disk: %%s", GetLastError());
}
