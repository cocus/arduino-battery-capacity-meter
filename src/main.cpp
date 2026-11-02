#include <Arduino.h>
#include <Wire.h>
#include <util/atomic.h>

// Continue and Last Bit
#define CONTINUE 128 // Command continuation Bit
#define LAST 0       // Last Command

// MODE SET
#define MODESET 64 // Mode Set Command

#define MODE_NORMAL 0 // Display Mode
#define MODE_POWERSAVING 16

#define DISPLAY_DISABLED 0 // Display On/Off
#define DISPLAY_ENABLED 8

#define BIAS_THIRD 0 // BIAS Mode
#define BIAS_HALF 4

#define DRIVE_STATIC 1 // Drive Mode
#define DRIVE_2 2
#define DRIVE_3 3
#define DRIVE_4 0

// BLINK
#define BLINK 112 // Blink Command

#define BLINKING_NORMAL 0 // Blink Mode
#define BLINKING_ALTERNATION 4

#define BLINK_FREQUENCY_OFF 0 // Blink Frequency
#define BLINK_FREQUENCY2 1
#define BLINK_FREQUENCY1 2
#define BLINK_FREQUENCY05 3

// LOADDATAPOINTER
#define LOADDATAPOINTER 0x00 // Data pointer start address

// BANK SELECT
#define BANKSELECT 120 // Bank Select Command

#define BANKSELECT_O1_RAM0 0
#define BANKSELECT_O1_RAM2 2

#define BANKSELECT_O2_RAM0 0
#define BANKSELECT_O2_RAM2 1

// Device Select, not really sure how to implement best,
// because you can combine these commands to address 8 PCF
#define DEVICE_SELECT 96 // Device Select Command
#define DEVICE_SELECT_A2 4
#define DEVICE_SELECT_A1 2
#define DEVICE_SELECT_A0 1 // A2,A1,A0 = B111

// (NOTE: this is not the right mode for the PCF of this device, but it "works", WIP)
byte set_modeset = MODESET | MODE_NORMAL | DISPLAY_ENABLED | BIAS_THIRD | DRIVE_3;
byte set_blink_off = BLINK | BLINKING_ALTERNATION | BLINK_FREQUENCY_OFF;
byte set_blink_on = BLINK | BLINKING_ALTERNATION | BLINK_FREQUENCY2;
byte set_datapointer = LOADDATAPOINTER | 0;
byte set_bankselect = BANKSELECT | BANKSELECT_O1_RAM0 | BANKSELECT_O2_RAM0; // doesn't really matter, because Drive mode is 4
byte set_deviceselect_1 = DEVICE_SELECT;                                    // A0, A1, A2 set to ground
byte set_deviceselect_2 = DEVICE_SELECT | DEVICE_SELECT_A0;                 // A0 is high


void pcf_sendbuff(const uint8_t *buff)
{
  Wire.beginTransmission(0x38);
  Wire.write(CONTINUE | DEVICE_SELECT); // select the first PCF, assume that the first is the device with 000, maybe implement another logic
  Wire.write(LOADDATAPOINTER);
  for (int i = 0; i < 1 * 20; i++)
  {
    Wire.write(buff[i]);
  }
  Wire.endTransmission();
}

void pcf_clear()
{
  // works only for one Hardware Adress for now, have to implement the logic for two
  Wire.beginTransmission(0x38);
  Wire.write(CONTINUE | DEVICE_SELECT); // select the first PCF, assume that the first is the device with 000, maybe implement another logic
  Wire.write(LOADDATAPOINTER);
  for (int i = 0; i < 1 * 20; i++)
  {
    Wire.write(0x00);
  }
  Wire.endTransmission();
}

void pcf_blink(bool blink)
{
  // works only for one Hardware Adress for now, have to implement the logic for two
  Wire.beginTransmission(0x38);
  Wire.write(CONTINUE | DEVICE_SELECT); // select the first PCF, assume that the first is the device with 000, maybe implement another logic
  if (blink)
  {
    Wire.write(LAST | set_blink_on);
  }
  else
  {
    Wire.write(LAST | set_blink_off);
  }
  Wire.endTransmission();
}

