// AudioServerPlugIn.h — build-time shim for Linux.
//
// ShengAudioPlugIn.c is a CoreAudio AudioServerPlugIn. Apple ships that
// interface only in the macOS SDK; the iOS SDK has CoreAudio.framework with
// nothing but CoreAudioTypes.h. build-sheng-audio-hal.py works around it by
// symlinking the three headers out of the macOS SDK, which a Linux host does not
// have. This file declares exactly the subset the plug-in uses, copied from the
// published interface (the AudioServerPlugIn driver API, as documented in
// AudioToolbox/AudioServerPlugIn.h and used by every macOS audio driver).
//
// It is a BUILD-ONLY header: the ABI it describes is Apple's and does not change
// between the SDK that declared it and the one the plug-in runs against.
//
// Do not add anything ShengAudioPlugIn.c does not reference.

#ifndef UNIXNU_COREAUDIO_AUDIOSERVERPLUGIN_SHIM_H
#define UNIXNU_COREAUDIO_AUDIOSERVERPLUGIN_SHIM_H

#include <CoreAudio/CoreAudioTypes.h>
#include <CoreFoundation/CoreFoundation.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- object / class IDs ------------------------------------------ */

typedef UInt32 AudioObjectID;
typedef UInt32 AudioClassID;
typedef UInt32 AudioDeviceIOProcID;
typedef UInt32 AudioUnitParameterID;

typedef struct AudioObjectPropertyAddress {
    AudioObjectPropertySelector mSelector;
    AudioObjectPropertyScope    mScope;
    AudioObjectPropertyElement mElement;
} AudioObjectPropertyAddress;

/* ---------- class IDs --------------------------------------------------- */

enum {
    kAudioObjectClassID          = 'aobj',
    kAudioPlugInClassID          = 'aplg',
    kAudioDeviceClassID          = 'adev',
    kAudioStreamClassID          = 'astr',
    kAudioVolumeControlClassID   = 'vlme',
    kAudioMuteControlClassID     = 'mute',
    kAudioLevelControlClassID    = 'levl',
    kAudioBooleanControlClassID  = 'togl',
};

/* ---------- object property selectors ----------------------------------- */

enum {
    kAudioObjectPropertyBaseClass    = 'bcls',
    kAudioObjectPropertyClass        = 'clas',
    kAudioObjectPropertyOwner        = 'stdv',
    kAudioObjectPropertyName         = 'lnam',
    kAudioObjectPropertyModelName    = 'lmnm',
    kAudioObjectPropertyManufacturer = 'lmak',
    kAudioObjectPropertyElementName  = 'lchn',
    kAudioObjectPropertySerialNumber = 'lsn#',
    kAudioObjectPropertyFirmwareVersion = 'lfwv',
    kAudioObjectPropertyIdentify     = 'iden',
    kAudioObjectPropertyOwnedObjects = 'ownd',
    kAudioObjectPropertyControlList  = 'ctrl',
    kAudioObjectPropertyCustomPropertyInfoList = 'cspi',
};

/* ---------- scopes and elements ----------------------------------------- */

enum {
    kAudioObjectPropertyScopeGlobal = 'glob',
    kAudioObjectPropertyScopeInput  = 'inpt',
    kAudioObjectPropertyScopeOutput = 'outp',
};

enum {
    kAudioObjectPropertyElementMain = 0,
};

/* ---------- device property selectors ----------------------------------- */

