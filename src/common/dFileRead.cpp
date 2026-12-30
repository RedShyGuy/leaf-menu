#include "common/dFileRead.h"

#include "sead/seadFileDevice.h"
#include "ssys/ma/dFile.h"

namespace fileread {
bool ReadAt(ssys::ma::File* file, u32 offset, void* buffer, s32 size)
{
    return size > 0 && file->m_pDevice->trySeek(&file->m_Handle, offset, sead::FileDevice::SEEK_ORIGIN_BEGIN) &&
           file->Read(static_cast<u8*>(buffer), size) == static_cast<u32>(size);
}
} // namespace fileread