void pcf_init()
{
  // init all added PCF's, don't know exactly if you have to init all
  for (uint8_t pcf = 0; pcf < 1; pcf++)
  {
    Wire.beginTransmission(0x38);
    Wire.write(CONTINUE | set_modeset);    // modeset
    Wire.write(CONTINUE | set_blink_off);      // blink
    Wire.write(LAST | set_deviceselect_2); // devSel
    // Wire.write(LAST | settings[pcf][4]); //banksel
    Wire.endTransmission();
  }
}

const uint8_t seven_gbdfdpeac[] =
    {
        0x88, // 0
        0xBE, // 1
        0x19, // 2
        0x1C, // 3
        0x2E, // 4
        0x4C, // 5
        0x48, // 6
        0xBC, // 7
        0x08, // 8
        0x0C, // 9

        0x28, // A
        0x4A, // b
        0xC9, // C
        0x1A, // d
        0x49, // E
        0x69, // F
        0xc8, // G
        0x2A, // H
        0xBE, // I
        0x9A, // J
        0x2A, // k (H)
        0xCB, // L
        0x7a, // M (n)
        0x7a, // n
        0x5A, // o
        0x29, // P
        0x88, // Q (0)
        0x28, // R (A)
        0x4C, // S (5)
        0x4B, // t
        0xDA, // u
        0xDA, // V (u)
        0xDA, // W (u)
        0x2A, // X (A)
        0x0E, // y
        0x19, // Z (2)
};


static char pcf_buffer[8] = { 0 };
static bool pcf_dp[8] = { false };

void pcf_update()
{
  uint8_t buffer[20] = {0};

  uint8_t sevenseg;
  // starts at 5
  for (size_t i = 0; i < 8; i++)
  {
    if ((pcf_buffer[i] >= '0') && (pcf_buffer[i] <= '9'))
    {
      sevenseg = ~seven_gbdfdpeac[pcf_buffer[i] - '0'];
    }
    else if ((pcf_buffer[i] >= 'A') && (pcf_buffer[i] <= 'Z'))
    {
      sevenseg = ~seven_gbdfdpeac[pcf_buffer[i] - 'A' + 10];
    }
    else
    {
      sevenseg = 0;
    }
    // g    b    d    f    dp   e    a    c
    // 0x80 0x40 0x20 0x10 0x08 0x04 0x02 0x01
    uint8_t b = (sevenseg & 0x40) ? 0x80 : 0;
    b |= (sevenseg & 0x01) ? 0x40 : 0;
    b |= (pcf_dp[i]) ? 0x20 : 0;
    b |= (sevenseg & 0x02) ? 0x10 : 0;
    b |= (sevenseg & 0x80) ? 0x08 : 0;
    b |= (sevenseg & 0x20) ? 0x04 : 0;
    b |= (sevenseg & 0x10) ? 0x02 : 0;
    b |= (sevenseg & 0x04) ? 0x01 : 0;
    // b    c    dp   a    g    d    f    e
    // 0x80 0x40 0x20 0x10 0x08 0x04 0x02 0x01
    // Serial.print("Sevenseg is "); Serial.print(sevenseg, HEX); Serial.print(", b is "); Serial.println(b, HEX);
    buffer[i + 5] = b;
  }

  pcf_sendbuff(buffer);
}


const byte BTN_UP = 4;
const byte BTN_DOWN = 5;
const byte BTN_OK = 6;
const byte BTN_ESC = 7;
const byte PWM_OFF = 8;
const byte PWM_Pin = 3;
const byte BAT_Pin = A0;
const byte Shunt_Pin = A1;

const int16_t OFFSET_AMPS = 25;

static uint8_t PWM_Value = 0;
static bool needToUpdatePwm = false;

static bool enabled = false;

volatile uint32_t amps = 0;
volatile uint32_t volts = 0;
#define DEFAULT_LIMIT_VOLTS 3100
volatile uint16_t limit_volts = DEFAULT_LIMIT_VOLTS;

// Timer2 runs in phase-correct PWM mode (set by the Arduino core, it also drives analogWrite on pin 3),
// so it overflows every 510 ticks * 64 / 16 MHz = 2.04 ms. A new amps sample is taken every 16 overflows.
#define SAMPLE_PERIOD_US (16UL * 510UL * 64UL / (F_CPU / 1000000UL))
#define US_PER_HOUR 3600000000ULL