enum {
    kAudioDevicePropertyDeviceUID                    = 'uid ',
    kAudioDevicePropertyModelUID                     = 'muid',
    kAudioDevicePropertyTransportType                = 'tran',
    kAudioDevicePropertyRelatedDevices               = 'rel ',
    kAudioDevicePropertyClockDomain                  = 'clkd',
    kAudioDevicePropertyDeviceIsAlive                = 'livn',
    kAudioDevicePropertyDeviceIsRunning              = 'gone',
    kAudioDevicePropertyDeviceCanBeDefaultDevice     = 'dflt',
    kAudioDevicePropertyDeviceCanBeDefaultSystemDevice = 'sflt',
    kAudioDevicePropertyLatency                      = 'latn',
    kAudioDevicePropertyStreams                      = 'stm#',
    kAudioDevicePropertySafetyOffset                 = 'saft',
    kAudioDevicePropertyNominalSampleRate            = 'nsrt',
    kAudioDevicePropertyAvailableNominalSampleRates  = 'nsr#',
    kAudioDevicePropertyIsHidden                     = 'hidn',
    kAudioDevicePropertyPreferredChannelsForStereo   = 'dch2',
    kAudioDevicePropertyPreferredChannelLayout       = 'srnd',
    kAudioDevicePropertyZeroTimeStampPeriod          = 'zstp',
    kAudioDevicePropertyMute                         = 'mute',
    kAudioDevicePropertyClockAlgorithm               = 'clok',
    kAudioDevicePropertyClockIsStable                = 'cstb',
    kAudioDevicePropertyConfigurationApplication     = 'capp',
};

/* ---------- stream property selectors ----------------------------------- */

enum {
    kAudioStreamPropertyIsActive                = 'sact',
    kAudioStreamPropertyDirection               = 'sdir',
    kAudioStreamPropertyTerminalType            = 'term',
    kAudioStreamPropertyStartingChannel         = 'schn',
    kAudioStreamPropertyLatency                 = 'splt',
    kAudioStreamPropertyVirtualFormat           = 'sfmt',
    kAudioStreamPropertyAvailableVirtualFormats = 'sfma',
    kAudioStreamPropertyPhysicalFormat          = 'pft ',
    kAudioStreamPropertyAvailablePhysicalFormats = 'pfta',
};

/* ---------- plug-in host / driver protocol ------------------------------ */

typedef struct AudioServerPlugInHostInterface AudioServerPlugInHostInterface;
typedef AudioServerPlugInHostInterface *AudioServerPlugInHostRef;

typedef struct AudioServerPlugInDriverInterface AudioServerPlugInDriverInterface;
typedef AudioServerPlugInDriverInterface *AudioServerPlugInDriverRef;

typedef struct AudioServerPlugInClientInfo {
    UInt32      mClientID;
    pid_t       mProcessID;
    UInt8       mIsNativeEndian;
    CFStringRef mBundleID;
} AudioServerPlugInClientInfo;

typedef struct AudioServerPlugInIOCycleInfo {
    UInt64          mIOCycleCounter;
    AudioTimeStamp mNominalIOBufferTimeStamp;
    Float64         mCurrentTime;
    Float64         mInputTime;
    Float64         mOutputTime;
    UInt32          mMainHostTicksPerFrame;
    UInt64          mMainHostTicksPerBuffer;
} AudioServerPlugInIOCycleInfo;

enum {
    kAudioServerPlugInIOOperationReadInput   = 'read',
    kAudioServerPlugInIOOperationWriteMix    = 'write',
};

/* The driver interface: a CFPlugIn COM-style vtable. The plug-in defines its
 * own concrete struct with these members; only the layout matters here. */
