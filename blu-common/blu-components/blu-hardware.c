#include "blu-hardware.h"
#include "blu-rumble.h"

#if defined(CONFIG_BLUCONTROL_LEFT_STICK_ANALOG) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_ANALOG)
    #include "blu-analog-pad.h"
#endif
#if defined(CONFIG_BLUCONTROL_LEFT_STICK_BUTTONS) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_BUTTONS)
    #include "blu-buttons-pad.h"
#endif
#if defined(CONFIG_BLUCONTROL_LEFT_STICK_N64) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_N64)
    #include "blun64-pad.h"
#endif

#if defined(CONFIG_BLUCONTROL_LEFT_TRIGGER_ANALOG) || defined(CONFIG_BLUCONTROL_RIGHT_TRIGGER_ANALOG)
    #include "blu-analog-triggers.h"
#endif

#define buttons_length 18

#define LOG_TAG "BLU_HW"

blu_buttons_t blu_buttons = {};

char *buttons_gpio[buttons_length] = 
{
    BUTTON_A_PIN,
    BUTTON_B_PIN,
    BUTTON_Y_PIN,
    BUTTON_X_PIN,
    DPAD_RIGHT_PIN,
    DPAD_DOWN_PIN,
    DPAD_LEFT_PIN,
    DPAD_UP_PIN,
    TRIGGER_L_PIN,
    TRIGGER_ZL_PIN,
    TRIGGER_R_PIN,
    TRIGGER_ZR_PIN,
    BUTTON_START_PIN,
    BUTTON_SELECT_PIN,
    BUTTON_HOME_PIN,
    BUTTON_CAPTURE_PIN,
    BUTTON_STICK_L,
    BUTTON_STICK_R,
};
blu_button_t *buttons_ref[buttons_length] = 
{
    &(blu_buttons.button_A),
    &(blu_buttons.button_B),
    &(blu_buttons.button_Y),
    &(blu_buttons.button_X),
    &(blu_buttons.dpad_right),
    &(blu_buttons.dpad_down),
    &(blu_buttons.dpad_left),
    &(blu_buttons.dpad_up),
    &(blu_buttons.trigger_l),
    &(blu_buttons.trigger_zl),
    &(blu_buttons.trigger_r),
    &(blu_buttons.trigger_zr),
    &(blu_buttons.special_start),
    &(blu_buttons.special_select),
    &(blu_buttons.special_home),
    &(blu_buttons.special_capture),
    &(blu_buttons.button_stick_left),
    &(blu_buttons.button_stick_right),
};

void prepare_buttons_gpio();
void prepare_rumbles_gpio();

#ifdef CONFIG_BLUCONTROL_SATURN_MUX
/*
 * Saturn pad with its own chip kept (315-5789A): the ESP32 plays the console.
 * TH (S0) and TR (S1) select a group, D0..D3 give 4 buttons, active low:
 *   TH=0 TR=0: Z  Y  X  R        TH=1 TR=0: B  C  A  Start
 *   TH=0 TR=1: Up Dn Lt Rt       TH=1 TR=1: -  -  -  L
 * Idle state is TH=1 TR=0, so D3 = Start and D2 = A can be read directly by the
 * power code (power button, OTA button, wake-up from deep sleep).
 * Config slots stay the ones of the wired Saturn build:
 *   A=C, B=B, Y=A, X=Y, ZL=X, ZR=Z, L=L, R=R.
 */
#include "esp_rom_sys.h"
#define SAT_TH CONFIG_BLUCONTROL_SATURN_MUX_TH_GPIO
#define SAT_TR CONFIG_BLUCONTROL_SATURN_MUX_TR_GPIO
static const gpio_num_t sat_d[4] = {
    CONFIG_BLUCONTROL_SATURN_MUX_D0_GPIO, CONFIG_BLUCONTROL_SATURN_MUX_D1_GPIO,
    CONFIG_BLUCONTROL_SATURN_MUX_D2_GPIO, CONFIG_BLUCONTROL_SATURN_MUX_D3_GPIO };

