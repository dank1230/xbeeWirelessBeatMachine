/*****************************************************************************************
 Code by DK 2020
******************************************************************************************/

#include <LiquidCrystal.h>
#include <XBee.h>

/****************************************************************************************/
// constants
/****************************************************************************************/

// debug
/****************************************************************************************/
#define DEBUG_ENABLED
//#define USE_SHIFT_REG

// buttons
/****************************************************************************************/
#define BTN_PRESS_WAIT_MS       250

// lcd
/****************************************************************************************/
#define LCD_COL_COUNT           16
#define LCD_ROW_COUNT           2

#define LCD_PIN_RS              16
#define LCD_PIN_EN              17
#define LCD_PIN_D4              18
#define LCD_PIN_D5              19
#define LCD_PIN_D6              20
#define LCD_PIN_D7              21

// serial
/****************************************************************************************/
#ifdef DEBUG_ENABLED
#define SER_DEBUG               Serial
#endif

#define SER_XB                  Serial8

#define SER_DEBUG_BAUD          9600
#define SER_XB_BAUD             9600

// xbee
/****************************************************************************************/
#define XB_ADDR16_SRC           0x0000
#define XB_ADDR16_DST           0x0000

#define XB_PYLD_LEN_MAX         100

// menu buttons
/****************************************************************************************/
#define BTN_PIN_MENU_FWD        23
#define BTN_PIN_MENU_SEL        22

/****************************************************************************************/
#define BTN_PIN_STOP_BEAT       30
#define BTN_PIN_PLAY_BEAT       29

// beat count config switches
/****************************************************************************************/
#define SW_PIN_BEAT_COUNT_CFG1  27
#define SW_PIN_BEAT_COUNT_CFG2  28
#define CFG_SW_COUNT            2

enum BEAT_COUNT_CFG_OPTIONS
{
  BCCO_4BEATS,
  BCCO_8BEATS,
  BCCO_12BEATS,
  BCCO_16BEATS,
};

#define BEAT_COUNT_MAX          16

// beat shift register
/****************************************************************************************/
#ifdef USE_SHIFT_REG
#define SR_PIN_DATA             XX
#define SR_PIN_LATCH            XX
#define SR_PIN_CLOCK            XX
#define SR_COUNT                2
#define SR_INP_COUNT            8
#else
#define SW_PIN_BEAT1_EN         0
#define SW_PIN_BEAT2_EN         1
#define SW_PIN_BEAT3_EN         2
#define SW_PIN_BEAT4_EN         3
#define SW_PIN_BEAT5_EN         4
#define SW_PIN_BEAT6_EN         5
#define SW_PIN_BEAT7_EN         6
#define SW_PIN_BEAT8_EN         7
#define SW_PIN_BEAT9_EN         8
#define SW_PIN_BEAT10_EN        9
#define SW_PIN_BEAT11_EN        10
#define SW_PIN_BEAT12_EN        11
#define SW_PIN_BEAT13_EN        12
#define SW_PIN_BEAT14_EN        24
#define SW_PIN_BEAT15_EN        25
#define SW_PIN_BEAT16_EN        26
#endif

// pad button pins
/****************************************************************************************/
#define BTN_PIN_PAD1            39
#define BTN_PIN_PAD2            38
#define BTN_PIN_PAD3            37
#define BTN_PIN_PAD4            36

#define PAD_COUNT_MAX           4

// menus
/****************************************************************************************/
// menu options
enum MENU_OPT
{
  MO_TEMPO,
  MO_SOUNDS,
  MO_BEATS,
  MO_PADS,
  MO_COUNT
};

// tempo
/****************************************************************************************/
#define TEMPO_MIN           60
#define TEMPO_MAX           240

#define TEMPO_STEP          5

// sounds
/****************************************************************************************/
#define SOUND_COUNT         4

/****************************************************************************************/
// globals
/****************************************************************************************/
long g_lastBtnPressMs = 0;

LiquidCrystal g_lcd(LCD_PIN_RS, LCD_PIN_EN, LCD_PIN_D4, LCD_PIN_D5, LCD_PIN_D6, LCD_PIN_D7);

XBee g_xb = XBee();

int g_beatCount = 0;
int g_selBeatIdx = 0;
int g_beatSoundIdx[BEAT_COUNT_MAX];

