/*
* Creat by lenovo jixu@lenovo.com
* 2012/12/08
*/
#include <Tfa98xx.h>
#include <Tfa98xx_Registers.h>
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sys/stat.h>
#include <NXP_I2C.h>
#include <fcntl.h>

// need PIN access
#include <inttypes.h>
#include <lxScribo.h>
#include <utils/threads.h>
#include <lenovo_tfa98xx_interface.h>

/**********************************/
int tfa98xxDiag_trace = 1;
Tfa98xx_handle_t handle={0};
static int LenovoTfa98xxInit(int sRate);
static void setEQ(Tfa98xx_handle_t handle, const char* fileName);
static void setPreset(Tfa98xx_handle_t handle, const char* fileName);
static void muteAmplifier(Tfa98xx_handle_t handle);

//static pthread_mutex_t nxp_mutex = PTHREAD_MUTEX_INITIALIZER;

static int tfaHardwarePoweredDown = 0; // default is self detect
static int tfaAMPMode = 0; // 1:superLoud, 2: Loud, 3: HQ
static int tfaSpeechMode = 0; // 1: speech mode
unsigned char  tfa98xxI2cSlave = TFA_I2CSLAVEBASE; // global for i2c access
char* patchFile = NULL;
/*lenovo-sw fuxm1 sync with ray */
static pthread_mutex_t g_tfaMutex;
static Tfa98xx_handle_t g_handle = -1;
static Tfa98xx_handle_t handles[3];
static int g_EQMode = 0;
static int g_SpeakerOn = 0;
static int g_sRate = 44100;
static int g_CalibrationStatus = 0;
static int g_EQSwitch = 0;

typedef enum Tfa98xx_Supported_Sample_Rate {
    Tfa98xx_Supported_08000 =  8000,
    Tfa98xx_Supported_16000 = 16000,
    Tfa98xx_Supported_44100 = 44100,
    Tfa98xx_Supported_48000 = 48000
}Tfa98xx_Supported_Sample_Rate_t;

regdef_t regdefs[] = {
        { 0x00, 0x081d, 0xfeff, "statusreg"}, //ignore MTP busy bit
        { 0x01, 0x0, 0x0, "batteryvoltage"},
        { 0x02, 0x0, 0x0, "temperature"},
        { 0x03, 0x0012, 0xffff, "revisionnumber"},
        { 0x04, 0x888b, 0xffff, "i2sreg"},
        { 0x05, 0x13aa, 0xffff, "bat_prot"},
        { 0x06, 0x001f, 0xffff, "audio_ctr"},
        { 0x07, 0x0fe6, 0xffff, "dcdcboost"},
        { 0x08, 0x0800, 0x3fff, "spkr_calibration"}, //NOTE: this is a software fix to 0xcoo
        { 0x09, 0x041d, 0xffff, "sys_ctrl"},
        { 0x0a, 0x3ec3, 0x7fff, "i2s_sel_reg"},
        { 0x40, 0x0, 0x00ff, "hide_unhide_key"},
        { 0x41, 0x0, 0x0, "pwm_control"},
        { 0x46, 0x0, 0x0, "currentsense1"},
        { 0x47, 0x0, 0x0, "currentsense2"},
        { 0x48, 0x0, 0x0, "currentsense3"},
        { 0x49, 0x0, 0x0, "currentsense4"},
        { 0x4c, 0x0, 0xffff, "abisttest"},
        { 0x62, 0x0, 0, "mtp_copy"},
        { 0x70, 0x0, 0xffff, "cf_controls"},
        { 0x71, 0x0, 0, "cf_mad"},
        { 0x72, 0x0, 0, "cf_mem"},
        { 0x73, 0x00ff, 0xffff, "cf_status"},
        { 0x80, 0x0, 0, "mtp"},
        { 0x83, 0x0, 0, "mtp_re0"},
        { 0xff, 0,0, NULL}
};

//int property_set(const char *key, const char *value);
//int property_get(const char *key, char *value, const char *default_value);

/**********************************/

static void resetMtpEx(Tfa98xx_handle_t handle)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    unsigned short mtp = 0;
    unsigned short status = 0;
    int tries = 0;

    /* reset MTPEX bit because calibration happened with wrong tCoefA */
    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
    assert(err == Tfa98xx_Error_Ok);
    /* all settings loaded, signal the DSP to start calibration, only needed once after cold boot */

    /* reset MTPEX bit if needed */
    if ( (mtp & TFA98XX_MTP_MTPOTC) && (mtp & TFA98XX_MTP_MTPEX))
    {
        err = Tfa98xx_WriteRegister16(handle, 0x0B, 0x5A); /* unlock key2 */
        assert(err == Tfa98xx_Error_Ok);

        err = Tfa98xx_WriteRegister16(handle, TFA98XX_MTP, 1); /* MTPOTC=1, MTPEX=0 */
        assert(err == Tfa98xx_Error_Ok);
        err = Tfa98xx_WriteRegister16(handle, 0x62, 1<<11); /* CIMTP=1 */
        assert(err == Tfa98xx_Error_Ok);
    }

    do
    {
        err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
        if((status & TFA98XX_STATUSREG_MTPB_MSK) == TFA98XX_STATUSREG_MTPB_MSK) {
            tries++;
            Sleep(10);
        } else {
            break;
        }
    } while (tries < TFA98XX_TRY_TIMES);
    if ( (status & TFA98XX_STATUSREG_MTPB_MSK) != 0) {
        ALOGE("Waiting for TFA98XX_STATUSREG_MTPB timeouts!");
    }
}

