#include <cust_vibrator.h>
#include <linux/types.h>

static struct vibrator_hw cust_vibrator_hw = {
//lenovo-sw xuwen1 change time 20140405
//lenovo-sw heww3 20140606 modify for haptic feedback begin
	.vib_timer = 0,
  #ifdef CUST_VIBR_LIMIT
	.vib_limit = 0,
//lenovo-sw heww3 20140606 modify end
  #endif
  #ifdef CUST_VIBR_VOL
/*lenovo-sw zhouyj5 change vibrator vol from 3.0v to 2.8V 20140508   modify begin */
	.vib_vol = 0x4,//2.8V for vibr
/*lenovo-sw zhouyj5 change vibrator vol from 3.0v to 2.8V 20140508   modify end */
  #endif
};

struct vibrator_hw *get_cust_vibrator_hw(void)
{
    return &cust_vibrator_hw;
}