static void sat_select(int th, int tr)
{
    gpio_set_level(SAT_TH, th);
    gpio_set_level(SAT_TR, tr);
    esp_rom_delay_us(20);
}

static uint8_t sat_read(void)
{
    uint8_t v = 0;
    for (int i = 0; i < 4; i++)
    {
        if (gpio_get_level(sat_d[i]) == 0)
        {
            v |= 1 << i;
        }
    }
    return v;
}

/* Select lines as outputs, idle state TH=1 TR=0; called before the power code reads Start */
void blu_energy_early_init(void)
{
    gpio_hold_dis(SAT_TH);
    gpio_hold_dis(SAT_TR);
    gpio_reset_pin(SAT_TH);
    gpio_reset_pin(SAT_TR);
    gpio_set_direction(SAT_TH, GPIO_MODE_OUTPUT);
    gpio_set_direction(SAT_TR, GPIO_MODE_OUTPUT);
    sat_select(1, 0);
    for (int i = 0; i < 4; i++)
    {
        gpio_reset_pin(sat_d[i]);
        gpio_set_direction(sat_d[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(sat_d[i], GPIO_PULLUP_ONLY);
    }
}

/* Keep TH=1 TR=0 during deep sleep, so pressing Start pulls D3 low and wakes us up */
void blu_energy_before_sleep(void)
{
    sat_select(1, 0);
    gpio_hold_en(SAT_TH);
    gpio_hold_en(SAT_TR);
}

static void sat_set(blu_button_t *b, bool pressed)
{
    b->old_value = b->value;
    b->value = pressed;
}

void blu_refresh_buttons(void)
{
    sat_select(0, 0);
    uint8_t g0 = sat_read();          /* Z Y X R */
    sat_select(1, 0);
    uint8_t g1 = sat_read();          /* B C A Start */
    sat_select(0, 1);
    uint8_t g2 = sat_read();          /* Up Down Left Right */
    sat_select(1, 1);
    uint8_t g3 = sat_read();          /* - - - L */
    sat_select(1, 0);                 /* back to idle */

    sat_set(&blu_buttons.trigger_zr,    g0 & 1);   /* Z */
    sat_set(&blu_buttons.button_X,      g0 & 2);   /* Y */
    sat_set(&blu_buttons.trigger_zl,    g0 & 4);   /* X */
    sat_set(&blu_buttons.trigger_r,     g0 & 8);   /* R */
    sat_set(&blu_buttons.button_B,      g1 & 1);   /* B */
    sat_set(&blu_buttons.button_A,      g1 & 2);   /* C */
    sat_set(&blu_buttons.button_Y,      g1 & 4);   /* A */
    sat_set(&blu_buttons.special_start, g1 & 8);   /* Start */
    sat_set(&blu_buttons.dpad_up,       g2 & 1);
    sat_set(&blu_buttons.dpad_down,     g2 & 2);
    sat_set(&blu_buttons.dpad_left,     g2 & 4);
    sat_set(&blu_buttons.dpad_right,    g2 & 8);
    sat_set(&blu_buttons.trigger_l,     g3 & 8);   /* L */
}
#endif /* CONFIG_BLUCONTROL_SATURN_MUX */

void blu_init_hardware(void)
{
#ifdef CONFIG_BLUCONTROL_SATURN_MUX
    blu_energy_early_init();
#else
    prepare_buttons_gpio();
#endif
    prepare_rumbles_gpio();

    #if defined(CONFIG_BLUCONTROL_LEFT_STICK_ANALOG) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_ANALOG)
    blu_analog_stick_init();
    #endif
    #if defined(CONFIG_BLUCONTROL_LEFT_STICK_BUTTONS) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_BUTTONS)
    blu_buttons_stick_init();
    #endif
    #if defined(CONFIG_BLUCONTROL_LEFT_STICK_N64) || defined(CONFIG_BLUCONTROL_RIGHT_STICK_N64)
    blun64_init();
    #endif

    #if defined(CONFIG_BLUCONTROL_LEFT_TRIGGER_ANALOG) || defined(CONFIG_BLUCONTROL_RIGHT_TRIGGER_ANALOG)
    blu_analog_triggers_init();
    #endif
}

bool isButtonPressed = false;
int checkedGPIOs = 0;
#ifndef CONFIG_BLUCONTROL_SATURN_MUX
void blu_refresh_buttons(void)
{
    for (int i = 0; i < buttons_length; i++)
    {
        isButtonPressed = true;
        checkedGPIOs = 0;
        if (buttons_ref[i]->gpio_length <= 0)
        {
            buttons_ref[i]->value = 0;
            continue;
        }

        for (int o = 0; o < buttons_ref[i]->gpio_length; o++)
        {
            if (buttons_ref[i]->gpios[o] < 0)
            {
                continue;
            }
            checkedGPIOs++;
            if (!blu_get_button_state(buttons_ref[i]->gpios[o]))
            {
                isButtonPressed = false;
                break;
            }
        }

        if (checkedGPIOs == 0)
        {
            buttons_ref[i]->value = 0;
            continue;    
        }

        buttons_ref[i]->old_value = buttons_ref[i]->value;
        buttons_ref[i]->value = isButtonPressed;
    }
}
#endif

uint8_t blu_get_button_state(gpio_num_t gpio_num)
{
    if (gpio_num >= 0 && gpio_get_level(gpio_num) == BUTTONS_PRESS_STATE)
    {
        return 1;
    }
    return 0;
}

void prepare_buttons_gpio()
{
    int gpioLength = 0;
    int strLength = 0;
    long tmpVal = 0;
    char *spaceStr;
    char *tmpStr;
    char *err;
    gpio_config_t io_conf = {};
    for (int i = 0; i < buttons_length; i++)
    {
        strLength = strlen(buttons_gpio[i]);
        if (strLength == 0)
        {
            buttons_ref[i]->gpio_length = 0;
            continue;
        }

        gpioLength = 1;
        for (int o = 0; o < strLength; o++)
        {
            if (buttons_gpio[i][o] == ' ')
            {
                gpioLength++;
            }
        }
        buttons_ref[i]->gpio_length = gpioLength;
        buttons_ref[i]->gpios = malloc(sizeof(uint8_t) * gpioLength);

        int o = 0;
        tmpStr = malloc(strLength + 1);  /* +1: room for the terminating NUL (was a 1-byte heap overflow) */
        strcpy(tmpStr, buttons_gpio[i]);
        spaceStr = strtok(tmpStr, " ");
        while (spaceStr != NULL)
        {
            tmpVal = strtol(spaceStr, &err, 10);
            if (*err)
            {
                ESP_LOGW(LOG_TAG, "%s has extra data (%s) which are not an integer. Ignoring that GPIO", spaceStr, err);
                buttons_ref[i]->gpios[o] = -1;
            }
            else if (tmpVal >= GPIO_NUM_MAX)
            {
                ESP_LOGW(LOG_TAG, "%ld is over the max GPIO count (%d). Ignoring that GPIO", tmpVal, GPIO_NUM_MAX - 1);
                buttons_ref[i]->gpios[o] = -1;
            }
            else if (tmpVal < 0)
            {
                ESP_LOGW(LOG_TAG, "%ld is a negative value. Ignoring that GPIO", tmpVal);
                buttons_ref[i]->gpios[o] = -1;
            }
            else
            {
                buttons_ref[i]->gpios[o] = tmpVal;

                io_conf.intr_type = GPIO_INTR_DISABLE;
                io_conf.pin_bit_mask = (1ULL<<buttons_ref[i]->gpios[o]);
                io_conf.mode = GPIO_MODE_INPUT;
                io_conf.pull_up_en = BUTTONS_PRESS_STATE == 0 ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
                io_conf.pull_down_en = BUTTONS_PRESS_STATE == 1 ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
                gpio_config(&io_conf);
            }

            spaceStr = strtok(NULL, " ");
            o++;
        }
        free(tmpStr);
    }
}

void prepare_rumbles_gpio()
{
    /* PWM (LEDC) motor driver, motor off at start-up */
    blu_rumble_init();
}