static void waitCalibration(Tfa98xx_handle_t handle, int *calibrateDone)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    int tries = 0;
    unsigned short mtp = 0;
#define WAIT_TRIES 1000

    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
    if(err != Tfa98xx_Error_Ok) {
       ALOGE("%s;%u", __func__, __LINE__);
    }

    /* in case of calibrate once wait for MTPEX */
    if ( mtp & TFA98XX_MTP_MTPOTC) {
        while (tries < WAIT_TRIES)
        {   // TODO optimise with wait estimation
            err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
            *calibrateDone = ( mtp & TFA98XX_MTP_MTPEX);    /* check MTP bit1 (MTPEX) */
            if(*calibrateDone != 0) {
                break;
            }
            usleep(TFA98XX_CALIBRATION_WAITING_TIME);
            tries++;
        }
		ALOGD("waiting for TFA98XX_MTP, tries: %d", tries);
    } else /* poll xmem for calibrate always */
    {
        while (tries < WAIT_TRIES)
        {   // TODO optimise with wait estimation
            err = Tfa98xx_DspReadMem(handle, 231, 1, calibrateDone);
            if(*calibrateDone != 0) {
                break;
            }
            usleep(TFA98XX_CALIBRATION_WAITING_TIME);
            tries++;
        }
        if(tries==WAIT_TRIES)
            ALOGE("calibrateDone 231 timedout\n");
    }

}

static int EQset_Impl(int mode)
{
    ALOGI("%s mode: %d -> %d+",__func__, g_EQMode, mode);
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    Tfa98xx_handle_t handle = g_handle;

	if (handle != -1) {
	    switch(mode){
	        case 0:{//normal
	            setPreset(handle,LOCATION_FILES LENOVO_MUSIC_PRESET);
	            setEQ(handle,LOCATION_FILES LENOVO_MUSIC_EQ);
	            ALOGI("[%s] set normal preset and eq.", __func__);
	            break;
	        }
	    //TBD: TODO
	        default:
	            ALOGI("[%s] mode error!", __func__);
	            break;
	    }

	    usleep(1);
	}
EXIT:
    ALOGI("%s -",__func__);
    return 1;
}

/* load a set of EQ settings from a file, as generated by the GUI, can be done at runtime */
static void setEQ(Tfa98xx_handle_t handle, const char* fileName)
{
    int ret = 0;
    FILE* f = NULL;
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    int ind = 0; /* biquad index */
    float b0, b1, b2, a1, a2; /* the coefficients */
    int line = 1;
    char buffer[256];

    ALOGD("using EQ %s\n", fileName);

    f=fopen(fileName, "rb");
    if (NULL == f) {
        ALOGE("Not exist %s\n", fileName);
        return;
    }

    while (!feof(f))
    {
        if (NULL == fgets(buffer, sizeof(buffer)-1, f) )
        {
            break;
        }
        ret = sscanf(buffer, "%d %f %f %f %f %f", &ind, &b0, &b1, &b2, &a1, &a2);
        if (ret == 6)
        {
            if ((b0 != 1) || (b1 != 0) || (b2 != 0) || (a1 != 0) || (a2 != 0)) {
                err = Tfa98xx_DspBiquad_SetCoeff(handle, ind, b0, b1, b2, a1, a2);
                if(err != Tfa98xx_Error_Ok) {
                    ALOGE("Tfa98xx_DspBiquad_SetCoeff error");
                    break;
                }
                ALOGD("Loaded biquad %d\n", ind);
            } else {
                 err = Tfa98xx_DspBiquad_Disable(handle, ind);
                 if(err != Tfa98xx_Error_Ok) {
                     ALOGE("Tfa98xx_DspBiquad_Disable error");
                     break;
                 }
                 ALOGD("Disabled biquad %d\n", ind);
            }
        }
        else {
            ALOGD("error parsing file, line %d\n", line);
            //break;
        }
        line++;
    }
    fclose(f);
}


/* load a preset from a file, as generated by the GUI, can be done at runtime */
static void setPreset(Tfa98xx_handle_t handle, const char* fileName)
{
    int ret = 0;
    int presetSize = 0;
    unsigned char* buffer = NULL;
    FILE* f = NULL;
    struct stat st;
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;

    ALOGD("using preset %s\n", fileName);

    f=fopen(fileName, "rb");
    if (NULL == f) {
        ALOGE("Not exist %s\n", fileName);
        return;
    }
    ret = fstat(_fileno(f), &st);
    if(ret != 0) {
        ALOGE("fstat for '%s' error(%d)", fileName, ret);
        goto EXIT;
    }
    presetSize = st.st_size;
    if(presetSize != TFA98XX_PRESET_LENGTH) {
        ALOGE("presetSize(%d) != TFA98XX_PRESET_LENGTH", presetSize);
        goto EXIT;
    }
    buffer = (unsigned char*)malloc(presetSize);
    if(buffer == NULL) {
        ALOGE("malloc failed!");
        goto EXIT;
    }
    ret = fread(buffer, 1, presetSize, f);
    if(ret != presetSize) {
        ALOGE("fread for '%s' error(%d)", fileName, ret);
        goto EXIT;
    }
    err = Tfa98xx_DspWritePreset(handle, TFA98XX_PRESET_LENGTH, buffer);
    if(err != Tfa98xx_Error_Ok) {
        ALOGE("Tfa98xx_DspWritePreset error");
    }
EXIT:
    if (f) {
        fclose(f);
    }
    if (buffer) {
        free(buffer);
    }
}