volatile uint64_t accumulated_amps = 0;  // mA, summed per sample
volatile uint64_t accumulated_watts = 0; // uW, summed per sample
volatile uint32_t accumulated_samples = 0;

volatile uint32_t starting_millis = 0;

static uint16_t final_amps = 0;
static uint16_t final_volts = 0;


enum class Buttons
{
  UP,
  DOWN,
  OK,
  ESC
};

struct
{
  uint32_t last_millis;
  byte state;
  uint32_t last_longpress_millis;
  uint32_t longpress_fast_interval;
  uint32_t debounce_millis;
  uint32_t longpress_millis;
  byte pin;
  Buttons btn;
  const char *userfriendly;
  bool trigger;
} ButtonsStates[] =
    {
        {0, 1, 0, 20, 100, 1300, BTN_UP, Buttons::UP, "UP", false},
        {0, 1, 0, 20, 100, 1300, BTN_DOWN, Buttons::DOWN, "DOWN", false},
        {0, 1, 0, 50, 100, 1000, BTN_OK, Buttons::OK, "OK", false},
        {0, 1, 0, 50, 100, 1000, BTN_ESC, Buttons::ESC, "ESC", false},
};

enum class UxScreen
{
  DEFAULT_SCREEN,
  FINISHED,
  VOLTS_ONLY,
  AMPS_ONLY,
  MWH_ONLY,
  MAH_ONLY,
  VOLT_LIM,
  TIME,
  POP_ON_OFF,
  POP_NO_VLIM,
};

typedef struct
{
  UxScreen t;
  void (*onButton)(Buttons b);
  void (*loop)(void);
  void (*onEntry)(void);
  void (*onExit)(void);
} Screens_t;

static int8_t screen_current = -1;
static char screen_buffer[9] = {0};
static bool screen_dp[8] = {false};

void screen_transitionTo(UxScreen t);

static uint32_t pop_on_off_millis = 0;
static uint32_t pop_no_vlim_millis = 0;

uint32_t get_mah(void)
{
  uint64_t acc;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { acc = accumulated_amps; }
  return acc * SAMPLE_PERIOD_US / US_PER_HOUR;
}

uint32_t get_mwh(void)
{
  uint64_t acc;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { acc = accumulated_watts; }
  return (acc / 1000) * SAMPLE_PERIOD_US / US_PER_HOUR;
}

void reset_accumulators(void)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
  {
    accumulated_amps = 0;
    accumulated_watts = 0;
    accumulated_samples = 0;
  }
}

// Shows a milli-unit value in 4 digits, moving the decimal point to keep as much resolution as possible
void screen_print_milli(uint32_t milli, const char *suffix)
{
  uint8_t dp = 0;
  while ((milli > 9999) && (dp < 3)) {
    milli /= 10;
    dp++;
  }
  if (milli > 9999)
    milli = 9999;

  snprintf(screen_buffer, sizeof(screen_buffer), "%04u%s", (uint16_t)milli, suffix);
  for (byte i = 0; i < 4; i++)
    screen_dp[i] = (i == dp);
}

void ms_to_hms(uint32_t ms, uint16_t *h, uint16_t *m, uint16_t *s)
{
    *h = ms / 3600000;
    ms %= 3600000;

    *m = ms / 60000;
    ms %= 60000;

    *s = ms / 1000;
}

void pwm_up_down_common_handler(Buttons b)
{
    if (b == Buttons::UP)
    {
      if (PWM_Value < 100) {
        PWM_Value += 1;
        needToUpdatePwm = true;
      }
    } else if (b == Buttons::DOWN) {
      if (PWM_Value > 0) {
        PWM_Value -= 1;
        needToUpdatePwm = true;
      }
    }
}

