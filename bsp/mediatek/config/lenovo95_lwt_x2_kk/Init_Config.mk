#Android forbiden developer use product level variables(PRODUCT_XXX, TARGET_XXX, BOARD_XXX) in Android.mk
#Because AndroidBoard.mk include by build/target/board/Android.mk
#split from AndroidBoard.mk for PRODUCT level variables definition.
#use MTK_ROOT_CONFIG_OUT instead of LOCAL_PATH

TARGET_PROVIDES_INIT_RC := true

PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/mtk-kpd.kl:system/usr/keylayout/mtk-kpd.kl \
                      $(MTK_ROOT_CONFIG_OUT)/init.rc:root/init.rc \
                      $(MTK_ROOT_CONFIG_OUT)/init.usb.rc:root/init.usb.rc \
                      $(MTK_ROOT_CONFIG_OUT)/player.cfg:system/etc/player.cfg \
                      $(MTK_ROOT_CONFIG_OUT)/media_codecs.xml:system/etc/media_codecs.xml \
                      $(MTK_ROOT_CONFIG_OUT)/mtk_omx_core.cfg:system/etc/mtk_omx_core.cfg \
                      $(MTK_ROOT_CONFIG_OUT)/audio_policy.conf:system/etc/audio_policy.conf \
                      $(MTK_ROOT_CONFIG_OUT)/init.modem.rc:root/init.modem.rc \
                      $(MTK_ROOT_CONFIG_OUT)/meta_init.rc:root/meta_init.rc \
                      $(MTK_ROOT_CONFIG_OUT)/meta_init.modem.rc:root/meta_init.modem.rc \
                      $(MTK_ROOT_CONFIG_OUT)/factory_init.rc:root/factory_init.rc \
                      $(MTK_ROOT_CONFIG_OUT)/init.protect.rc:root/init.protect.rc \
                      $(MTK_ROOT_CONFIG_OUT)/ACCDET.kl:system/usr/keylayout/ACCDET.kl \
                      $(MTK_ROOT_CONFIG_OUT)/fstab:root/fstab \
                      $(MTK_ROOT_CONFIG_OUT)/fstab:root/fstab.nand \
                      $(MTK_ROOT_CONFIG_OUT)/fstab:root/fstab.fat.nand \
		      $(MTK_ROOT_CONFIG_OUT)/enableswap.sh:root/enableswap.sh \

#lenovo-sw xuwen1 add for vibr begin
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/mtk-tpd.kl:system/usr/keylayout/mtk-tpd.kl
#lenovo-sw xuwen1 add for vibr end

ifeq ($(MTK_CLEARMOTION_SUPPORT),yes)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/mtk_clear_motion.cfg:system/etc/mtk_clear_motion.cfg
endif
ifeq ($(MTK_KERNEL_POWER_OFF_CHARGING),yes)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/init.charging.rc:root/init.charging.rc 
endif

ifeq ($(MTK_FAT_ON_NAND),yes)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/init.fon.rc:root/init.fon.rc
endif

ifeq ($(strip $(MTK_DOLBY_DAP_SUPPORT)), yes)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/dolby/ds1-default.xml:system/etc/ds1-default.xml
endif

_init_project_rc := $(MTK_ROOT_CONFIG_OUT)/init.project.rc
ifneq ($(wildcard $(_init_project_rc)),)
PRODUCT_COPY_FILES += $(_init_project_rc):root/init.project.rc
endif

_meta_init_project_rc := $(MTK_ROOT_CONFIG_OUT)/meta_init.project.rc
ifneq ($(wildcard $(_meta_init_project_rc)),)
PRODUCT_COPY_FILES += $(_meta_init_project_rc):root/meta_init.project.rc
endif

_factory_init_project_rc := $(MTK_ROOT_CONFIG_OUT)/factory_init.project.rc
ifneq ($(wildcard $(_factory_init_project_rc)),)
PRODUCT_COPY_FILES += $(_factory_init_project_rc):root/factory_init.project.rc
endif

