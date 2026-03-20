//
// sdload.cpp - Using Properties library
//

#include "sdload.h"
#include <circle/logger.h>
#include <circle/util.h>

static const char FromSDLoad[] = "sdload";

CSDLoad::CSDLoad(CInterruptSystem* pInterrupt, CTimer* pTimer)
:   m_EMMC(pInterrupt, pTimer, &m_ActLED)
{
	for( unsigned i = 0; i < MAX_PATCHES; i++)
	{
		m_pPatchProps[i] = nullptr;
	}
}

bool CSDLoad::Initialize()
{
    if (!m_EMMC.Initialize()) {
        CLogger::Get()->Write(FromSDLoad, LogPanic, "SD card init failed");
        return false;
    }
    
	// Mount file system
	if (f_mount (&m_FileSystem, DRIVE, 1) != FR_OK)
	{
		CLogger::Get()->Write(FromSDLoad, LogPanic, "Cannot mount drive: %s", DRIVE);
	}
    
    return true;
}

bool CSDLoad::LoadPatches()
{   
	// Fixed array of filenames
    const char* patchFiles[MAX_PATCHES] =
    {
        "/patches/patch0.txt",
        "/patches/patch1.txt",
        "/patches/patch2.txt",
        "/patches/patch3.txt",
        "/patches/patch4.txt",
        "/patches/patch5.txt",
        "/patches/patch6.txt",
        "/patches/patch7.txt"
    };
	
	for (unsigned i = 0; i < MAX_PATCHES; i++)
    {
		m_pPatchProps[i] = new CPropertiesFatFsFile( patchFiles[i], &m_FileSystem);
    
		if (!m_pPatchProps[i]->Load())
		{
			CLogger::Get()->Write(FromSDLoad, LogPanic, "Error loading properties from %s (line %u)",
					patchFiles[i], m_pPatchProps[i]->GetErrorLine());
			return false;
		}
	}
	
    return true;
}

CPropertiesFatFsFile* CSDLoad::GetPatchProperties(unsigned index)
{	
    return m_pPatchProps[index];
}

bool CSDLoad::SavePatch(unsigned index, CPropertiesFatFsFile *pProps)
{
    // Save properties to file
    return true;
}
