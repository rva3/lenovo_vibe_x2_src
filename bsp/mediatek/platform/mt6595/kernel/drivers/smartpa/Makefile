#/*lenovo-sw fuxm1 add smart PA TFA9890 i2c driver,2014-04-07*/
ifeq ($(LENOVO_NXP_SMARTPA_SUPPORT),yes)
obj-y += nxp_tfa9890.o
endif

ifeq ($(strip $(NXP_SMARTPA_SUPPORT)),tfa9890)
#obj-y += AudDrv_NXP.o
obj-$(CONFIG_MTK_SOUND) += AudDrv_NXP.o
endif
#/*lenovo-sw fuxm1 add end*/