Screens_t Screens[] =
{
  { UxScreen::DEFAULT_SCREEN,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::VOLTS_ONLY);
      else if (b == Buttons::ESC) {
        if (enabled) {
          enabled = false;
          needToUpdatePwm = true;
          screen_transitionTo(UxScreen::POP_ON_OFF);
        } else {
          if (volts < limit_volts)
            screen_transitionTo(UxScreen::POP_NO_VLIM);
          else {
            enabled = true;
            needToUpdatePwm = true;
            screen_transitionTo(UxScreen::POP_ON_OFF);
          }
        }
      } else
        pwm_up_down_common_handler(b);
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        snprintf(screen_buffer, sizeof(screen_buffer), "%4d%4d", (uint16_t)volts, (uint16_t)amps);
        screen_dp[0] = (volts > 999) ? 1 : 0;
        screen_dp[4] = (amps > 999) ? 1 : 0;
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    nullptr,
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::FINISHED,
    [](Buttons b) {
      (void)b;
      screen_transitionTo(UxScreen::DEFAULT_SCREEN);
    },
    nullptr,
    []() {
      uint32_t elapsed_ms = millis() - starting_millis;
      uint16_t h, m, s;

      ms_to_hms(elapsed_ms, &h, &m, &s);

      snprintf(screen_buffer, sizeof(screen_buffer), " %02u%02u%02u", h, m, s);
      screen_dp[2] = true;
      screen_dp[4] = true;

      pcf_blink(true);
    },
    []() {
      pcf_blink(false);
    } },
  /* ************************************************************************************************** */
  { UxScreen::POP_ON_OFF,
    nullptr,
    []() {
      if (millis() - pop_on_off_millis > 400) {
        if (enabled)
          screen_transitionTo(UxScreen::DEFAULT_SCREEN);
        else
          screen_transitionTo(UxScreen::FINISHED);
      }
    },
    []() {
      if (enabled)
        snprintf(screen_buffer, sizeof(screen_buffer), "ON");
      else
        snprintf(screen_buffer, sizeof(screen_buffer), "OFF");

      pop_on_off_millis = millis();
    },
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::POP_NO_VLIM,
    nullptr,
    []() {
      if (millis() - pop_no_vlim_millis > 850)
        screen_transitionTo(UxScreen::DEFAULT_SCREEN);
    },
    []() {
      snprintf(screen_buffer, sizeof(screen_buffer), "NO BATT");

      pop_no_vlim_millis = millis();
    },
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::VOLTS_ONLY,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::AMPS_ONLY);
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        snprintf(screen_buffer, sizeof(screen_buffer), "%.4d   V", (uint16_t)volts);
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    []() {
      screen_dp[0] = true;
    },
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::AMPS_ONLY,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::MWH_ONLY);
      else
        pwm_up_down_common_handler(b);
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        snprintf(screen_buffer, sizeof(screen_buffer), "%.4d   A", (uint16_t)amps);
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    []() {
      screen_dp[0] = true;
    },
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::MWH_ONLY,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::MAH_ONLY);
      else if (b == Buttons::ESC)
        reset_accumulators();
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        uint32_t mwh = get_mwh();

        screen_print_milli(mwh, "WWH");
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    nullptr,
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::MAH_ONLY,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::VOLT_LIM);
      else if (b == Buttons::ESC)
        reset_accumulators();
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        uint32_t mah = get_mah();

        screen_print_milli(mah, "  AH");
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    nullptr,
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::VOLT_LIM,
    [](Buttons b) {
      if (b == Buttons::OK) {
        screen_transitionTo(UxScreen::TIME);
      } else if (b == Buttons::ESC) {
        limit_volts = DEFAULT_LIMIT_VOLTS;
      } else if (b == Buttons::UP) {
        if (limit_volts < 4300)
          limit_volts += 1;
      } else if (b == Buttons::DOWN) {
        if (limit_volts > 2200)
          limit_volts -= 1;
      }
    },
    []() {
      static uint32_t last_millis = 0;
      if (millis() - last_millis > 150) {
        snprintf(screen_buffer, sizeof(screen_buffer), "%.4d  VL", limit_volts);
        screen_dp[0] = (limit_volts > 999) ? 1 : 0;
        screen_dp[7] = enabled;

        last_millis = millis();
      }
    },
    nullptr,
    nullptr },
  /* ************************************************************************************************** */
  { UxScreen::TIME,
    [](Buttons b) {
      if (b == Buttons::OK)
        screen_transitionTo(UxScreen::DEFAULT_SCREEN);
    },
    []() {
      uint32_t elapsed_ms = 0;
      uint16_t h, m, s;

      if (enabled)
        elapsed_ms = millis() - starting_millis;

      ms_to_hms(elapsed_ms, &h, &m, &s);
      snprintf(screen_buffer, sizeof(screen_buffer), "%02u%02u%02u", h, m, s);

      screen_dp[7] = enabled;
    },
    []() {
      screen_dp[1] = true;
      screen_dp[3] = true;
    },
    nullptr },
};