int g_padCount = 0;
int g_selPadIdx = 0;
int g_padSoundIdx[PAD_COUNT_MAX];

bool g_soundSelect = false; // flag common to both pad and beat for selecting a sound after a beat/pad index has been selected

int g_selMenuOpt = 0;
bool g_atMainMenu = false;  // flag is true if at the main menu

int g_tempo = 0;

String g_soundDesc[SOUND_COUNT];
int g_selSoundIdx = 0;

void setup()
{
  // initialize lcd
  g_lcd.begin(LCD_COL_COUNT, LCD_ROW_COUNT);
  g_lcd.clear();

  // initialize serial
#ifdef DEBUG_ENABLED
  SER_DEBUG.begin(SER_DEBUG_BAUD);  // debug serial
#endif
  SER_XB.begin(SER_XB_BAUD); // xbee serial

  // initialize xbee
  g_xb.begin(SER_XB);

  // initialize buttons
  pinMode(BTN_PIN_MENU_FWD, INPUT_PULLUP);
  pinMode(BTN_PIN_MENU_SEL, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(BTN_PIN_MENU_FWD), ScrollFwd, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_MENU_SEL), Select, FALLING);

  // initiailize switches
  int swPinBeatCountCfg[CFG_SW_COUNT];
  swPinBeatCountCfg[0] = SW_PIN_BEAT_COUNT_CFG1;
  swPinBeatCountCfg[1] = SW_PIN_BEAT_COUNT_CFG2;

  // get config switch value
  int cfgVal = 0;
  int cfgBit = 1;
  for (int i = 0; i < CFG_SW_COUNT; i++)
  {
    pinMode(swPinBeatCountCfg[i], INPUT_PULLUP);
    delayMicroseconds(10);  // wait a short amount of time between pin config and pin read
    if (digitalRead(swPinBeatCountCfg[i]))
    {
      // config switch is enabled (active low)
      cfgVal |= cfgBit;
    }
    cfgBit <<= 1;
  }

  // initialize beats
  switch (cfgVal)
  {
    case BCCO_4BEATS:
      g_beatCount = 4;
      break;
    case BCCO_8BEATS:
      g_beatCount = 8;
      break;
    case BCCO_12BEATS:
      g_beatCount = 12;
      break;
    case BCCO_16BEATS:
      g_beatCount = 16;
      break;
    default:
      // error
      break;
  }

  // initialize beat control buttons
  pinMode(BTN_PIN_STOP_BEAT, INPUT_PULLUP);
  pinMode(BTN_PIN_PLAY_BEAT, INPUT_PULLUP);

  // initialize beat control interrupts
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_STOP_BEAT), StopBeat, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_PLAY_BEAT), PlayBeat, FALLING);

#ifdef USE_SHIFT_REG
  // initialize shift register for beats
  pinMode(SR_PIN_DATA, INPUT);
  pinMode(SR_PIN_CLOCK, OUTPUT);
  pinMode(SR_PIN_LATCH, OUTPUT);
#else
  pinMode(SW_PIN_BEAT1_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT2_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT3_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT4_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT5_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT6_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT7_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT8_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT9_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT10_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT11_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT12_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT13_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT14_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT15_EN, INPUT_PULLUP);
  pinMode(SW_PIN_BEAT16_EN, INPUT_PULLUP);
#endif

  // initialize sounds for beats
  for (int i = 0; i < BEAT_COUNT_MAX; i++)
  {
    // set beat to first sound
    g_beatSoundIdx[i] = 0;
  }

  // initialize pads
  g_padCount = 4;

  // initialize pad buttons
  pinMode(BTN_PIN_PAD1, INPUT_PULLUP);
  pinMode(BTN_PIN_PAD2, INPUT_PULLUP);
  pinMode(BTN_PIN_PAD3, INPUT_PULLUP);
  pinMode(BTN_PIN_PAD4, INPUT_PULLUP);

  // initialize pad button interrupts
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_PAD1), PlayPad1, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_PAD2), PlayPad2, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_PAD3), PlayPad3, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN_PAD4), PlayPad4, FALLING);

  // initialize pad sounds
  for (int i = 0; i < g_padCount; i++)
  {
    // set pad to first sound
    g_padSoundIdx[i] = 0;
  }

  // initialize menus
  g_atMainMenu = true;
  g_soundSelect = false;
  g_selMenuOpt = MO_TEMPO;
  UpdMainMenuDisp();

  // initialize tempo
  g_tempo = TEMPO_MIN;

  // initialize sounds
  for (int i = 0; i < SOUND_COUNT; i++)
  {
    g_soundDesc[i] = ("sound" + String(i + 1));
  }
}

