// Keep the large-offset fixture sparse instead of allocating 4GB on the runner.
#include <windows.h>
#include <winioctl.h>
#include <vd2/system/file.h>
#include <vd2/system/error.h>

void ATTestMakePhysicalDiskFixtureSparse(const VDFile& file) {
	DWORD actual = 0;
	if (!DeviceIoControl(file.getRawHandle(), FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &actual, nullptr))
		throw MyWin32Error("Cannot make physical disk test fixture sparse: %%s", GetLastError());
}
