#pragma once

#include <Common.hh>

#include "game/system/GhostFile.hh"
#include "game/util/Registry.hh"

#include <egg/core/eggTaskThread.hh>
#include <sp/ShaUtil.hh>
#include <sp/storage/Storage.hh>

namespace System {

enum class NandResult : u32 {
    Ok = 0x0,
    Busy = 0x2,
    Access = 0x3,
    NoAccess = 0x4,
    NoSpace = 0x7,
    Other = 0x8,
};

class SaveManager {
public:
    struct UnlockFlags {
        u8 _00[0x04 - 0x00];
        u32 flag0;
        u32 flag1;
        u32 flag2;
    };
    static_assert(sizeof(UnlockFlags) == 0x10);

    struct RawLicense {
        u8 _0000[0x0030 - 0x0000];
        u32 unlockFlags[4];
        u8 _0040[0x0080 - 0x0040];
        u16 rules[4];
        u8 _0088[0x8cc0 - 0x0088];
    };
    static_assert(sizeof(RawLicense) == 0x8cc0);

    struct RawSave {
        REPLACE void ReadUnlockFlags(UnlockFlags *flags, u32 licenseId);
        void REPLACED(ReadUnlockFlags)(UnlockFlags *flags, u32 licenseId);

        u8 _00000[0x00008 - 0x00000];
        RawLicense licenses[4];
        u8 _23308[0x28000 - 0x23308];
    };
    static_assert(sizeof(RawSave) == 0x28000);

    class License {
        wchar_t m_miiName[11];
        MiiId m_miiId;
        u8 _001e[0x93f0 - 0x001e];
    };
    static_assert(sizeof(License) == 0x93f0);

    SaveManager();

    REPLACE static SaveManager *CreateInstance();
    static SaveManager *REPLACED(CreateInstance)();
    REPLACE void initAsync();
    void REPLACED(initAsync)();
    static SaveManager *Instance() { return s_instance; }

    bool isBusy() const { return m_isBusy; }

    u32 ghostCount() const;
    RawGhostHeader *rawGhostHeader(u32 i);
    GhostFooter *ghostFooter(u32 i);
    Sha1 courseSHA1(Registry::Course courseId) const;

    void saveLicensesAsync();
    REPLACE void loadGhostHeadersAsync(s32 licenseId, GhostGroup *group);
    REPLACE void loadGhostAsync(s32 licenseId, u32 category, u32 index, u32 courseId);

    u16 *currentLicenseVR() {
        s16 license = m_currentLicenseId;
        if (license < 0 || license >= 4) {
            return nullptr;
        }
        return reinterpret_cast<u16 *>(reinterpret_cast<u8 *>(&m_licenses[license]) + 0x9018);
    }

    u8 *currentLicense() {
        s16 license = m_currentLicenseId;
        if (license < 0 || license >= 4) {
            return nullptr;
        }
        return reinterpret_cast<u8 *>(&m_licenses[license]);
    }
    static constexpr u32 LicenseSize = 0x93f0;

    s16 currentLicenseIndex() const { return m_currentLicenseId; }

private:
    REPLACE void SaveGhostAsync(u32 licenseId, u32 type, u32 slot, GhostFile *ghostFile, u32 r8);
    void REPLACED(SaveGhostAsync)(u32 licenseId, u32 type, u32 slot, GhostFile *ghostFile, u32 r8);

    void initGhostsAsync();
    void initGhosts();
    void initGhosts(const wchar_t *path);
    void initGhosts(SP::Storage::NodeId id);
    void initGhost(SP::Storage::NodeId id);

    void loadGhostHeaders();
    void loadGhosts();
    bool loadGhost(u32 i);
    void saveGhost(GhostFile *file);
    static void GetCourseName(Sha1 courseSHA1, char (&courseName)[0x14 * 2 + 1]);

    static void *InitGhostsTask(void *arg);
    static void LoadGhostHeadersTask(void *arg);
    static void LoadGhostsTask(void *arg);

    u8 _00000[0x00014 - 0x00000];
    RawSave *m_rawSave;
    u8 *m_rawGhostFile;
    EGG::TaskThread *m_taskThread;
    u32 m_ghostCount;
    RawGhostHeader *m_rawGhostHeaders;
    GhostGroup *m_ghostGroup;
    GhostFooter *m_ghostFooters;
    SP::Storage::NodeId *m_ghostIds;
    u8 _00034[0x00035 - 0x00034];
    bool m_saveGhostResult;
    s16 m_currentLicenseId;
    License m_licenses[4];
    u8 _24ff8[0x24ffc - 0x24ff8];
    RawSave *m_otherRawSave;
    bool m_isBusy;
    bool m_isValid;
    bool m_canSave;
    bool m_spCanSave;
    NandResult m_result;

    static SaveManager *s_instance;
    static const std::array<Sha1, 42> s_courseSHA1s;
    static const char *s_courseAbbreviations[0x20];
    static u8 s_ghostInitStack[0x8000];
    static OSThread s_ghostInitThread;
};
static_assert(sizeof(SaveManager) == 0x25008);

} // namespace System