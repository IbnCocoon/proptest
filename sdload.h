//
// sdload.h - Using Properties library
//

#ifndef _SDLOAD_H_
#define _SDLOAD_H_

#include <circle/actled.h>
#include <circle/types.h>
#include <SDCard/emmc.h>
#include <circle/fs/fat/fatfs.h>
#include <circle/devicenameservice.h>
#include <Properties/propertiesfatfsfile.h>


#define MAX_PATCHES     8
#define DRIVE           "SD:"

class CInterruptSystem;
class CTimer;

class CSDLoad
{
public:
    CSDLoad(CInterruptSystem* pInterrupt, CTimer* pTimer);
    
    bool Initialize();                  // Mount SD card
    bool LoadPatches();                 // Load all patches
    
    // Get a properties object for a patch
    CPropertiesFatFsFile* GetPatchProperties(unsigned index);
    
    // Save a patch (new capability!)
    bool SavePatch(unsigned index, CPropertiesFatFsFile *pProps);
            
private:
    CEMMCDevice     m_EMMC;
    FATFS			m_FileSystem;
    CActLED         m_ActLED;
    
    // Store properties files instead of raw buffers
    CPropertiesFatFsFile* m_pPatchProps[MAX_PATCHES];
};

#endif
