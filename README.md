# TimeboxGFX
this communicates with the Divoom LED Board on the TimeBox EVO using UART (230400 baud). graphics are rendered by Adafruit_GFX.
go to releases to find the timeboxgfx library, named TimeboxGFX.zip.

i added the bin file and initial timebox drivers to the main bcuz yes (idk maybe it would be useful to someone)

the board needs 5v, however input is strictly 3.3v, since the chip (GD32F130F4P6) uses a 3.3v logic level. i recommend using a 3.3v board like an esp32, rp2040, etc. it receives serial data from a host and displays it on the leds. connect 5v (pin 1 on the jst) and gnd (pin 6 on the jst) to the host, then connect the host's tx pin to pa10 (pin 4 on the jst).

running on esp32:

<img width="332" height="262" alt="photo" src="https://github.com/user-attachments/assets/dcbbe498-12fd-4dc5-8242-5382e86ee8a4" />

**DISCLAIMER**

keep in mind this is not affiliated with divoom, this was reversed engineered from firmware in my own board. use at your own risk.
this was only tested on an esp32, i dont have any other boards to test.