/*****************************************************************************************
 The code for this main loop was derived from Andrew Rapp's XBee library example code.
 See https://github.com/andrewrapp/xbee-arduino/blob/master/examples/Series2_Rx/Series2_Rx.pde
******************************************************************************************/
void loop()
{
  g_xb.readPacket();
  if (g_xb.getResponse().isAvailable() && (g_xb.getResponse().getApiId() == ZB_RX_RESPONSE))
  {
    ZBRxResponse rxResp = ZBRxResponse();
    g_xb.getResponse().getZBRxResponse(rxResp);
    if (rxResp.getRemoteAddress16() == XB_ADDR16_SRC)
    {
      String rfData = "";
      unsigned char dataLen = rxResp.getDataLength();
      for (int dataIdx = 0; dataIdx < dataLen; dataIdx++)
      {
        rfData += (char)rxResp.getData(dataIdx);
      }
      ProcRfData(rfData);
    }
  }
}

void ProcRfData(String rfData)
{
#ifdef DEBUG_ENABLED
  SER_DEBUG.println(rfData);
#endif

  // get the command (first two characters in the rf data)
  String cmd = rfData.substring(0, 2);

  // remove the two command characters and the following comma from the msg data
  rfData = rfData.substring(3, rfData.length());

  // process the data for the command
  if (cmd == "US")
  {
    ProcSoundData(rfData);
  }
  else
  {
    // unknown command
  }
}

void ProcSoundData(String soundData)
{
  int sepIdxLast = 0, sepIdxCurr = soundData.indexOf(',');
  int soundDescCount = soundData.substring(sepIdxLast, sepIdxCurr + 1).toInt();

  if (soundDescCount == SOUND_COUNT)
  {
    for (int soundDescIdx = 0; soundDescIdx < SOUND_COUNT; soundDescIdx++)
    {
      sepIdxLast = sepIdxCurr;
      sepIdxCurr = soundData.indexOf(',', sepIdxLast + 1);
      g_soundDesc[soundDescIdx] = soundData.substring(sepIdxLast + 1, sepIdxCurr);
    }
  }
}

void SendSerData(unsigned char *payloadData, int payloadLen)
{
  XBeeAddress64 addr64 = XBeeAddress64(0xFFFFFFFF, 0xFFFFFFFF);
  ZBTxRequest txReq = ZBTxRequest(addr64, XB_ADDR16_DST, 0, DISABLE_ACK_OPTION, payloadData, payloadLen, NO_RESPONSE_FRAME_ID);

  g_xb.send(txReq);

#ifdef DEBUG_ENABLED
  for (int i = 0; i < payloadLen; i++)
  {
    SER_DEBUG.print(payloadData[i], HEX);
    SER_DEBUG.print(" ");
  }
  SER_DEBUG.println();
#endif
}

bool CheckButtonPressWait()
{
  if ((millis() - g_lastBtnPressMs) > BTN_PRESS_WAIT_MS)
  {
    g_lastBtnPressMs = millis();
    return true;
  }

  return false;
}