static void setConfig(Tfa98xx_handle_t handle, const char* fileName)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    Tfa98xx_Config_t config;
    int ret = 0;
    FILE* f = NULL;

    ALOGD("using config %s\n", fileName);

    f=fopen(fileName, "rb");
    if (NULL == f) {
        ALOGE("%s:%u:Not exist %s\n", __func__, __LINE__, fileName);
        return;
    }
    ret = fread(config, 1, sizeof(Tfa98xx_Config_t), f);
    if(ret != sizeof(Tfa98xx_Config_t)) {
         ALOGE("fread for '%s' error(%d)", fileName, ret);
         goto EXIT;
    }
    err = Tfa98xx_DspWriteConfig(handle, sizeof(Tfa98xx_Config_t), config);
    if(err != Tfa98xx_Error_Ok) {
         ALOGE("Tfa98xx_DspWriteConfig is error");
    }
EXIT:
    fclose(f);
}

/*lenovo-sw fuxm1 add for check status*/
static void statusCheck(Tfa98xx_handle_t handle)
{
    Tfa98xx_Error_t err;
    unsigned short status;

   /* Check status from register 0*/
    err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
   if (status & TFA98XX_STATUSREG_WDS_MSK)
   {
      printf("DSP watchDog triggerd");
      return;
   }
}

static void setPatch(const char* fileName)
{
  patchFile = fileName;
}
/*lenovo-sw fuxm1 end*/

static void setOtc(Tfa98xx_handle_t handle, int otcOn)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    unsigned short mtp = 0;
    unsigned short status = 0;
    int mtpChanged = 0;
    int tries = 0;

    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
    assert(err == Tfa98xx_Error_Ok);

    assert((otcOn == 0) || (otcOn == 1) );

    /* set reset MTPEX bit if needed */
    if ( (mtp & TFA98XX_MTP_MTPOTC) != otcOn)
    {
        /* need to change the OTC bit, set MTPEX=0 in any case */
        err = Tfa98xx_WriteRegister16(handle, 0x0B, 0x5A); /* unlock key2 */
        assert(err == Tfa98xx_Error_Ok);

        err = Tfa98xx_WriteRegister16(handle, TFA98XX_MTP, (unsigned short)otcOn); /* MTPOTC=otcOn, MTPEX=0 */
        assert(err == Tfa98xx_Error_Ok);
        err = Tfa98xx_WriteRegister16(handle, 0x62, 1<<11); /* CIMTP=1 */
        assert(err == Tfa98xx_Error_Ok);

        mtpChanged =1;

    }
    //Sleep(13*16); /* need to wait until all parameters are copied into MTP */
    do
    {
        err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
        if((status & TFA98XX_STATUSREG_MTPB_MSK) == TFA98XX_STATUSREG_MTPB_MSK) {
            tries++;
            Sleep(10);
        } else {
            break;
        }
    } while (tries < TFA98XX_TRY_TIMES);
    if( (status & TFA98XX_STATUSREG_MTPB_MSK) != 0) {
        ALOGE("status: 0x%x, tries: %d", status, tries);
    }
}

static int checkMTPEX(Tfa98xx_handle_t handle)
{
    unsigned short mtp;
    Tfa98xx_Error_t err;
    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
    assert(err == Tfa98xx_Error_Ok);

    if ( mtp & (1<<1))  /* check MTP bit1 (MTPEX) */
        return 1;                   /* MTPEX is 1, calibration is done */
    else
        return 0;                   /* MTPEX is 0, calibration is not done yet */
}

static void loadSpeakerFile(const char* fileName, Tfa98xx_SpeakerParameters_t speakerBytes)
{
    int ret = 0;
    FILE* f = NULL;

    ALOGD("using speaker %s\n", fileName);

    f = fopen(fileName, "rb");
    if (NULL == f) {
        ALOGE("%s: %u: Not exist %s\n", __func__, __LINE__, fileName);
        return;
    }

    ret = fread(speakerBytes, 1, sizeof(Tfa98xx_SpeakerParameters_t), f);
    if (ret != sizeof(Tfa98xx_SpeakerParameters_t)) {
        ALOGE("fread for '%s' error(%d)", fileName, ret);
    }
    fclose(f);
}

