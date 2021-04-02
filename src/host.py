#*****************************************************************************************
# Code by DK 2020
#*****************************************************************************************

import ntpath
import serial
import pygame
import time
import XBee
import tkinter as tk
from tkinter import *
from tkinter import filedialog

#*********************************************************************************************************
#constants
#*********************************************************************************************************
PAD_COUNT                            = 4

BEAT_COUNT_MAX                       = 16

SOUND_COUNT                          = 4
SOUND_FILE_DIR                       = '/home/pi/Desktop/test_drum_samples'

SER_PORT                             = 'COM9'

ADDR16_MUSIC_MKR                     = bytearray([0x00,0x01])

#*********************************************************************************************************
#globals
#*********************************************************************************************************
soundFpaths = [None] * SOUND_COUNT
xbee = XBee.XBee(SER_PORT)

#*********************************************************************************************************
#program
#*********************************************************************************************************
frmMain = tk.Tk()
frmMain.title("beat machine")
frmMain.geometry('350x1100')

lblDeviceProfile = Label(frmMain, text = "DEVICE PROFILE", font = ("Bold"))
lblDeviceProfile.grid(column = 0, row = 0, columnspan = 3)

lblDeviceName = Label(frmMain, text = "name", font = ("Bold"))
lblDeviceName.grid(column = 0, row = 1)

lblDeviceNameThis = Label(frmMain, text = "this device")
lblDeviceNameThis.grid(column = 0, row = 2)

lblDeviceNameMusicMkr1 = Label(frmMain, text = "music maker")
lblDeviceNameMusicMkr1.grid(column = 0, row = 3)

lblDeviceConfig = Label(frmMain, text = "config", font = ("Bold"))
lblDeviceConfig.grid(column = 2, row = 1)

lblDeviceConfigThis = Label(frmMain, text = "host")
lblDeviceConfigThis.grid(column = 2, row = 2)

lblDeviceConfigMusicMkr1 = Label(frmMain, text = "beats + pads")
lblDeviceConfigMusicMkr1.grid(column = 2, row = 3)

lblSoundProfile = Label(frmMain, text = "SOUND PROFILE", font = ("Bold"))
lblSoundProfile.grid(column = 0, row = 5, columnspan = 3)

lblSoundNum = Label(frmMain, text = "sound#", font = ("Bold"))
lblSoundNum.grid(column = 0, row = 6)

lblSoundDesc = Label(frmMain, text = "sound", font = ("Bold"))
lblSoundDesc.grid(column = 2, row = 6)

def BrowseSound(idx):
    frmMain.filename = filedialog.askopenfilename(initialdir = SOUND_FILE_DIR, title = "select file")
    soundFpaths[idx] = frmMain.filename
    lblSoundDescVal[idx].config(text = ntpath.basename(soundFpaths[idx]))

btnBrowseSound = [None] * SOUND_COUNT
lblSoundNumVal = [None] * SOUND_COUNT
lblSoundDescVal = [None] * SOUND_COUNT
for soundIdx in range(SOUND_COUNT):
    soundFpaths[soundIdx] = ""
    lblSoundNumVal[soundIdx] = Label(frmMain, text = str(soundIdx + 1))
    lblSoundNumVal[soundIdx].grid(column = 0, row = soundIdx + 7)
    btnBrowseSound[soundIdx] = Button(frmMain, text = "browse...", command = lambda idx = soundIdx: BrowseSound(idx))
    btnBrowseSound[soundIdx].grid(column = 1, row = soundIdx + 7)
    lblSoundDescVal[soundIdx] = Label(frmMain, text = "sound" + str(soundIdx + 1))
    lblSoundDescVal[soundIdx].grid(column = 2, row = soundIdx + 7)
    