#ifdef USE_SHIFT_REG
/*****************************************************************************************
 The code for this function was derived from Carlyn Maw's ShftIn Example 2.1
 See https://www.arduino.cc/en/Tutorial/Foundations/ShiftIn
******************************************************************************************/
unsigned int ReadShiftReg(int shiftRegCount, int inputCount, int latchPin, int dataPin, int clockPin)
{
  unsigned int srData = 0;
  int srBitVal = 0;

  digitalWrite(latchPin, HIGH); // start receiving parallel data
  delayMicroseconds(20);
  digitalWrite(latchPin, LOW);  // start transmitting serial data

  for (int srIdx = 0; srIdx < shiftRegCount; srIdx++)
  {
    for (int ipIdx = inputCount - 1; ipIdx >= 0; ipIdx--)
    {
      // read a serial data bit from shift reg
      digitalWrite(clockPin, LOW);
      delayMicroseconds(2);
      srBitVal = digitalRead(dataPin);
      if (srBitVal)
      {
        // build bit mask for shift register data
        srData |= (1 << (ipIdx + (srIdx * inputCount)));
      }
      digitalWrite(clockPin, HIGH);
    }
  }

  return srData;
}
#else
unsigned int ReadBeatEnSwitches()
{
  unsigned int beatEnMask = 0;

  beatEnMask |= digitalRead(SW_PIN_BEAT1_EN) << 0;
  beatEnMask |= digitalRead(SW_PIN_BEAT2_EN) << 1;
  beatEnMask |= digitalRead(SW_PIN_BEAT3_EN) << 2;
  beatEnMask |= digitalRead(SW_PIN_BEAT4_EN) << 3;
  beatEnMask |= digitalRead(SW_PIN_BEAT5_EN) << 4;
  beatEnMask |= digitalRead(SW_PIN_BEAT6_EN) << 5;
  beatEnMask |= digitalRead(SW_PIN_BEAT7_EN) << 6;
  beatEnMask |= digitalRead(SW_PIN_BEAT8_EN) << 7;
  beatEnMask |= digitalRead(SW_PIN_BEAT9_EN) << 8;
  beatEnMask |= digitalRead(SW_PIN_BEAT10_EN) << 9;
  beatEnMask |= digitalRead(SW_PIN_BEAT11_EN) << 10;
  beatEnMask |= digitalRead(SW_PIN_BEAT12_EN) << 11;
  beatEnMask |= digitalRead(SW_PIN_BEAT13_EN) << 12;
  beatEnMask |= digitalRead(SW_PIN_BEAT14_EN) << 13;
  beatEnMask |= digitalRead(SW_PIN_BEAT15_EN) << 14;
  beatEnMask |= digitalRead(SW_PIN_BEAT16_EN) << 15;

  return beatEnMask;
}
#endif

void PlayBeat()
{
  unsigned char pyld[XB_PYLD_LEN_MAX];
  int idx = 0;
  unsigned int beatEnMask = 0;

  if (!CheckButtonPressWait())
  {
    return;
  }

  // extract the beat states based on number of beats selected
#ifdef USE_SHIFT_REG
  beatEnMask = ReadShiftReg(SR_COUNT, SR_INP_COUNT, SR_PIN_LATCH, SR_PIN_DATA, SR_PIN_CLOCK);
#else
  beatEnMask = ReadBeatEnSwitches();
#endif
  
  switch (g_beatCount)
  {
    case 4:
      beatEnMask &= 0x000F;
      break;
    case 8:
      beatEnMask &= 0x00FF;
      break;
    case 12:
      beatEnMask &= 0x0FFF;
      break;
    case 16:
      beatEnMask &= 0xFFFF;
      break;
    default:
      // error
      break;
  }

  pyld[idx++] = 'P';
  pyld[idx++] = 'B';
  pyld[idx++] = g_tempo;
  pyld[idx++] = g_beatCount;
  pyld[idx++] = (beatEnMask & 0xFF00) >> 8;
  pyld[idx++] = beatEnMask & 0x00FF;

  for (int beatIdx = 0; beatIdx < g_beatCount; beatIdx++)
  {
    pyld[idx++] = g_beatSoundIdx[beatIdx];
  }

  SendSerData(pyld, idx);
}

void StopBeat()
{
  unsigned char pyld[XB_PYLD_LEN_MAX];
  int idx = 0;

  if (!CheckButtonPressWait())
  {
    return;
  }

  pyld[idx++] = 'S';
  pyld[idx++] = 'B';

  SendSerData(pyld, idx);
}

void PlayPad(int padNum)
{
  unsigned char pyld[XB_PYLD_LEN_MAX];
  int idx = 0;

  pyld[idx++] = 'P';
  pyld[idx++] = 'P';
  pyld[idx++] = g_padCount;
  pyld[idx++] = padNum - 1;
  pyld[idx++] = g_padSoundIdx[padNum - 1];

  SendSerData(pyld, idx);
}

void PlayPad1()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  PlayPad(1);
}

void PlayPad2()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  PlayPad(2);
}

void PlayPad3()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  PlayPad(3);
}

void PlayPad4()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  PlayPad(4);
}