static void load_all_settings(Tfa98xx_handle_t handle, Tfa98xx_SpeakerParameters_t speakerBytes, const char* configFile, const char* presetFile, const char* eqFile)
{
    Tfa98xx_Error_t err;

    /* load fullmodel */
    err = Tfa98xx_DspWriteSpeakerParameters(handle, sizeof(Tfa98xx_SpeakerParameters_t), speakerBytes);
    if (err != Tfa98xx_Error_Ok) {
        ALOGE("Tfa98xx_DspWriteSpeakerParameters failed(%d)", err);
    }

    /* load the settings */
    setConfig(handle, configFile);
    /* load a preset */
    setPreset(handle, presetFile);
    /* load an EQ file */
    setEQ(handle, eqFile);
}

static float tCoefFromSpeaker(Tfa98xx_SpeakerParameters_t speakerBytes)
{
    int iCoef;

    // tCoef(A) is the last parameter of the speaker
    iCoef = (speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-3]<<16) + (speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-2]<<8) + speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-1];

     return (float)iCoef/(1<<23);
}

static void tCoefToSpeaker(Tfa98xx_SpeakerParameters_t speakerBytes, float tCoef)
{
    int iCoef;

    iCoef =(int)(tCoef*(1<<23));

    speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-3] = (iCoef>>16)&0xFF;
    speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-2] = (iCoef>>8)&0xFF;
    speakerBytes[TFA98XX_SPEAKERPARAMETER_LENGTH-1] = (iCoef)&0xFF;
}

Tfa98xx_Error_t	calculateSpeakertCoefA(
										Tfa98xx_handle_t handle,
										Tfa98xx_SpeakerParameters_t loadedSpeaker)
{
	Tfa98xx_Error_t err;
	float re25, tCoefA, tCoef;
	int Tcal; /* temperature at which the calibration happened */
	int T0;
	unsigned short status, status2;

	err = Tfa98xx_DspGetCalibrationImpedance(handle, &re25);
 	assert(err == Tfa98xx_Error_Ok);
	assert(fabs(re25) < 0.1); /* no calibration done yet */

	tCoef = tCoefFromSpeaker(loadedSpeaker);
	assert (tCoef < 0.005f); /* tCoef, not yet tCoefA */

      printf("before cal  re25 %2.2f ohm tCoef %1.5f\n", re25, tCoef);

	/* use dummy tCoefA, also eases the calculations, because tCoefB=re25 */
	tCoefToSpeaker(loadedSpeaker, 0.0f); 
	load_all_settings(handle, loadedSpeaker, LOCATION_FILES LENOVO_CONFIG_FILENAME, LOCATION_FILES LENOVO_MUSIC_PRESET, LOCATION_FILES LENOVO_MUSIC_EQ);

	/* start calibration and wait for result */
    err = Tfa98xx_SetConfigured(handle);
	assert(err == Tfa98xx_Error_Ok);

	waitCalibration(handle, &re25);

	err = Tfa98xx_DspReadMem(handle, 232, 1, &Tcal);
	assert(err == Tfa98xx_Error_Ok);
	printf("Resistance of speaker is %2.2f ohm @ %d degrees\n", re25, Tcal);

	/* calculate the tCoefA */
	T0 = 25; /* definition of temperature for Re0 */
	tCoefA = tCoef * re25 / (tCoef * (Tcal - T0)+1); /* TODO: need Rapp influence */
	printf("Calculated tCoefA %1.5f\n", tCoefA);

	/* update the speaker model */
	tCoefToSpeaker(loadedSpeaker, tCoefA);

	/* !!! the host needs to save this loadedSpeaker as it is needed after the next cold boot !!! */

	return err;
}
static void muteAmplifier(Tfa98xx_handle_t handle)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    unsigned short status = 0;
    int tries = 0;

    /* signal the TFA98xx to mute plop free and turn off the amplifier */
    err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Amplifier);
    assert(err == Tfa98xx_Error_Ok);

    /* now wait for the amplifier to turn off */
#if 0
    err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
    assert(err == Tfa98xx_Error_Ok);
    while ( (status & TFA98XX_STATUSREG_SWS_MSK) == TFA98XX_STATUSREG_SWS_MSK)
    {
        err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
        assert(err == Tfa98xx_Error_Ok);
    }
#else
    do {
        err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
        if (err != Tfa98xx_Error_Ok) {
            ALOGE("FUNC: %s, LINE: %s err = 0x%04x", __func__, __LINE__, err);
            break;
        }
        if ( (status & TFA98XX_STATUSREG_SWS_MSK) == TFA98XX_STATUSREG_SWS_MSK) {
            tries++;
            usleep(TFA98XX_MUTE_AMP_WAITING_TIME);
        } else {
            break;
        }
    } while (tries < TFA98XX_TRY_TIMES);
#endif
    ALOGD("%s: %u:err = 0x%08x status = 0x%04x tries = %d\n", __func__, __LINE__, err, status, tries);
}

/* load a DSP ROM code patch from file */
static void dspPatch(Tfa98xx_handle_t handle, const char* fileName)
{
	int ret;
	int fileSize;
	unsigned char* buffer;
	FILE* f;
	struct stat st;
	Tfa98xx_Error_t err;

	f=fopen(fileName, "rb");
	assert(f!=NULL);
	ret = fstat(_fileno(f), &st);
	assert(ret == 0);
	fileSize = st.st_size;
	buffer = malloc(fileSize);
	assert(buffer != NULL);
	ret = fread(buffer, 1, fileSize, f);
	assert(ret == fileSize);
	err = Tfa98xx_DspPatch(handle, fileSize, buffer);
	//printf("zwl, in dspPatch, Tfa98xx_DspPatch, fileName:%s, error=%d\n", fileName, err);
	assert(err == Tfa98xx_Error_Ok);
	fclose(f);
	free(buffer);
}

