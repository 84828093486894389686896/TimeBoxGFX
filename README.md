# TimeboxGFX
this communicates with the Divoom LED Board on the TimeBox EVO using UART (230400 baud). graphics are rendered by Adafruit_GFX.
go to releases to find the timeboxgfx library, named TimeboxGFX.zip.

i added the bin file and initial timebox drivers to the main bcuz yes (idk maybe it would be useful to someone)
keep in mind this is not affiliated with divoom, this was reversed engineered from firmware in my own board

the board needs 5v, however input is strictly 3.3v, since the chip (GD32F130F4P6) uses a ~3v logic level. it recieves serial data from a host and displays it on the leds. connect 5v (pin 1 on the jst) and gnd (pin 6 on the jst) to the host, then connect the tx pin to pa10 (pin 4 on the jst).
