// Native macOS physical disk capacity. GPL v2 or later.
#include <cerrno>
#include <cstring>
#include <cwchar>
#include <limits>
#include <sys/disk.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <vd2/system/error.h>
#include <idephysdisk.h>

bool ATIDEIsPhysicalDiskPath(const wchar_t *path) {
	if (!path || wcsncmp(path, L"/dev/", 5)) return false;
	path += 5;
	if (*path == L'r') ++path;
	if (wcsncmp(path, L"disk", 4)) return false;
	path += 4;
	for (;;) {
		if (*path < L'0' || *path > L'9') return false;
		do { ++path; } while (*path >= L'0' && *path <= L'9');
		if (!*path) return true;
		if (*path++ != L's') return false;
	}
}

sint64 ATIDEGetNativePhysicalDiskSize(const VDFile& file) {
	// VDFile's native macOS handle stores the descriptor plus one (zero is closed).
	const int fd = file.getRawHandle() ? (int)(reinterpret_cast<sintptr>(file.getRawHandle()) - 1) : -1;
	struct stat info {};
	if (fstat(fd, &info))
		throw MyError("Cannot inspect physical disk: %s", strerror(errno));
	if (S_ISREG(info.st_mode)) return info.st_size;
	uint64 blocks = 0;
	uint32 blockSize = 0;
	if (ioctl(fd, DKIOCGETBLOCKCOUNT, &blocks) || ioctl(fd, DKIOCGETBLOCKSIZE, &blockSize))
		throw MyError("Cannot get size of physical disk: %s", strerror(errno));
	if (!blockSize || blocks > (uint64)std::numeric_limits<sint64>::max() / blockSize)
		throw MyError("Physical disk size is outside the supported byte range.");
	return (sint64)(blocks * blockSize);
}