PRODUCT_COPY_FILES += $(strip \
                        $(foreach file,$(wildcard $(MTK_ROOT_CONFIG_OUT)/*.xml), \
                          $(addprefix $(MTK_ROOT_CONFIG_OUT)/$(notdir $(file)):system/etc/permissions/,$(notdir $(file))) \
                         ) \
                       )

ifeq ($(strip $(HAVE_SRSAUDIOEFFECT_FEATURE)),yes)
  PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/srs_processing.cfg:system/data/srs_processing.cfg
endif
#add by jiajh for fuse
ifeq ($(LENOVO_SHARED_SDCARD),yes)
  PRODUCT_COPY_FILES += $(LOCAL_PATH)/init.fuse.rc:root/init.fuse.rc
else
ifeq ($(MTK_SHARED_SDCARD),yes)
ifeq ($(MTK_2SDCARD_SWAP),yes)
  PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/init.ssd_nomuser.rc:root/init.ssd_nomuser.rc
else
  PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/init.ssd.rc:root/init.ssd.rc
endif
else
  PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/init.no_ssd.rc:root/init.no_ssd.rc
endif
endif
#### INSTALL ht120.mtc ##########

_ht120_mtc := $(MTK_ROOT_CONFIG_OUT)/configs/ht120.mtc
ifneq ($(wildcard $(_ht120_mtc)),)
PRODUCT_COPY_FILES += $(_ht120_mtc):system/etc/.tp/.ht120.mtc
endif

##################################

##### INSTALL thermal.conf ##########

_thermal_conf := $(MTK_ROOT_CONFIG_OUT)/configs/thermal.conf
ifneq ($(wildcard $(_thermal_conf)),)
PRODUCT_COPY_FILES += $(_thermal_conf):system/etc/.tp/thermal.conf
endif

##################################

##### INSTALL thermal.off.conf ##########

_thermal_off_conf := $(MTK_ROOT_CONFIG_OUT)/configs/thermal.off.conf
ifneq ($(wildcard $(_thermal_off_conf)),)
PRODUCT_COPY_FILES += $(_thermal_off_conf):system/etc/.tp/thermal.off.conf
endif

##################################

##### INSTALL throttle.sh ##########

_throttle_sh := $(MTK_ROOT_CONFIG_OUT)/configs/throttle.sh
ifneq ($(wildcard $(_throttle_sh)),)
PRODUCT_COPY_FILES += $(_throttle_sh):system/etc/throttle.sh
endif

#####################################################################################################
#lenovo-sw fuxm1, 2014-04-03, add for copy nxp-tfa9890 init files
##################################NXP setting files##################################################
ifeq ($(strip $(NXP_SMARTPA_SUPPORT)),tfa9890)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/coldboot.patch:system/etc/smartpa_params/coldboot.patch
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/TFA9890_N1B12_N1C3_v2.config:system/etc/smartpa_params/TFA9890_N1B12_N1C3_v2.config
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.eq:system/etc/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.eq
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.preset:system/etc/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.preset
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_SPK_0801.speaker:system/etc/smartpa_params/X2_SPK_0801.speaker
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/TFA9890_N1C3_2_1_1.patch:system/etc/smartpa_params/TFA9890_N1C3_2_1_1.patch
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.eq:system/etc/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.eq
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.preset:system/etc/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.preset
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/devkit_Release.parms:system/etc/smartpa_params/devkit_Release.parms
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/climax:system/bin/climax
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/tfa9890:system/bin/tfa9890
endif

ifeq ($(LENOVO_NXP_SMARTPA_SUPPORT),yes)
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/coldboot.patch:system/etc/smartpa_params/coldboot.patch
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/TFA9890_N1B12_N1C3_v2.config:system/etc/smartpa_params/TFA9890_N1B12_N1C3_v2.config
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.eq:system/etc/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.eq
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.preset:system/etc/smartpa_params/X2_0801_OP6_029_0_0_X2_SPK_0801.preset
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/X2_SPK_0801.speaker:system/etc/smartpa_params/X2_SPK_0801.speaker
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/TFA9890_N1C3_2_1_1.patch:system/etc/smartpa_params/TFA9890_N1C3_2_1_1.patch
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.eq:system/etc/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.eq
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.preset:system/etc/smartpa_params/SpeechTest_OP4_0_0_X2_SPK_0801.preset
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/devkit_Release.parms:system/etc/smartpa_params/devkit_Release.parms
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/climax:system/bin/climax
PRODUCT_COPY_FILES += $(MTK_ROOT_CONFIG_OUT)/smartpa_params/tfa9890:system/bin/tfa9890
endif
#######################################################################################################
#lenovo-sw fuxm1, 2014-04-03, add for nxp-tfa9890
#######################################################################################################

#lenovo-sw wangyq13 add for sensorhub auto update firmware
PRODUCT_COPY_FILES += $(LOCAL_PATH)/cywee/firmware_update:system/bin/firmware_update \
	$(LOCAL_PATH)/cywee/Project.hex:system/data/cywee/Project_055.hex

