//
// patch.h - Refactored to use Properties library
//

#ifndef _patch_h
#define _patch_h

#include <circle/types.h>
#include <Properties/propertiesfatfsfile.h>

class CVoiceHandler;

class CPatch
{
public:
    CPatch(CVoiceHandler *pVoices = nullptr);
    
    // Load patch from properties file
    bool LoadFromProperties(CPropertiesFatFsFile *pProperties);
    
    // Save current voice settings to properties
    bool SaveToProperties(CPropertiesFatFsFile *pProperties);
    
private:
    CVoiceHandler* m_pVoices;
    
};

#endif
