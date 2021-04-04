xbeeWirelessBeatMachine
======================

A drum beat machine that uses Teensy 4.1, Raspberry Pi 4 (B), and XBee Series 3 wireless communication modules.

Features
--------

* XBee wireless communication
* Programmable 4/8/12/16-beat drum loops with user-assigned sound samples
* Finger drumming via 4 pushbuttons
* Teensy 4.1 for beat programming
* Raspberry Pi for selecting sound samples and playing beats via heaphones

Hardware
--------
[Teensy 4.1](https://www.pjrc.com/store/teensy41.html)

[Raspberry Pi 4](https://www.raspberrypi.org/products/raspberry-pi-4-model-b/)

[XBee 3](https://www.digi.com/products/embedded-systems/digi-xbee/rf-modules/2-4-ghz-rf-modules/xbee3-zigbee-3)

[XBee Explorer Regulated](https://www.sparkfun.com/products/11373)

[XBee USB Adapter](https://www.dfrobot.com/product-588.html)

[2x16 LCD Display](https://www.amazon.ca/DSD-TECH-SH-D1602-Interface-Raspberry/dp/B07T8S3P1M)


![Breadboard](/img/beats_plus_pads_hardware.jpg)

![Schematic](/img/beats_plus_pads_schematic.jpg)

Instructions
------------
### Sample Setup

![Pi Software](/img/host_software.png)

To setup the sound samples, connect the XBee USB adapter board to the raspberry pi via USB or GPIO. Then use the GUI shown above (host.py) to set the configuration settings described below.

**Device Profile:** Shows the configuration of each device in the network.

**Sound Profile:** Used to select the music file for each sound. Press “Update Sounds” once all sound files have been selected 
to update the sounds on all devices in the network.

**Pad Profile:** Displays the sound that has been selected for each finger pad. Updates when a finger pad has been pressed.

**Beat Profile:** Displays the status of the beat machine (playing = true/false), the tempo, beat count, and config for each 
individual beat (enabled = true/false, and sound = sound name). Updates when Play Beat button has been pressed on the beat 
machine.

### Beat Configuration, Playing/Stopping Beats, and Finger Drumming
**Overview:** The LCD menu uses a two-button system for navigation and option selection. One button is used for forward scroll 
and the other button is used as select. Forward scrolling wraps around after all options have been scrolled through. 

**Viewing Sounds:** The “sounds” option is for scrolling through the sounds stored on the device. Press select when finished 
viewing sounds to return to the main menu.

**Setting Sounds for Beat Machine:** The “beats” option is for setting the sound of each individual beat of the beat machine. 
Forward scroll to the “beats” option in the menu, then press select. Use forward scroll to select a beat number. Press select 
to begin scrolling through the available sounds for the selected beat number. Press select to confirm the sound and return to 
the main menu.

**Setting Tempo for Beat Machine:** The “tempo” option is for setting the BPM (beats per minute) of the beat machine. Use the 
forward scroll button to increase the tempo and then press select to confirm and return to main menu.

**Setting Sounds for Finger Pads:** The “pads” option is for setting the sound of each individual pad of the finger pads. The 
procedure for setting the sound for each pad is the same as for setting each beat of the beat machine.

**Config Switch:** The config switch is used to set the beat count for the beat machine. Each individual switch position of the 
DIP package for the different options is as follows. off,off=4-beat machine off,on=8-beat machine on,off=12-beat machine 
on,on=16-beat machine

**Using the Beat Machine:** Two buttons are used to control the beat machine. One button starts the beat and the other stops the 
beat. The beat plays in an indefinite loop. Each beat of the beat machine is represented by one switch in a set of DIP switches. 
Each DIP switch is used to turn sound on or off for that beat number. The tempo setting sets the speed (in BPM) at which the beat 
is played.

**Using the Finger Pads:** One pushbutton is used for each finger pad. When pressed, the sound for that pad is played.
