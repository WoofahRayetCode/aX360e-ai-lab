// SPDX-License-Identifier: WTFPL

#include <string>

#include "xenia/base/logging.h"
#include "xenia/base/system.h"
#include "xenia/ui/native_crash_dialog.h"

namespace xe {

std::string GetPlatformDescription() {
  return "Android ARM64 (aX360e AI Lab)";
}

namespace ui {

bool ShowPlatformNativeCrashDialog(const CrashReport& report,
                                   const Window* window) {
  (void)window;
  XELOGE("{}", FormatNativeCrashDialogText(report));
  return false;
}

}  // namespace ui
}  // namespace xe
