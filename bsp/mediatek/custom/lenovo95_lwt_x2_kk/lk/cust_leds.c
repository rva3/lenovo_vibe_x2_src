
#include <cust_leds.h>
#include <platform/mt_pwm.h>

//extern int DISP_SetBacklight(int level);
extern int isAAL;
extern int primary_display_setbacklight(unsigned int level);
extern int disp_bls_set_backlight(unsigned int level);
/* Lenovo-sw yexm1 add 20140402 begin */
#ifndef LENOVO_LCD_BACKLIGHT_CONTROL_BY_LCM
extern int DISP_SetBacklight(int level);
unsigned int Cust_SetBacklight(int level, int div)
{
    DISP_SetBacklight(level);
    return 0;
}
#endif
/* Lenovo-sw yexm1 add 20140402 end */

// Only support 64 levels of backlight (when lcd-backlight = MT65XX_LED_MODE_PWM)
#define BACKLIGHT_LEVEL_PWM_64_FIFO_MODE_SUPPORT 64 
// Support 256 levels of backlight (when lcd-backlight = MT65XX_LED_MODE_PWM)
#define BACKLIGHT_LEVEL_PWM_256_SUPPORT 256 

// Custom can decide the support type "BACKLIGHT_LEVEL_PWM_256_SUPPORT" or "BACKLIGHT_LEVEL_PWM_64_FIFO_MODE_SUPPORT"
#define BACKLIGHT_LEVEL_PWM_MODE_CONFIG BACKLIGHT_LEVEL_PWM_256_SUPPORT

unsigned int Cust_GetBacklightLevelSupport_byPWM(void)
{
	return BACKLIGHT_LEVEL_PWM_MODE_CONFIG;
}

static struct cust_mt65xx_led cust_led_list_lcmic[MT65XX_LED_TYPE_TOTAL] = {
	{"red",               MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"green",             MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"blue",              MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"jogball-backlight", MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"keyboard-backlight",MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	/* Lenovo-sw yexm1 add 20140402 begin */
	{"button-backlight",  MT65XX_LED_MODE_PMIC, MT65XX_LED_PMIC_NLED_ISINK0,{0,0,0,0,0}},
	//#ifndef LENOVO_LCD_BACKLIGHT_CONTROL_BY_LCM
	//{"lcd-backlight",     MT65XX_LED_MODE_CUST_LCM, (int)disp_bls_set_backlight,{1,9}},
	//#else
	{"lcd-backlight",     MT65XX_LED_MODE_CUST_BLS_PWM, (int)primary_display_setbacklight,{0,0,0,0,0}},
	//#endif
	/* Lenovo-sw yexm1 add 20140402 end */
};

static struct cust_mt65xx_led cust_led_list_aal[MT65XX_LED_TYPE_TOTAL] = {
	{"red",               MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"green",             MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"blue",              MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"jogball-backlight", MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	{"keyboard-backlight",MT65XX_LED_MODE_NONE, -1,{0,0,0,0,0}},
	/* Lenovo-sw yexm1 add 20140402 begin */
	{"button-backlight",  MT65XX_LED_MODE_PMIC, MT65XX_LED_PMIC_NLED_ISINK0,{0,0,0,0,0}},
	//#ifndef LENOVO_LCD_BACKLIGHT_CONTROL_BY_LCM
	{"lcd-backlight",     MT65XX_LED_MODE_CUST_BLS_PWM, (int)disp_bls_set_backlight,{0}},
	//#else
	//{"lcd-backlight",     MT65XX_LED_MODE_CUST_BLS_PWM, (int)primary_display_setbacklight,{0,0,0,0,0}},
	//#endif
	/* Lenovo-sw yexm1 add 20140402 end */
};

struct cust_mt65xx_led *get_cust_led_list(void)
{
	if(isAAL == 0)
		return cust_led_list_lcmic;
	else
		return cust_led_list_aal;
}

