# Raspberry Pi Pico - BadUSB

## Concept
The concept of a BadUSB refers to a device, preferably mimicing a normal looking USB drive, however the computer will not recognize it as a storge device, but as a HID (Human Interface Device).

This means the attacker will be able to quickly deploy attacks, known as payloads. These payloads contain scripts which will be written at way faster speeds than any human could write them, giving the attacker the opportunity to quickly run the malicious scripts, avoiding detection.

## What I've used

For this project I used a Raspberry Pi Pico, which was flashed using this https://github.com/kacperbartocha/pico-badusb. This will make the computer detect the Pico as a HID. Affter flashing the memory, the payload.dd will be run uppon connecting the Pico via USB.

Payloads are writte using Ducky Script, which is both easy to use and is also developed by RuberDucky which is the producer of the actual BadUSB.

## Process and Payload

I have adjusted timings and written a script which attack Windows 10/11. The attack is simple and inoffensive, however much more malicious attacks are possible using the setup I created, such as disabling Windows Defender, or even reverse shell scripts.

My payload simply turns the volume of the victim computer to 100% and opens CMD and writes a script to periodically open a YouTube video at max volume.

## Development

During the development it is possible to avoid automatically executing the payload by using a jumper cable between pin 7 and ground GND.

![tinker](at_tinker.png)

The pins can be observed better in the following image:

![pico](at_pico.png)

