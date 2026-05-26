ifeq ($(strip $(MTK_FORCE_CLUSTER1)), yes)
$(warning warmsg1 in $LOCAL_CFLAGS)
include bionic/libc/arch-arm/cortex-a17/cortex-a17.mk
else
include bionic/libc/arch-arm/cortex-a15/cortex-a15.mk
endif