/*
 * write all stored parameters to the DSP
 */
static void coldStartup(Tfa98xx_handle_t handle,const int rate, const char* fileName)
{
      Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
      unsigned short status = -1;
	int tries = 0;
	int ready = 0;

	/* load the optimal TFA98xx in HW settings */
   err = Tfa98xx_Init(handle);
   if(err != Tfa98xx_Error_Ok) {
       ALOGE("Tfa98xx_Init error(%d)", err);
   }

	/* Set sample rate to example 44100*/
   /* Set sample rate to example*/
   err = Tfa98xx_SetSampleRate(handle, rate);
   if(err != Tfa98xx_Error_Ok) {
       ALOGE("Tfa98xx_SetSampleRate error(%d)", err);
   }

   /* Power On the device by setting bit 0 to 0 of register 9*/
   err = Tfa98xx_Powerdown(handle, 0);
   if(err != Tfa98xx_Error_Ok) {
       ALOGE("Tfa98xx_Powerdown to 0 error(%d)", err);
   }

   ALOGD("Waiting for IC to start up\n");

       status = -1;
	   
/* Check the PLL is powered up from status register 0*/
#if 0
   err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
   assert(err == Tfa98xx_Error_Ok);
   while ( (status & TFA98XX_STATUSREG_AREFS_MSK) == 0)
   {
      /* not ok yet */
      err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
      assert(err == Tfa98xx_Error_Ok);
   }
#else
   while (tries < TFA98XX_TRY_TIMES) {
      /* not ok yet */
      err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
      if((status & TFA98XX_STATUSREG_AREFS_MSK) == 0) {
          tries++;
          usleep(TFA98XX_COLD_STARTUP_WAITING_TIME);
      } else {
          break;
      }
   }
#endif
     printf("status: 0x%04x, tries: %d", status, tries);

    /*  powered on
     *    - now it is allowed to access DSP specifics
     *    - stall DSP by setting reset
     * */
   err = Tfa98xx_DspReset(handle, 1);
    if(err != Tfa98xx_Error_Ok) {
        printf("Tfa98xx_DspReset to 1 error(%d)", err);
    }

    /*  wait until the DSP subsystem hardware is ready
     *    note that the DSP CPU is not running yet (RST=1)
     * */
     tries = 0;
     while (tries < TFA98XX_TRY_TIMES)
     {
          /* are we ready? */
          err = Tfa98xx_DspSystemStable(handle, &ready);
          if(ready == 0) {
              tries++;
			  usleep(TFA98XX_COLD_STARTUP_WAITING_TIME);
          } else {
              break;
          }
     }
     printf("ready: 0x%04x, tries: %d, err: %d", ready, tries, err);

     /* Load cold-boot patch for the first time to force cold start-up.
      *  use the patchload only to write the internal register
      * */
     dspPatch(handle, fileName);

     err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
     if(err != Tfa98xx_Error_Ok) {
         printf("Tfa98xx_ReadRegister16 TFA98XX_STATUSREG error(%d)", err);
     }

     if(!(status & TFA98XX_STATUSREG_ACS_MSK)) {/* ensure cold booted */
         printf("not cold booted yet");
     }

	   /* cold boot, need to load all parameters and patches */
	   if ( patchFile ) {
	       /* patch the ROM code */
	       dspPatch(handle, patchFile);
	   }
	   else {
	       printf("No patchfile.\n");
	       /* in this case start the DSP */
	       err = Tfa98xx_DspReset(handle, 0);
	       if(err != Tfa98xx_Error_Ok) {
	           printf("Tfa98xx_DspReset to 0 error(%d)", err);
	       }
	   }

}

