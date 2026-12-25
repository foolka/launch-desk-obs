#include <windows.h>
#include "launcher.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QLibrary>
#include <QTimer>
#include <QCheckBox>
#include <iostream>

// Test the actual release DLL against only the small public frontend API it consumes.
int main(int argc, char **argv) {
	QApplication app(argc, argv);
	QTemporaryDir temp;
	if (!temp.isValid() || !app.arguments().contains("--launch-desk-test")) return 1;
	qputenv("LAUNCH_DESK_TEST_PROFILE", temp.path().toUtf8());
	const auto bin = QCoreApplication::applicationDirPath();
	QLibrary frontend(bin + "/obs-frontend-api.dll"), plugin(bin + "/launch-desk-obs.dll");
	if (!frontend.load() || !plugin.load()) { std::cerr << "DLL load failed\n"; return 1; }
	const auto load = reinterpret_cast<bool(*)()>(plugin.resolve("obs_module_load"));
	const auto post = reinterpret_cast<void(*)()>(plugin.resolve("obs_module_post_load"));
	const auto unload = reinterpret_cast<void(*)()>(plugin.resolve("obs_module_unload"));
	const auto event = reinterpret_cast<void(*)(int)>(frontend.resolve("test_event"));
	const auto widget = reinterpret_cast<QWidget*(*)()>(frontend.resolve("test_dock"));
	if (!load || !post || !unload || !event || !widget || !load()) return 1;
	post();
	if (!widget() || widget()->findChild<QCheckBox *>("reward-desk-enabled")->isChecked()) return 1;
	const auto dudos = widget()->findChild<QCheckBox *>("dudos-desk-enabled");
	if (!dudos || dudos->isChecked() || !widget()->findChild<QCheckBox *>("dudos-desk-tray")) return 1;
	const auto ornament = widget()->findChild<QCheckBox *>("ornament-desk-enabled");
	const auto tray = widget()->findChild<QCheckBox *>("ornament-desk-tray");
	if (!ornament || !tray || ornament->isChecked() || tray->isChecked()) return 1;
	event(26); event(26); event(13); event(15); event(36);
	unload();
	if (widget() || QFile::exists(temp.path() + "/settings.json")) return 1;
	std::cout << "Release DLL: exports, dock registration, default-off startup, repeated events, shutdown and no unsolicited writes passed\n";
	if (qEnvironmentVariableIsSet("LAUNCH_DESK_PROCESS_TEST")) {
		const auto target = temp.path() + "/OrnamentDesk.exe";
		if (!QFile::copy(bin + "/launch-fixture.exe", target)) return 1;
		if (processState(target) != ProcessState::Absent) { std::cerr << "Cannot isolate the Ornament Desk fixture\n"; return 1; }
		auto entries = defaults();
		for (auto &entry : entries) if (entry.id == "ornament-desk") {
			entry.path = target; entry.automatic = false; entry.enabled = true; entry.inTray = true;
		}
		if (!saveConfig(temp.path() + "/settings.json", entries, "en")) return 1;
		post(); event(26); event(26);
		// The sixth app is scheduled after 5.2 s and the fixture lives for 6 s.
		QTimer::singleShot(7500, &app, [&] {
			if (processState(target) != ProcessState::Running) { unload(); app.exit(1); return; }
			event(13); event(15); event(26);
		});
		QTimer::singleShot(13500, &app, [&] {
			if (processState(target) != ProcessState::Absent) { unload(); app.exit(1); return; }
			event(26);
			QTimer::singleShot(7000, &app, [&] {
				const bool absent = processState(target) == ProcessState::Absent;
				event(17); unload();
				if (absent) std::cout << "Release DLL: Ornament autostart through worker with --start-tray and no relaunch after fixture exit passed\n";
				app.exit(absent ? 0 : 1);
			});
		});
		return app.exec();
	}
	return 0;
}
