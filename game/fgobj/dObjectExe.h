#pragma once

#include "Sv/dSvFgName.h"
#include "nn/math/math_Vector3.h"
#include "types.h"

namespace nw {
namespace gfx {
class MeshRenderer;
} // namespace gfx
} // namespace nw

namespace fgobj {
// An object that is shown and is not (yet) a part of the field (ObjectBase and ObjectExe of the game in one, only what is
// used is named)
class ObjectExe
{
public:
    enum Flag
    {
        FLAG_ALPHA = 0x800,         // drawn with alpha
        FLAG_TRANSLUCENT = 0x20000, // drawn after all that is solid
    };

    // called before the object is drawn, when its material is set
    typedef void (*DrawFunc)(ObjectExe* object, nw::gfx::MeshRenderer* renderer);

    ObjectExe() = delete;
    virtual ~ObjectExe();
    virtual bool IsBefore(const void* other) const;
    virtual void* FindInsertPosition(void* start) const;
    virtual bool vf_0x10();
    virtual void Finalize();
    virtual u8 GetFallDirection();
    virtual void StartFall(u8 direction);
    virtual s32 Execute();
    // Keeps an object of PlaceOther for one more frame and moves it (false: it is another one)
    virtual bool Refresh(const SvFgName* item, const nn::math::VEC3* position, const nn::math::VEC3* scale, s32 id);

    ObjectExe* m_pPrev;             // 0x004
    ObjectExe* m_pNext;             // 0x008
    u8 unk_0xC[0x28];
    nn::math::VEC3 m_UnitPosition;  // 0x034 (trees are not drawn when it is too far away)
    u8 unk_0x40[0x28];
    u32 m_Flags;                    // 0x068 Flag
    u8 unk_0x6C[0xC];
    DrawFunc m_pDrawFunc;           // 0x078 (NULL: none)
    u8 unk_0x7C[0x98];
    s32 m_Unk0x114;                 // 0x114 (outdoors nothing uses it: -1)
    u8 unk_0x118[8];
    u8 m_Alpha;                     // 0x120
    u8 unk_0x121[3];
};
ASSERT_SIZE(ObjectExe, 0x124);

// the process of the objects of a field (cut off, only what is used is named)
class Proc
{
public:
    Proc() = delete;

    u8 unk_0x0[0x3598];
    ObjectExe* m_pFirstExeObject; // 0x3598 (NULL: none)
};
ASSERT_SIZE(Proc, 0x359C);

extern Proc* s_pProc; // (NULL: there is no field)

// Shows an item at a position in this frame. In the next one it is gone again, unless it is called again with the same item and
// id (then the object only moves). false: there is no room for one more.
bool PlaceOther(const SvFgName& item, const nn::math::VEC3* position, const nn::math::VEC3* scale, s32 id, f32 shadowSize,
                bool faceCameraIndoors, bool hasShadow, s16 rotateY, bool withFlag40000);
// where an item lies on its unit
void GetObjectPosition(nn::math::VEC3* out, const SvFgName& item, s32 x, s32 z, bool useObjectHeight);
// The objects of the field are shown in a wider area in this frame (for a camera that is further away)
void SetUnk94FE5C();
} // namespace fgobj