void ScrollFwd()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  if (g_atMainMenu)
  {
    g_selMenuOpt = (g_selMenuOpt + 1) % MO_COUNT;
    UpdMainMenuDisp();
  }
  else
  {
    switch (g_selMenuOpt)
    {
      case MO_TEMPO:
        g_tempo += TEMPO_STEP;
        if (g_tempo > TEMPO_MAX)
        {
          g_tempo = TEMPO_MIN;
        }
        UpdTempoDisp();
        break;
      case MO_SOUNDS:
        g_selSoundIdx = (g_selSoundIdx + 1) % SOUND_COUNT;
        UpdSoundDisp();
        break;
      case MO_BEATS:
        if (g_soundSelect)
        {
          g_beatSoundIdx[g_selBeatIdx] = (g_beatSoundIdx[g_selBeatIdx] + 1) % SOUND_COUNT;
        }
        else
        {
          g_selBeatIdx = (g_selBeatIdx + 1) % g_beatCount;
        }
        UpdBeatDisp();
        break;
      case MO_PADS:
        if (g_soundSelect)
        {
          g_padSoundIdx[g_selPadIdx] = (g_padSoundIdx[g_selPadIdx] + 1) % g_padCount;
        }
        else
        {
          g_selPadIdx = (g_selPadIdx + 1) % g_padCount;
        }
        UpdPadDisp();
        break;
      default:
        // error
        break;
    }
  }
}

void Select()
{
  if (!CheckButtonPressWait())
  {
    return;
  }

  if (g_atMainMenu)
  {
    switch (g_selMenuOpt)
    {
      case MO_TEMPO:
        g_selMenuOpt = MO_TEMPO;
        UpdTempoDisp();
        break;
      case MO_SOUNDS:
        g_selMenuOpt = MO_SOUNDS;
        UpdSoundDisp();
        break;
      case MO_BEATS:
        g_selMenuOpt = MO_BEATS;
        UpdBeatDisp();
        break;
      case MO_PADS:
        g_selMenuOpt = MO_PADS;
        UpdPadDisp();
        break;
      default:
        // error
        break;
    }
    g_atMainMenu = false; // an option has been selected... no longer at the main menu...
  }
  else
  {
    // not at main menu

    switch (g_selMenuOpt)
    {
      case MO_TEMPO:
      case MO_SOUNDS:
        // finished setting tempo (or viewing sounds)... back to main...
        g_atMainMenu = true;
        UpdMainMenuDisp();
        break;
      case MO_BEATS:
      case MO_PADS:
        if (g_soundSelect)
        {
          // finished selecting sound for the beat (or pad)... back to main...
          g_atMainMenu = true;
          g_soundSelect = false;
          UpdMainMenuDisp();
        }
        else
        {
          // allow sound scrolling for selected beat (or pad)...
          g_soundSelect = true;
        }
        break;
      default:
        // error
        break;
    }
  }
}

void UpdDisp(String line1Data, String line2Data)
{
  g_lcd.clear();
  g_lcd.setCursor(0, 0);
  g_lcd.print(line1Data);
  g_lcd.setCursor(0, 1);
  g_lcd.print(line2Data);
}

void UpdMainMenuDisp()
{
  String menuOpt = "";

  switch (g_selMenuOpt)
  {
    case MO_TEMPO:
      menuOpt = "tempo";
      break;
    case MO_SOUNDS:
      menuOpt = "sounds";
      break;
    case MO_BEATS:
      menuOpt = "beats";
      break;
    case MO_PADS:
      menuOpt = "pads";
      break;
    default:
      // error
      break;
  }
  
  UpdDisp("main menu", menuOpt);
}

void UpdTempoDisp()
{
  UpdDisp("tempo", g_tempo);
}

void UpdSoundDisp()
{
  UpdDisp("sounds", g_soundDesc[g_selSoundIdx]);
}

void UpdBeatDisp()
{
  UpdDisp("beats", "beat" + String(g_selBeatIdx + 1) + ": " + g_soundDesc[g_beatSoundIdx[g_selBeatIdx]]);
}

void UpdPadDisp()
{
  UpdDisp("pads", "pad" + String(g_selPadIdx + 1) + ": " + g_soundDesc[g_padSoundIdx[g_selPadIdx]]);
}
