#pragma once
#include "types.h"

namespace apps {

// Name given by the xc2 symbol _ZN4apps17FrameworkLauncher12getBuildInfoEv. Layout from the defaults that apps::LauncherApp::LauncherApp (1.0.0: 0x7100001c90,
// the copy at 0x6a8 of the object) and tl::TitleApp::wkStandbyLogin (0x71001423ec, a stack copy) store; the members are otherwise unknown.
struct SceneBuildInfo {
  SceneBuildInfo()
      : unknown00(0x7e), unknown08(0), unknown10(0x300000), unknown14(0), unknown18(0), unknown38(0), unknown3c(0x14000000), unknown40(0x80), unknown44(0x1000), unknown48(0), unknown4c(true),
        unknown60(0x40) {}

  u32 unknown00;
  u8 _04[0x08 - 0x04];
  u64 unknown08;
  u32 unknown10;
  u32 unknown14;
  u8 unknown18;
  u8 _19[0x38 - 0x19];
  u32 unknown38;
  u32 unknown3c;
  u32 unknown40;
  u32 unknown44;
  u32 unknown48;
  bool unknown4c;
  u8 _4d[0x60 - 0x4d];
  u32 unknown60;
  u8 _64[0x68 - 0x64];
};

static_assert(sizeof(SceneBuildInfo) == 0x68, "");

} // namespace apps