def UpdateSounds(event):
    pyld = ('US' + ',')
    pyld += (str(SOUND_COUNT) + ',')
    pyld += (ntpath.splitext(ntpath.basename(soundFpaths[0]))[0] + ',')
    pyld += (ntpath.splitext(ntpath.basename(soundFpaths[1]))[0] + ',')
    pyld += (ntpath.splitext(ntpath.basename(soundFpaths[2]))[0] + ',')
    pyld += (ntpath.splitext(ntpath.basename(soundFpaths[3]))[0])
    print('sending message:' + pyld)
    apiFrames = []
    apiFrames.append(xbee.GetApiFrameTxReq(
        0,
        bytearray([0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF]),
        bytearray([0xFF, 0xFF]),
        0,
        XBee.TX_REQ_OPT_DISABLE_ACK,
        bytearray(pyld, 'ascii')))
    xbee.WriteSerRxBuff(apiFrames)
    
btnUpdSounds = Button(frmMain, text = "update sounds", font = ("Bold"))
btnUpdSounds.bind('<Button-1>', UpdateSounds)
btnUpdSounds.grid(column = 1, row = SOUND_COUNT + 7)

lblPadProfile = Label(frmMain, text = "PAD PROFILE", font = ("Bold"))
lblPadProfile.grid(column = 0, row = SOUND_COUNT + 8, columnspan = 3)

lblPadNum = Label(frmMain, text = "pad#", font = ("Bold"))
lblPadNum.grid(column = 0, row = SOUND_COUNT + 9)

lblPadSoundDesc = Label(frmMain, text = "sound", font = ("Bold"))
lblPadSoundDesc.grid(column = 2, row = SOUND_COUNT + 9)

lblPadNumVal = [None] * PAD_COUNT
lblPadSoundVal = [None] * PAD_COUNT
for padIdx in range(PAD_COUNT):
    lblPadNumVal[padIdx] = Label(frmMain, text = str(padIdx + 1))
    lblPadNumVal[padIdx].grid(column = 0, row = SOUND_COUNT + padIdx + 10)
    lblPadSoundVal[padIdx] = Label(frmMain, text = "sound" + str(padIdx + 1))
    lblPadSoundVal[padIdx].grid(column = 2, row = SOUND_COUNT + padIdx + 10)

lblBeatProfile = Label(frmMain, text = "BEAT PROFILE", font = ("Bold"))
lblBeatProfile.grid(column = 0, row = SOUND_COUNT + PAD_COUNT + 11, columnspan = 3)

lblPlaying = Label(frmMain, text = "playing", font = ("Bold"))
lblPlaying.grid(column = 0, row = SOUND_COUNT + PAD_COUNT + 12)

lblPlayingVal = Label(frmMain, text = "false")
lblPlayingVal.grid(column = 2, row = SOUND_COUNT + PAD_COUNT + 12)

lblTempo = Label(frmMain, text = "tempo", font = ("Bold"))
lblTempo.grid(column = 0, row = SOUND_COUNT + PAD_COUNT + 13)

lblTempoVal = Label(frmMain, text = "0bpm")
lblTempoVal.grid(column = 2, row = SOUND_COUNT + PAD_COUNT + 13)

lblBeatCount = Label(frmMain, text = "beat count", font = ("Bold"))
lblBeatCount.grid(column = 0, row = SOUND_COUNT + PAD_COUNT + 14)

lblBeatCountVal = Label(frmMain, text = "0")
lblBeatCountVal.grid(column = 2, row = SOUND_COUNT + PAD_COUNT + 14)

lblBeatNum = Label(frmMain, text = "beat#", font = ("Bold"))
lblBeatNum.grid(column = 0, row = SOUND_COUNT + PAD_COUNT + 15)

lblBeatEn = Label(frmMain, text = "enabled", font = ("Bold"))
lblBeatEn.grid(column = 1, row = SOUND_COUNT + PAD_COUNT + 15)

lblBeatSound = Label(frmMain, text = "sound", font = ("Bold"))
lblBeatSound.grid(column = 2, row = SOUND_COUNT + PAD_COUNT + 15)