#define SCREENS_SIZE (sizeof(Screens)/sizeof(Screens[0]))

void screen_transitionTo(UxScreen t)
{
  size_t idx = -1;

  for (idx = 0; idx < SCREENS_SIZE; idx++)
  {
    if (Screens[idx].t == t)
    {
      goto found;
    }
  }
  return;

found:
  if (screen_current != -1)
  {
    if (Screens[screen_current].onExit)
    {
      Screens[screen_current].onExit();
    }

    for (byte i = 0; i < 8; i++)
    {
      screen_dp[i] = false;
      screen_buffer[i] = '\0';
    }
  }

  if (Screens[idx].onEntry)
  {
    Screens[idx].onEntry();
  }

  screen_current = idx;
}

void screen_loop(void)
{
  if (screen_current == -1)
  {
    return;
  }

  if (Screens[screen_current].loop)
  {
    Screens[screen_current].loop();
  }

  if ((memcmp(pcf_buffer, screen_buffer, sizeof(pcf_buffer)) != 0) ||
      (memcmp(pcf_dp, screen_dp, sizeof(pcf_dp)) != 0))
  {
    memcpy(pcf_buffer, screen_buffer, sizeof(pcf_buffer));
    memcpy(pcf_dp, screen_dp, sizeof(pcf_dp));
    pcf_update();
  }
}

void screen_handleButton(Buttons b)
{
  if (screen_current == -1)
  {
    return;
  }

  if (Screens[screen_current].onButton)
  {
    Screens[screen_current].onButton(b);
  }
}


uint8_t sampling_step = 0;
uint32_t sample = 0;

ISR(TIMER2_OVF_vect)
{
  if (sampling_step == 0)
  {
    // takes 8 samples, each one at 2.048 ms (488.28125 Hz), meaning 16.384 ms (61.03515625 Hz)
    sample = sample >> 3; // 2^3 = 8
    amps = (sample * 5000) / (1024 * 2);
    //amps += OFFSET_AMPS;

    if (enabled)
    {
      accumulated_amps += amps;
      accumulated_watts += amps * volts; // mA * mV = uW
      accumulated_samples++;
    }

    sample = 0;
  }
  else if (sampling_step == 8)
  {
    // takes 8 samples, each one at 2.048 ms (488.28125 Hz), meaning 16.384 ms (61.03515625 Hz)
    sample = sample >> 3; // 2^3 = 8
    volts = (sample * 5000) / 1024;
    sample = 0;
  }

  if (sampling_step < 8)
  {
    sample += analogRead(BAT_Pin);
  }
  else
  {
    sample += analogRead(Shunt_Pin);
  }

  if (++sampling_step == 16)
  {
    sampling_step = 0;
  }
}

void timer2init(void)
{
  noInterrupts();
  TCCR2B =
      1 << CS22;
  TIMSK2 =
      1 << TOIE2;

  interrupts();

  //* Period   : 2.048 ms
  //* Frequency: 488.28125 Hz
}

ISR(PCINT2_vect)
{
  for (byte i = 0; i < 4; i++)
  {
    byte r = digitalRead(ButtonsStates[i].pin);
    if (ButtonsStates[i].state == r)
    {
      /* No change */
      continue;
    }

    if (r == 1)
    {
      /* Released */
      ButtonsStates[i].state = r;
      ButtonsStates[i].last_millis = millis();
      continue;
    }

    if (millis() - ButtonsStates[i].last_millis > ButtonsStates[i].debounce_millis)
    {
      /* Accept button state change */
      ButtonsStates[i].state = r;
      ButtonsStates[i].last_millis = millis();
      ButtonsStates[i].last_longpress_millis = ButtonsStates[i].last_millis;
      ButtonsStates[i].trigger = true;
    }
  }
}

