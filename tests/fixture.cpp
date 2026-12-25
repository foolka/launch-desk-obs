#include <windows.h>
#include <shellapi.h>
#include <string>
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	int count = 0;
	auto **args = CommandLineToArgvW(GetCommandLineW(), &count);
	// Only stay alive for the Ornament host test if Explorer passed the exact tray flag.
	wchar_t module[MAX_PATH]{};
	GetModuleFileNameW(nullptr, module, MAX_PATH);
	if (std::wstring(module).find(L"\\OrnamentDesk.exe") != std::wstring::npos &&
		(!args || count != 2 || std::wstring(args[1]) != L"--start-tray")) {
		if (args) LocalFree(args);
		return 1;
	}
	if (args && count >= 3 && std::wstring(args[1]) == L"--report") {
		wchar_t directory[32768]{}; GetCurrentDirectoryW(32768, directory);
		std::wstring report(directory); report += L"\n";
		for (int i = 3; i < count; ++i) { report += args[i]; report += L"\n"; }
		HANDLE file = CreateFileW(args[2], GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file != INVALID_HANDLE_VALUE) {
			DWORD written = 0; WriteFile(file, report.data(), static_cast<DWORD>(report.size() * sizeof(wchar_t)), &written, nullptr); CloseHandle(file);
		}
	}
	if (args) LocalFree(args);
	Sleep(6000);
	return 0;
}