lblBeatNumVal = [None] * BEAT_COUNT_MAX
lblBeatEnVal = [None] * BEAT_COUNT_MAX
lblBeatSoundVal = [None] * BEAT_COUNT_MAX
for beatIdx in range(BEAT_COUNT_MAX):
    lblBeatNumVal[beatIdx] = Label(frmMain, text = str(beatIdx + 1))
    lblBeatNumVal[beatIdx].grid(column = 0, row = SOUND_COUNT + PAD_COUNT + beatIdx + 16)
    lblBeatEnVal[beatIdx] = Label(frmMain, text = "yes")
    lblBeatEnVal[beatIdx].grid(column = 1, row = SOUND_COUNT + PAD_COUNT + beatIdx + 16)
    lblBeatSoundVal[beatIdx] = Label(frmMain, text = "sound" + str(beatIdx + 1))
    lblBeatSoundVal[beatIdx].grid(column = 2, row = SOUND_COUNT + PAD_COUNT + beatIdx + 16)

def ProcXbeeApiFrame(apiFrame):
    #print('processing api frame:' + xbee.StrApiFrame(apiFrame))
    if apiFrame[3] == XBee.API_FRAME_TYPE_RX_PACK and apiFrame[12:14] == ADDR16_MUSIC_MKR:
        ProcRfData(apiFrame[15:-1])

def ProcRfData(rfData):
    cmd = chr(rfData[0]) + chr(rfData[1])
    rfData = rfData[2:]
    if cmd == "PB":
        print("playing beat...")
        PlayBeat(rfData)
    elif cmd == "SB":
        print("stopping beat...")
        StopBeat()
    elif cmd == "PP":
        print("playing pad...")
        PlayPad(rfData)
    else:
        print("unknown command...")

def PlayBeat(beatData):
    tempoBpm = beatData[0]
    beatCount = beatData[1]
    if beatCount <= BEAT_COUNT_MAX:
        lblPlayingVal.config(text = "true")
        lblTempoVal.config(text = str(tempoBpm))
        lblBeatCountVal.config(text = str(beatCount))
        beatEnMask = (beatData[2] << 8) + beatData[3]
        beatEnBit = 1
        for beatIdx in range(beatCount):
            lblBeatNumVal[beatIdx].config(text = str(beatIdx + 1))
            if (beatEnMask & beatEnBit) > 0:
                lblBeatEnVal[beatIdx].config(text = "yes")
            else:
                lblBeatEnVal[beatIdx].config(text = "no")
            beatEnBit <<= 1
            lblBeatSoundVal[beatIdx].config(text = ntpath.basename(soundFpaths[int(beatData[beatIdx + 4])]))
        for beatIdx in range(BEAT_COUNT_MAX - beatCount):
            lblBeatNumVal[beatCount + beatIdx].config(text = "/")
            lblBeatEnVal[beatCount + beatIdx].config(text = "/")
            lblBeatSoundVal[beatCount + beatIdx].config(text = "/")
        frmMain.update()
        beatDur = (1 / (tempoBpm / 60))
        while xbee.serial.inWaiting() == 0:
            beatIdx = 0
            beatEnBit = 1
            while (xbee.serial.inWaiting() == 0) and (beatIdx < beatCount):
                print("beat" + str(beatIdx + 1) + ":" + ntpath.basename(soundFpaths[int(beatData[beatIdx + 4])]))
                if (beatEnMask & beatEnBit) > 0:                    
                    pygame.mixer.music.load(soundFpaths[int(beatData[beatIdx + 4])])
                    pygame.mixer.music.play()
                    time.sleep(beatDur)
                    pygame.mixer.music.stop()
                else:
                    time.sleep(beatDur)
                beatIdx += 1
                beatEnBit <<= 1
                
def StopBeat():
    lblPlayingVal.config(text = "false")

def PlayPad(padData):
    padCount = padData[0]
    padIdx = padData[1]
    soundIdx = padData[2]
    print("pad" + str(padIdx + 1) + ":" + ntpath.basename(soundFpaths[soundIdx]))
    if padIdx < PAD_COUNT:
        lblPadSoundVal[padIdx].config(text = ntpath.basename(soundFpaths[soundIdx]))
        pygame.mixer.music.load(soundFpaths[soundIdx])
        pygame.mixer.music.play()
        
# initialization
pygame.mixer.init()

# main loop
while True:
    frmMain.update()
    apiFrames = xbee.ReadSerTxBuff()
    for apiFrame in apiFrames:
        ProcXbeeApiFrame(apiFrame)
    time.sleep(0.25)