void simulateLongPress(void)
{
  for (byte i = 0; i < 4; i++)
  {
    byte r = digitalRead(ButtonsStates[i].pin);
    if (ButtonsStates[i].state != r)
    {
      /* Changed */
      continue;
    }

    if (r == 1)
    {
      /* Released, don't bother */
      continue;
    }

    if (ButtonsStates[i].trigger)
    {
      ButtonsStates[i].trigger = false;
      screen_handleButton(ButtonsStates[i].btn);
    }

    if (millis() - ButtonsStates[i].last_millis > ButtonsStates[i].longpress_millis)
    {
      if (millis() - ButtonsStates[i].last_longpress_millis > ButtonsStates[i].longpress_fast_interval)
      {
        screen_handleButton(ButtonsStates[i].btn);
        ButtonsStates[i].last_longpress_millis = millis();
      }
    }
  }
}

void setup()
{
  analogWrite(PWM_Pin, 0);
  pinMode(PWM_Pin, OUTPUT);

  pinMode(LED_BUILTIN, OUTPUT);

  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_OK, INPUT_PULLUP);
  pinMode(BTN_ESC, INPUT_PULLUP);

  digitalWrite(PWM_OFF, 0);
  pinMode(PWM_OFF, OUTPUT);

  pinMode(BAT_Pin, INPUT);
  pinMode(Shunt_Pin, INPUT);

  Wire.begin();

  pcf_init();
  pcf_clear();

  pcf_buffer[0] = 'C';
  screen_buffer[0] = 'C';
  pcf_buffer[1] = '0';
  screen_buffer[1] = '0';
  pcf_buffer[2] = 'C';
  screen_buffer[2] = 'C';
  pcf_buffer[3] = '0';
  screen_buffer[3] = '0';
  pcf_update();

  Serial.begin(9600);
  Serial.println("Built at " __DATE__ " " __TIME__);

  timer2init();

  PCMSK2 |= bit(PCINT20) | bit(PCINT21) | bit(PCINT22) | bit(PCINT23); // D4 -> D7
  PCIFR |= bit(PCIF2);                                                 // clear any outstanding interrupts
  PCICR |= bit(PCIE2);                                                 // enable pin change interrupts for D0-D7

  screen_transitionTo(UxScreen::DEFAULT_SCREEN);
}

void check_cutoff(void)
{
  if ((volts < limit_volts) && enabled) {
    final_amps = amps;
    final_volts = volts;
    enabled = false;
    needToUpdatePwm = true;
    screen_transitionTo(UxScreen::FINISHED);
  }
}

void loop()
{
  simulateLongPress();
  check_cutoff();
  screen_loop();

  if (Serial.available())
  {
    switch (Serial.read())
    {
    case '+':
      screen_handleButton(Buttons::UP);
      break;

    case '-':
      screen_handleButton(Buttons::DOWN);
      break;

    case ' ':
      screen_handleButton(Buttons::OK);
      break;

    case '\b':
      screen_handleButton(Buttons::ESC);
      break;

    default:
      break;
    }
  }

  if (needToUpdatePwm)
  {
    if (enabled)
    {
      pinMode(PWM_OFF, INPUT);
      analogWrite(PWM_Pin, PWM_Value);
      Serial.print("ON  PWM val is ");
      Serial.println(PWM_Value);

      starting_millis = millis();
    }
    else
    {
      digitalWrite(PWM_OFF, 0);
      pinMode(PWM_OFF, OUTPUT);
      analogWrite(PWM_Pin, 0);
      Serial.print("OFF PWM val is ");
      Serial.println(PWM_Value);
    }

    needToUpdatePwm = false;
  }

  static uint32_t time_last_adc = 0;
  if ((millis() - time_last_adc >= 500) )
  {
    Serial.print(millis());
    Serial.print(", ");
    Serial.print(volts);
    Serial.print(", ");
    Serial.print(amps);
    Serial.println("");

    time_last_adc = millis();
  }
}