Tfa98xx_Error_t ReColdStartup(Tfa98xx_handle_t handle, int sRate, int mode)
{
    ALOGI("%s +",__func__);
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    Tfa98xx_SpeakerParameters_t loadedSpeaker;

    float re25 = 0.0;
    int calibrateDone = 0;

    /* use the generic slave address for optimizations */
    /* calibrate behand the tfa9890_init,
           we execute tfa9890_init in the AudioMTKHardware init*/
    if (handle != -1) {
		goto EXIT;
    }

    /* cold boot, need to load all parameters and patches */
    coldStartup(handle, sRate, LOCATION_FILES COlDBOOT_PATCH_FILENAME);

    /*Set to calibration once*/
    /* Only needed for really first time calibration */

    //resetMtpEx(handle);
    loadSpeakerFile(LOCATION_FILES LENOVO_SPEAKER_FILENAME, loadedSpeaker);

    /* Check if MTPEX bit is set for calibration once mode */
    if(checkMTPEX(handle) == 0)
    {
        ALOGI("DSP not yet calibrated. Calibration will start.\n");

        /* ensure no audio during special calibration */
        err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Digital);
        assert(err == Tfa98xx_Error_Ok);
    }
    else
    {
        ALOGI("DSP already calibrated. Calibration skipped and previous calibration results loaded from MTP.\n");
    }


    /* Load all settings (for TFA9887: this is the 2nd time. Now speaker model contains tCoefA. */
	switch(mode){
        case 0:{//normal
			load_all_settings(handle, loadedSpeaker, LOCATION_FILES LENOVO_CONFIG_FILENAME,
				LOCATION_FILES LENOVO_SPEECH_HQ_PRSET, LOCATION_FILES LENOVO_SPEECH_HQ_EQ);
            ALOGI("[%s] set normal preset and eq.", __func__);
            break;
        }
    //TBD: TODO
        default:
            ALOGI("[%s] mode error!", __func__);
            break;
    }

    usleep(1);

    /* do calibration  */
    err = Tfa98xx_SetConfigured(handle);
    assert(err == Tfa98xx_Error_Ok);

    /* Wait until the calibration is done.
    * The MTPEX bit would be set and remain as 1 if MTPOTC is set to 1 */
    waitCalibration(handle, &calibrateDone);
	if (calibrateDone)
    {
        Tfa98xx_DspGetCalibrationImpedance(handle,&re25);
        printf("Calibration value is %2.2f ohm\n", re25);
        /*Checking the current status for DSP status and DCPVP */
        statusCheck(handle);
        err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Digital);
        assert(err == Tfa98xx_Error_Ok);
    }
    else
    {
        re25 = 0;
        printf("Calibration failed\n");
    }

    if((re25 < TFA98XX_NOMINAL_IMPEDANCE_MIN)
        || (re25 > TFA98XX_NOMINAL_IMPEDANCE_MAX))    {
        printf("Calibration Value error, reset MtpEx and, do not open device");
		g_CalibrationStatus = 0;
        resetMtpEx(handle);
		muteAmplifier(handle);
	    err = Tfa98xx_Powerdown(handle, 1);
		err = Tfa98xx_Error_Other;
    } else {
    	err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Off);
	    if(err != Tfa98xx_Error_Ok) {
	       printf("Tfa98xx_SetMute to Tfa98xx_Mute_Off error(%d)", err);
	    }
    }
EXIT:
    ALOGI("%s -",__func__);
    return err;
}

void LenovoTfa98xxSpeakerOn(void)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    Tfa98xx_handle_t handle = g_handle;
    int mtp = 0;
    int status = 0;
    int tries = 0;
    int ready = 0;
    int rc = 0;
    int sRate = 0;
    int temp_dcmcc=0;

	printf("lenovo-sw fuxm1 speak on start !!!!!");

    if (-1 == handle) {
	    rc = LenovoTfa98xxInit(g_sRate);
		if (0 != rc) {
			ALOGE("%s:%u init error = %d",__func__, __LINE__,rc);
			return;
		}
		handle = g_handle;
	    pthread_mutex_lock(&g_tfaMutex);

	    ALOGI("%s after init g_SpeakerOn = %d",__func__, g_SpeakerOn);
	    g_SpeakerOn = 1;

	    // Sleep 15ms to wait for DSP stabled
	    do {
	        err = Tfa98xx_DspSystemStable(handle, &ready);
	        assert(err == Tfa98xx_Error_Ok);
	        tries++;
	    } while ((0 == ready) && (tries < 100));
	    ALOGI("%s : %u : err = 0x%08x tries = %d", __func__, __LINE__, err, tries);

	    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
	    err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
	    printf("%s: %u:err = 0x%08x status val:0x%04x mtp val:0x%04x\n",
	        __func__, __LINE__, err, status, mtp);

	    if ((status & TFA98XX_STATUSREG_ACS) == TFA98XX_STATUSREG_ACS)    {
	        printf("%s: %u: ACS was trigged\n", __func__, __LINE__);
	        err = ReColdStartup(handle, g_sRate, g_EQMode);
  	    } else {
	    	err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Off);
		    if(err != Tfa98xx_Error_Ok) {
		        printf("Tfa98xx_SetMute to Tfa98xx_Mute_Off error(%d)", err);
		    }
	    }

