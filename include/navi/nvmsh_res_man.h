#pragma once
#include <stddef.h>

#include "ml/work_event.h"
#include "navi/nvmsh_res_obj.h"
#include "types.h"

namespace mtl {
class ALLOC_HANDLE;
} // namespace mtl

namespace mm {
struct Vec3;
} // namespace mm

namespace ml {
class FileHandleTh;
} // namespace ml

namespace navi {

class NvmshResMemMan;
struct _NaviCalcResTbl;
struct _NvMhAllWorldHead;
struct unknown003;

// Offsets of the connect resources of the world, read by calcConectInfoUpdate (0x71008efe18); the second layer's is
// the second word.
struct _NvMhAllWrdConectHead {
  u32 unknown00; // Inferred role: offset of the first layer's connect resource, 0 when absent; original member name unknown.
  u32 unknown04; // Inferred role: offset of the second layer's connect resource, 0 when absent; original member name unknown.
};

static_assert(sizeof(_NvMhAllWrdConectHead) == 0x08, "");

// Header of a connect resource, with the offsets calcConectInfoUpdate reads; the original type name is unknown.
struct unknown015 {
  u8 _00[0x08];
  u32 unknown08;
  u8 _0c[4];
  u32 unknown10;
  u8 _14[4];
  u32 unknown18;
  s32 unknown1c; // Inferred role: element count of the bit table; original member name unknown.
  u32 unknown20;
  u8 _24[4];
  u32 unknown28;
  u8 _2c[4];
  u32 unknown30;
  s32 unknown34;
  u32 unknown38;
  s32 unknown3c;
  u8 _40[8];
  u32 unknown48;
};

static_assert(offsetof(unknown015, unknown08) == 0x08, "");
static_assert(offsetof(unknown015, unknown1c) == 0x1c, "");
static_assert(offsetof(unknown015, unknown3c) == 0x3c, "");
static_assert(offsetof(unknown015, unknown48) == 0x48, "");

// Loads and updates the navigation mesh resources and their memory.
class NvmshResMan : public ml::IWorkEvent {
public:
  NvmshResMan(mtl::ALLOC_HANDLE handle, int size1, int size2);
  ~NvmshResMan();
  bool setupResource(const u8 *data, const char *name);
  void releaseResource();
  void notResCall(int unknown);
  void calcCheckPiece();
  void tail();
  void resourceUpdate();
  void resourceNaviUpdate();
  void update();
  void resInfoUpdate(const mm::Vec3 &position, bool unknown, const mm::Vec3 &previous, int index);
  void calcConectInfoUpdate(const _NvMhAllWorldHead *world, const _NvMhAllWrdConectHead *conect);
  void updateMemMove(const mm::Vec3 &position, bool unknown, const mm::Vec3 &previous, int index);
  bool OnFileEvent(ml::EventFileTh *event) override;

  ml::FileHandleTh *m_fileHandleTh[4]; // Inferred role: file handles cancelled by releaseResource. Named after the game type (decision 58).
  u8 *unknown28[4];                    // Inferred role: cleared together with the matching file handle; original member name unknown.
  NvmshResMemMan *unknown48;           // Inferred role: memory manager; original member name unknown.
  const u8 *unknown50;                 // Inferred role: resource data stored by setupResource; original member name unknown.
  u8 *unknown58;                       // Inferred role: cleared by setupResource and notResCall, stored by resInfoUpdate; original member name unknown.
  u8 *unknown60;                       // Inferred role: cleared by setupResource and notResCall, stored by resInfoUpdate; original member name unknown.
  u8 _68[0xb0 - 0x68];
  // The 26 loaded resource data blocks released by releaseResource (0x71008ef2e0) and re-read by notResCall
  // (0x71008ef780), which indexes them one by one; the constructor inits them in pairs.
  NvmshResData m_nvmshResData[26]; // Inferred role: loaded navigation mesh resources. Named after the game type (decision 58).
  u8 _15d0[0x16a0 - 0x15d0];
  u16 unknown16a0; // Inferred role: cleared by notResCall after its layers are reset; original member name unknown.
  u8 _16a2[0x16a4 - 0x16a2];
  u32 unknown16a4; // Inferred role: flags, bit 1 set once the read range is valid; original member name unknown.
  u8 *unknown16a8; // Inferred role: allocation made by the constructor and released by the destructor; original member name unknown.
  u8 _16b0[0x16b8 - 0x16b0];
  // The two calculation layers zeroed by notResCall: it clears 0x380 bytes and points the unknown1b8 of both at the read
  // range. calcNaviInfoUpdate (0x71008efb00) fills their way point tables at 0x190 and 0x350.
  _NaviCalcResTbl *m_naviCalcResTbl; // Inferred role: per-layer calculation tables. Named after the game type (decision 58).
  u8 _16c0[0x16c8 - 0x16c0];
  unknown003 *unknown16c8; // Inferred role: read range of the navigation mesh; original member name unknown.
  u8 _16d0[8];
  u8 *unknown16d8; // Inferred role: pool of the agents' root list buffers, read by the NvmshAcMan constructor; original member name unknown.
  u8 _16e0[4];
  int unknown16e4; // Inferred role: root list entries per agent, read by the NvmshAcMan constructor; original member name unknown.
  s16 unknown16e8; // Inferred role: compared with notResCall's argument and stored from it; original member name unknown.
  u16 unknown16ea; // Inferred role: inverse of unknown16ec; original member name unknown.
  u16 unknown16ec; // Inferred role: flipped by tail; original member name unknown.
};

static_assert(offsetof(NvmshResMan, m_fileHandleTh) == 0x08, "");
static_assert(offsetof(NvmshResMan, unknown28) == 0x28, "");
static_assert(offsetof(NvmshResMan, m_nvmshResData) == 0xb0, "");
static_assert(offsetof(NvmshResMan, unknown48) == 0x48, "");
static_assert(offsetof(NvmshResMan, unknown50) == 0x50, "");
static_assert(offsetof(NvmshResMan, unknown58) == 0x58, "");
static_assert(offsetof(NvmshResMan, unknown60) == 0x60, "");
static_assert(offsetof(NvmshResMan, unknown16a0) == 0x16a0, "");
static_assert(offsetof(NvmshResMan, unknown16a4) == 0x16a4, "");
static_assert(offsetof(NvmshResMan, unknown16a8) == 0x16a8, "");
static_assert(offsetof(NvmshResMan, m_naviCalcResTbl) == 0x16b8, "");
static_assert(offsetof(NvmshResMan, unknown16c8) == 0x16c8, "");
static_assert(offsetof(NvmshResMan, unknown16d8) == 0x16d8, "");
static_assert(offsetof(NvmshResMan, unknown16e4) == 0x16e4, "");
static_assert(offsetof(NvmshResMan, unknown16e8) == 0x16e8, "");
static_assert(offsetof(NvmshResMan, unknown16ea) == 0x16ea, "");
static_assert(offsetof(NvmshResMan, unknown16ec) == 0x16ec, "");
static_assert(sizeof(NvmshResMan) == 0x16f0, "");

} // namespace navi