struct AudioServerPlugInDriverInterface {
    void    *_reserved;
    HRESULT (*QueryInterface)(void *inDriver, REFIID inUUID, LPVOID *outInterface);
    ULONG   (*AddRef)(void *inDriver);
    ULONG   (*Release)(void *inDriver);
    OSStatus (*Initialize)(AudioServerPlugInDriverRef inDriver, AudioServerPlugInHostRef inHost);
    OSStatus (*CreateDevice)(AudioServerPlugInDriverRef inDriver, CFStringRef inDeviceUID,
                             CFDictionaryRef inDeviceInfo, AudioObjectID *outDeviceObjectID);
    OSStatus (*DestroyDevice)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID);
    OSStatus (*AddDeviceClient)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                                const AudioServerPlugInClientInfo *inClientInfo);
    OSStatus (*RemoveDeviceClient)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                                   const AudioServerPlugInClientInfo *inClientInfo);
    OSStatus (*PerformDeviceConfigurationChange)(AudioServerPlugInDriverRef inDriver,
                                                 AudioObjectID inDeviceObjectID,
                                                 UInt64 inChangeAction, void *inChangeInfo);
    OSStatus (*AbortDeviceConfigurationChange)(AudioServerPlugInDriverRef inDriver,
                                               AudioObjectID inDeviceObjectID,
                                               UInt64 inChangeAction, void *inChangeInfo);
    Boolean  (*HasProperty)(AudioServerPlugInDriverRef inDriver, AudioObjectID inObjectID,
                            pid_t inClientProcessID, const AudioObjectPropertyAddress *inAddress);
    OSStatus (*IsPropertySettable)(AudioServerPlugInDriverRef inDriver, AudioObjectID inObjectID,
                                   pid_t inClientProcessID, const AudioObjectPropertyAddress *inAddress,
                                   Boolean *outIsSettable);
    OSStatus (*GetPropertyDataSize)(AudioServerPlugInDriverRef inDriver, AudioObjectID inObjectID,
                                    pid_t inClientProcessID, const AudioObjectPropertyAddress *inAddress,
                                    UInt32 inQualifierDataSize, const void *inQualifierData,
                                    UInt32 *outDataSize);
    OSStatus (*GetPropertyData)(AudioServerPlugInDriverRef inDriver, AudioObjectID inObjectID,
                                pid_t inClientProcessID, const AudioObjectPropertyAddress *inAddress,
                                UInt32 inQualifierDataSize, const void *inQualifierData,
                                UInt32 inDataSize, UInt32 *outDataSize, void *outData);
    OSStatus (*SetPropertyData)(AudioServerPlugInDriverRef inDriver, AudioObjectID inObjectID,
                                pid_t inClientProcessID, const AudioObjectPropertyAddress *inAddress,
                                UInt32 inQualifierDataSize, const void *inQualifierData,
                                UInt32 inDataSize, const void *inData);
    OSStatus (*StartIO)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                        AudioDeviceIOProcID inIOProcID, void *inClientData);
    OSStatus (*StopIO)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                       AudioDeviceIOProcID inIOProcID);
    OSStatus (*GetZeroTimeStamp)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                                 UInt64 *outSampleTime, UInt64 *outHostTime, UInt64 *outSeed);
    OSStatus (*WillDoIOOperation)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                                  UInt32 inOperationID, Boolean *outWillDo,
                                  Boolean *outWillDoInPlace);
    OSStatus (*BeginIOOperation)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                                 UInt32 inOperationID, UInt32 inIOBufferFrameSize,
                                 const AudioServerPlugInIOCycleInfo *inIOCycleInfo);
    OSStatus (*DoIOOperation)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                              AudioObjectID inStreamObjectID, UInt32 inClientID, UInt32 inOperationID,
                              UInt32 inIOBufferFrameSize, const AudioServerPlugInIOCycleInfo *inIOCycleInfo,
                              void *ioMainBuffer, void *ioSecondaryBuffer);
    OSStatus (*EndIOOperation)(AudioServerPlugInDriverRef inDriver, AudioObjectID inDeviceObjectID,
                               UInt32 inOperationID, UInt32 inIOBufferFrameSize,
                               const AudioServerPlugInIOCycleInfo *inIOCycleInfo);
};

/* Factory entry point the plug-in exports (CFPlugInFactories in Info.plist). */
typedef void *(*AudioServerPlugInDriverFactory)(CFAllocatorRef inAllocator, CFUUIDRef inRequestedTypeUUID);

#ifdef __cplusplus
}
#endif

#endif /* UNIXNU_COREAUDIO_AUDIOSERVERPLUGIN_SHIM_H */
