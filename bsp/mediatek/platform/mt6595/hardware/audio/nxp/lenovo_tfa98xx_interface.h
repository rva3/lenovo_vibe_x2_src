#ifndef _LENOVO_TFA98XX_INTERFACE_
#define _LENOVO_TFA98XX_INTERFACE_

#include <utils/Log.h>

#ifdef fprintf
#undef fprintf
#endif
#ifdef printf
#undef printf
#endif
#define printf(fmt, args...) ALOGE(fmt,##args)
#define fprintf(fmt,args...) printf(args)
//#define LOG_TAG "LenovoNxpTfa9890"

#define Sleep(ms) usleep((ms)*1000)
#define TFA98XX_TRY_TIMES                 (300)
#define TFA98XX_MUTE_AMP_WAITING_TIME     (1000)
#define TFA98XX_COLD_STARTUP_WAITING_TIME (2000)
#define TFA98XX_DSP_STABLE_TIME           (25000)
#define TFA98XX_CALIBRATION_WAITING_TIME  (25000)
#define TFA98XX_NOMINAL_IMPEDANCE         (6.0)
#define TFA98XX_NOMINAL_IMPEDANCE_MIN     (TFA98XX_NOMINAL_IMPEDANCE*0.8)
#define TFA98XX_NOMINAL_IMPEDANCE_MAX     (TFA98XX_NOMINAL_IMPEDANCE*1.2)
#define TFA98XX_WS_FLAG                   (1)
#define TFA98XX_MUSIC_BYPASS_FLAG         (0)
#define TFA98XX_PHONE_BYPASS_FLAG         (0)
#define _fileno fileno
#define _GNU_SOURCE   /* to avoid link issues with sscanf on NxDI? */
#define I2C_SLAVE _IO('N',1)
#define TFA_I2CDEVICE		"/dev/tfa9890"	
#define TFA_I2CSLAVEBASE		(0x34)              // tfa device slave address of 1st (=left) device
#define TFA9890_SLAVE_ADDRESS 0x68

#define SAMPLE_RATE 44100
#define LOCATION_FILES "system/etc/smartpa_params/"
#define COlDBOOT_PATCH_FILENAME "coldboot.patch"
#define LENOVO_PATCH_FILENAME "TFA9890_N1C3_2_1_1.patch"
#define LENOVO_CONFIG_FILENAME "TFA9890_N1B12_N1C3_v2.config"
#define LENOVO_SPEAKER_FILENAME "X2_0630.speaker"

#define LENOVO_MUSIC_PRESET            "HQ0630_0_0_X2_0630.preset"
#define LENOVO_MUSIC_EQ                "HQ0630_0_0_X2_0630.eq"

#define LENOVO_SPEECH_HQ_PRSET         "Speech0701-Flat2_0_0_X2_0630.preset" 
#define LENOVO_SPEECH_HQ_EQ            "Speech0701-Flat2_0_0_X2_0630.eq"

extern int tfa98xxDiag_trace;

#define TRACEIN  if(tfa98xxDiag_trace) printf("Enter %s\n", __FUNCTION__)
#define TRACEOUT if(tfa98xxDiag_trace) printf("Leave %s\n", __FUNCTION__)
#define PrintAssert(e) if ((e)) fprintf(stderr, "PrintAssert:%s:%d %s\n",__FUNCTION__,__LINE__, Tfa98xx_GetErrorString(e))
typedef int Tfa9890_handle_t;

//extern Tfa9890_handle_t handle;
//extern regdef_t regdefs[];      // defined in tfa98xxDiagnostics.c
//extern unsigned char  tfa98xxI2cSlave; // global for i2c access
#ifdef __cplusplus
extern "C" {
#endif
//void LenovoTfa98xxAdjustVolume(int volume_value);
//void LenovoTfa98xxAmpModeChange(int mode);
void LenovoTfa98xxSpeakerOn(void);
void LenovoTfa98xxSpeakerOff(void);
void LenovoTfa98xx_setSamplerate(int sRate);
int LenovoTfa98xx_deinit(void);
//void LenovoTfa98xxBypassOn(void);
//void LenovoTfa98xxBypassOff(void);
//int LenovoTfa98xxInit2(int sRate);
//char LenovoTfa98xxCheckLeak(void);
#ifdef __cplusplus
}
#endif

#endif