EXIT_INIT:
	    g_EQSwitch = 0;
	    pthread_mutex_unlock(&g_tfaMutex);
	} else {
	    pthread_mutex_lock(&g_tfaMutex);
        if (g_CalibrationStatus) {
		    if(g_SpeakerOn)
		    {
		        ALOGI("%s speaker already open return",__func__);
		        goto EXIT_NORMAL;
		    }
		    g_SpeakerOn = 1;

			err = Tfa98xx_GetSampleRate( handle, &sRate );
			ALOGI("%s sRate = %d",__func__, sRate);
			if (sRate != 0 && sRate != g_sRate) {
				err = Tfa98xx_SetSampleRate(handle, g_sRate);
				ALOGI("%s Tfa98xx_SetSampleRate:%d",__func__, g_sRate);
			}
/*lenovo-sw fuxm1 add for hw ask for limit current to 2.4A for FPC not support 3.8A*/
	            err = Tfa98xx_ReadRegister16(handle, TFA98XX_DCDCBOOST, &temp_dcmcc);
                   if (err != Tfa98xx_Error_Ok) {
		            printf("chris read TFA98XX_DCDCBOOST(0x7) register error(%d)\n", err);
		      } else {
                         printf("chris read TFA98XX_DCDCBOOST(0x7) = %0x\n",temp_dcmcc);
		      	}

                   /*bit5:3 is DCMCC, and 100 means 2.4 A*/
                   temp_dcmcc = (temp_dcmcc & 0xffc0) | 0x24;
		      err = Tfa98xx_WriteRegister16(handle, TFA98XX_DCDCBOOST, temp_dcmcc);
			if (err != Tfa98xx_Error_Ok) {
				printf("chris write TFA98XX_DCDCBOOST(0x7) register error(%d)\n", err);
			} else {
			      err = Tfa98xx_ReadRegister16(handle, TFA98XX_DCDCBOOST, &temp_dcmcc);
                         printf("chris read  out TFA98XX_DCDCBOOST(0x7) = %0x\n",temp_dcmcc);			       
			}
/*lenovo-sw fuxm1 add end */
			
			err = Tfa98xx_Powerdown(handle, 0);

		    if(err != Tfa98xx_Error_Ok) {
		        printf("Tfa98xx_Powerdown to 0 error(%d)", err);
		    }
		    // Sleep 15ms to wait for DSP stabled
#if 0
		    usleep(TFA98XX_DSP_STABLE_TIME);
#else
		    do {
		        err = Tfa98xx_DspSystemStable(handle, &ready);
		        assert(err == Tfa98xx_Error_Ok);
		        tries++;
		    } while ((0 == ready) && (tries < 100));
		    printf("%s : %u : err = 0x%08x tries = %d", __func__, __LINE__, err, tries);

		    err = Tfa98xx_ReadRegister16(handle, TFA98XX_MTP, &mtp);
		    err = Tfa98xx_ReadRegister16(handle, TFA98XX_STATUSREG, &status);
		    printf("%s: %u:err = 0x%08x status val:0x%04x mtp val:0x%04x\n",
		        __func__, __LINE__, err, status, mtp);

		    if ((status & TFA98XX_STATUSREG_ACS) == TFA98XX_STATUSREG_ACS)    {
		        printf("%s: %u: ACS was trigged\n", __func__, __LINE__);
		        ReColdStartup(handle, g_sRate, g_EQMode);
				g_EQSwitch = 0;
		    }
#endif
            if(1 == g_EQSwitch) {
				EQset_Impl(g_EQMode);
				g_EQSwitch = 0;
			}

			err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Off);
			assert(err == Tfa98xx_Error_Ok);
	    }else {
			printf(" Calibration status abnormal", __func__, __LINE__);
		}
EXIT_NORMAL:
	    pthread_mutex_unlock(&g_tfaMutex);
    }

	printf("lenovo-sw fuxm1 speak on done !!!!!!!!!!!!!!!!!!!!!");
}

void LenovoTfa98xxSpeakerOff(void)
{
    //printf("+");
	Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
      Tfa98xx_handle_t handle = g_handle;
	if (handle != -1) {
	    pthread_mutex_lock(&g_tfaMutex);

	    if(g_SpeakerOn && g_CalibrationStatus)
	    {
		    muteAmplifier(handle);

			g_SpeakerOn = 0;

		    err = Tfa98xx_Powerdown(handle, 1);

		    if(err != Tfa98xx_Error_Ok) {
		        printf("Tfa98xx_Powerdown to 1 error(%d)", err);
		    }
	    } else {
	    	ALOGI("%s speaker already off return", __func__);
	    }
EXIT:
	    pthread_mutex_unlock(&g_tfaMutex);
	}
    //printf("-");
}

