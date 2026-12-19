#include "navi/nvmsh_res_man.h"

#include <string.h>

#include "ml/dev_file_th.h"
#include "mtl/mem_manager.h"
#include "navi/nvmsh_ac_obj_base.h"
#include "navi/nvmsh_res_mem_man.h"

namespace navi {

NvmshResMan::~NvmshResMan() {
  for (s32 i = 0; i < 4; ++i) {
    if (m_fileHandleTh[i] != nullptr) {
      ml::DevFileTh::cancel(m_fileHandleTh[i], false);
    }

    m_fileHandleTh[i] = nullptr;
  }

  if (unknown48 != nullptr) {
    delete unknown48;
    unknown48 = nullptr;
  }

  if (unknown16a8 != nullptr) {
    mtl::MemManager::deallocate(unknown16a8, 0, false);
    unknown16a8 = nullptr;
  }
}

// Cancels the four pending reads, releases the 26 resource data blocks and marks the resource as released.
void NvmshResMan::releaseResource() {
  // Clears bits 0, 1, 3 and 12 to 15, then sets bits 0 and 3.
  unknown16a4 = (unknown16a4 & 0xff00fff4) | 9;
  for (s32 i = 0; i < 26; ++i) {
    m_nvmshResData[i].unknown00 |= 4;
    m_nvmshResData[i].unknown04 = 0;
  }

  for (s32 i = 0; i < 4; ++i) {
    if (m_fileHandleTh[i] != nullptr) {
      ml::DevFileTh::cancel(m_fileHandleTh[i], false);
    }

    m_fileHandleTh[i] = nullptr;
    unknown28[i] = nullptr;
  }
}

// Clears bits 0 to 2 and 26; when bit 3 is set, sets bit 2 and clears bits 0 to 3.
void NvmshResMan::notResCall(int unknown) {
  unknown16a4 &= ~0x04000007;
  unknown50 = nullptr;
  unknown58 = nullptr;
  unknown60 = nullptr;
  if ((unknown16a4 & 8) != 0) {
    unknown16a4 = (unknown16a4 & ~0xf) | 4;
  }

  if (unknown16e8 != unknown) {
    unknown16e8 = unknown;
    unknown16a4 |= 4;
  }

  if ((unknown16a4 & 4) != 0) {
    for (s32 i = 0; i < 26; ++i) {
      m_nvmshResData[i].unknown00 |= 4;
      m_nvmshResData[i].unknown04 = 0;
    }
  }

  memset(m_naviCalcResTbl, 0, sizeof(_NaviCalcResTbl) * 2);
  m_naviCalcResTbl[0].unknown1b8 = unknown16c8;
  m_naviCalcResTbl[1].unknown1b8 = unknown16c8;
  unknown16a0 = 0;
  for (s32 i = 0; i < 26; ++i) {
    m_nvmshResData[i].update(unknown48);
  }
}

// The game inlines calcMemMove and notResCall here (same unit).
void NvmshResMan::updateMemMove(const mm::Vec3 &position, bool unknown, const mm::Vec3 &previous, int index) {
  if ((unknown16a4 & 0x10) != 0) {
    if ((unknown16a4 & 0xf0000) == 0) {
      unknown48->calcMemMove();
    }
    unknown16a4 = (unknown16a4 & ~0x30) | 0x20;
  }

  if (unknown50 != nullptr && (unknown16a4 & 1) == 0) {
    resInfoUpdate(position, unknown, previous, index);
    return;
  }
  notResCall(index);
}

// Inferred helper: fills the connect tables of one layer from its connect resource; original name unknown. The names
// unknown001 to unknown003 are taken in the unit (nvmsh_res_obj.cpp), so this one is the next free name.
static void unknown004(NvmshResMan *resMan, int layer, const u8 *resource) {
  const unknown015 *connect = reinterpret_cast<const unknown015 *>(resource);
  u32 size = (connect->unknown1c / 32) * 4 + 4;
  u32 padding = 0;
  if ((size & 0x1c) != 0) {
    padding = 0x20 - (size & 0x1c);
  }
  resMan->m_naviCalcResTbl[layer].unknown13c = padding + size;
  _NaviCalcResTbl *table = &resMan->m_naviCalcResTbl[layer];
  table->unknown148 = resource;
  table->unknown150 = reinterpret_cast<const u16 *>(resource + connect->unknown08);
  table->unknown158 = reinterpret_cast<const u16 *>(resource + connect->unknown10);
  table->unknown160 = reinterpret_cast<const unknown017 *>(resource + connect->unknown18);
  table->unknown168 = reinterpret_cast<const u32 *>(resource + connect->unknown20);
  table->unknown170 = reinterpret_cast<const unknown019 *>(resource + connect->unknown28);
  table->unknown178 = resource + connect->unknown48;
  if (connect->unknown34 != 0) {
    table->unknown180 = resource + connect->unknown30;
  }
  if (connect->unknown3c != 0) {
    table->unknown188 = reinterpret_cast<const u16 *>(resource + connect->unknown38);
  }
}

void NvmshResMan::calcConectInfoUpdate(const _NvMhAllWorldHead *world, const _NvMhAllWrdConectHead *conect) {
  if (conect->unknown00 != 0) {
    unknown004(this, 0, unknown50 + conect->unknown00);
  }
  if (conect->unknown04 != 0) {
    unknown004(this, 1, unknown50 + conect->unknown04);
  }
}

// Ruling 8: the game inlines calcPieceMem here because the two files share a unit (nvmsh_res_obj.cpp includes both), so
// this calls it instead of repeating the loop; the call form gives the game's 20 instructions.
void NvmshResMan::calcCheckPiece() {
  if ((unknown16a4 & 0xf0000) != 0) {
    return;
  }
  if (unknown48->calcPieceMem()) {
    unknown16a4 |= 0x10;
  }
}

void NvmshResMan::tail() {
  u16 value = unknown16ec == 0;
  u16 inverse = unknown16ec != 0;
  unknown16ec = value;
  unknown16ea = inverse;
}

void NvmshResMan::resourceUpdate() {
  if ((unknown16a4 & 0x20) != 0) {
    unknown16a4 &= ~0x20;
  } else if ((unknown16a4 & 0x12) == 2) {
    resourceNaviUpdate();
  }
}

void NvmshResMan::update() {
  resourceUpdate();
  calcCheckPiece();
}

bool NvmshResMan::OnFileEvent(ml::EventFileTh *event) {
  if (event->type == ml::EventFileTh::TYPE_UNKNOWN_2) {
    for (int i = 0; i < 4; ++i) {
      if (m_fileHandleTh[i] == event->unknown08) {
        m_fileHandleTh[i] = nullptr;
        unknown16a4 &= ~(0x10000u << i);
        break;
      }
    }
  }

  return true;
}

} // namespace navi