static int LenovoTfa98xxInit(int sRate)
{
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;
    Tfa98xx_handle_t handle;
    Tfa98xx_SpeakerParameters_t loadedSpeaker;
    Tfa98xx_StateInfo_t stateInfo;
    unsigned short status = 0;
    float re25 = 0.0, tCoefA = 0.0;
    int calibrateDone = 0;
    int rc = 1;


    printf("lenovo-sw fuxm1  init start!!!!");
    ALOGI("%s +",__func__);

    if(g_handle != -1)
    {
        ALOGI("%s already init,skip it",__func__);
        rc = 1;
        goto EXIT;
    }

    if (!((Tfa98xx_Supported_08000 == sRate)
        ||(Tfa98xx_Supported_16000 == sRate)
        ||(Tfa98xx_Supported_44100 == sRate)
        ||(Tfa98xx_Supported_48000 == sRate))) {
        ALOGD("%s Samplerate = %d is not support",__func__, sRate);
        rc = -1;
        goto EXIT;
    }

    /* create handle */
    err = Tfa98xx_Open(TFA9890_SLAVE_ADDRESS, &handle);
    if(err != Tfa98xx_Error_Ok) {
        ALOGE("[%s] Tfa98xx_Open failed! err = %d, TFA9890_SLAVE_ADDRESS = %#x", __func__, err,TFA9890_SLAVE_ADDRESS);
        rc = -1;
        goto EXIT;
    }

	g_handle = handle;

    rc = pthread_mutex_init(&g_tfaMutex, NULL);
    if (rc != 0) {
        ALOGE("Failed to initialize pthread tfaMutex");
        goto EXIT;
    }
	pthread_mutex_lock(&g_tfaMutex);
	
   printf("lenovo-sw fuxm1 set patch file");
    setPatch(LOCATION_FILES LENOVO_PATCH_FILENAME);

    /* cold boot, need to load all parameters and patches */
    coldStartup(handle, sRate, LOCATION_FILES COlDBOOT_PATCH_FILENAME);

    g_sRate = sRate;

   printf("lenovo-sw fuxm1 loadSpeakerFile");
    /* load current speaker file to structure */
    loadSpeakerFile(LOCATION_FILES LENOVO_SPEAKER_FILENAME, loadedSpeaker);

    /*Set to calibration once*/
    /* Only needed for really first time calibration */
    setOtc(handle, 1);

    /* Check if MTPEX bit is set for calibration once mode */
    if(checkMTPEX(handle) == 0)
    {
        ALOGD("DSP not yet calibrated. Calibration will start.\n");

        /* ensure no audio during special calibration */
        err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Digital);
        if (err != Tfa98xx_Error_Ok) {
            ALOGE("Tfa98xx_SetMute to Tfa98xx_Mute_Digital failed(%d)", err);
        }
    }
    else
    {
        ALOGD("DSP already calibrated. Calibration skipped and previous calibration results loaded from MTP.\n");
    }

   printf("lenovo-sw fuxm1 load_all_settings");

    /* Load all settings (for TFA9887: this is the 2nd time. Now speaker model contains tCoefA. */
    load_all_settings(handle, loadedSpeaker, LOCATION_FILES LENOVO_CONFIG_FILENAME, LOCATION_FILES LENOVO_MUSIC_PRESET, LOCATION_FILES LENOVO_MUSIC_EQ);

    /* all settings loaded, signal the DSP to start calibration */
    err = Tfa98xx_SetConfigured(handle);
    if (err != Tfa98xx_Error_Ok) {
        ALOGE("Tfa98xx_SetConfigured error");
    }

    waitCalibration(handle, &calibrateDone);
    if (calibrateDone)
    {
        Tfa98xx_DspGetCalibrationImpedance(handle,&re25);
        ALOGD("Calibration value is %2.2f ohm\n", re25);
        /*Checking the current status for DSP status and DCPVP */
        statusCheck(handle);
        err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Digital);
        assert(err == Tfa98xx_Error_Ok);
    }
    else
    {
        re25 = 0;
        ALOGE("Calibration failed\n");
    }

    if((re25 < TFA98XX_NOMINAL_IMPEDANCE_MIN)
        || (re25 > TFA98XX_NOMINAL_IMPEDANCE_MAX))    {
        ALOGD("Calibration Value error, reset MtpEx");
		g_CalibrationStatus = 0;
        resetMtpEx(handle);
	    muteAmplifier(handle);
	    err = Tfa98xx_Powerdown(handle, 1);
    } else {
	    /* check LS model */
	    err = Tfa98xx_DspReadSpeakerParameters(handle, sizeof(Tfa98xx_SpeakerParameters_t), loadedSpeaker);
	    assert(err == Tfa98xx_Error_Ok);
	    tCoefA = tCoefFromSpeaker(loadedSpeaker);
	    ALOGD("current calibration tCoefA: %f", tCoefA);

	    err = Tfa98xx_SetMute(handle, Tfa98xx_Mute_Digital);

	    if(err == Tfa98xx_Error_Ok) {
	        ALOGI("%s init ok",__func__);
	    }
		g_CalibrationStatus = 1;
    }
EXIT:
    ALOGI("%s -",__func__);
	
    pthread_mutex_unlock(&g_tfaMutex);
    printf("lenovo-sw fuxm1 init done!!!!");
    return rc;
}

int LenovoTfa98xx_deinit(void)
{
    Tfa98xx_handle_t handle = g_handle;

    if (handle != -1) {
        Tfa98xx_Error_t err = Tfa98xx_Error_Ok;

        muteAmplifier(handle);

        err = Tfa98xx_Powerdown(handle, 1);
        assert(err == Tfa98xx_Error_Ok);

        err = Tfa98xx_Close(handle);
        assert(err == Tfa98xx_Error_Ok);

        pthread_mutexattr_destroy(&g_tfaMutex);
    }

    g_handle = -1;

	g_CalibrationStatus = 0;
     return 1;
}

//set samplerate at tfa9890 powerdown
void LenovoTfa98xx_setSamplerate(int sRate)
{
    ALOGI("%s samplerate:%d +",__func__, sRate);
    Tfa98xx_Error_t err = Tfa98xx_Error_Ok;

    if ((Tfa98xx_Supported_08000 == sRate)
        ||(Tfa98xx_Supported_16000 == sRate)
      ||(Tfa98xx_Supported_44100 == sRate)
      ||(Tfa98xx_Supported_48000 == sRate)) {
        g_sRate = sRate;
    } else {
        ALOGI("%s Samplerate = %d is not support",__func__, sRate);
    }
    ALOGI("%s -",__func__);
}
