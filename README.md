# Arduino Vault

## Concept
My project is a small vault, about the size of a shoebox, that you could keep under your bed or in a closet to protect valuables. You unlock it with a 4-digit code on an IR remote. Light inside the box shows if the lid was opened, a tilt switch notices if the box is lifted or shaken, and an ultrasonic sensor notices someone standing close to it. If something is wrong the buzzer goes off, and the dashboard shows the alarms, trends and how many times it happened, so the owner can see what went on while they were away. The servo works as the lock.

## Tier
**Tier 2**

### Tier 1
- [x] Clear concept
- [x] 2+ sensors: LDR, tilt switch, ultrasonic
- [x] Outputs/actuators that react to the data: buzzer, servo, LCD
- [x] Arduino sends data over serial
- [x] Node-RED checks every line with a regex, bad lines are dropped
- [x] Dashboard with a live chart, gauges and status
- [x] 2+ live statistics: min, max and average of the last 50 light readings
- [x] Threshold alert: notification when the alarm starts
- [x] Raw value (0-1023) next to the converted value (%)
- [x] Commented Arduino code split into functions

### Tier 2
- [x] 3+ inputs, one we didn't use in class: IR remote, tilt switch, ultrasonic, LDR
- [x] 2+ dashboard controls: lock button, unlock button, threshold slider
- [x] Threshold adjustable from the dashboard
- [x] Richer statistics: trend arrow, alarm event counter, time of last alarm, reset button
- [x] 3 dashboard tabs: Live, Statistics, Settings
- [x] Own HTML/CSS in a template node: a vault card that turns red, green or orange

## Live statistics and why they are useful
- **Min / max / average (last 50 readings, about 10 seconds):** a steady average means nothing is happening. If min and max are far apart, the light changed, which means the lid was probably opened.
- **Trend arrow:** shows if the light is going up, down or staying the same, so I can see something is changing before it crosses the threshold.
- **Alarm events and time of last alarm:** tells the owner how often something happened and when.
- **Raw vs converted:** the Arduino ADC is 10-bit, so 0-5 V becomes 0-1023. I convert it to a percentage with raw / 1023 × 100.

## How the data travels
The Arduino sends one line every 200 ms:

`D:34;L:460;T:0;S:LOCKED;F:0;A:0`

| Key | Meaning |
|---|---|
| D | distance in cm (0 = no echo) |
| L | light, raw 0-1023 |
| T | tilt switch (1 = triggered) |
| S | LOCKED, OPEN or LOCKOUT |
| F | failed code attempts |
| A | alarm active (0 or 1) |

Node-RED sends commands back, each ending with a newline:

| Command | What it does |
|---|---|
| `CMD:LOCK` | locks the vault |
| `CMD:UNLOCK` | unlocks the vault |
| `CMD:THR:<number>` | changes the light alarm threshold |
| `CMD:CODE:<digits>` | changes the code |

## Hardware and pins
Arduino UNO, breadboard, LDR + 10k resistor, tilt switch, HC-SR04, IR receiver + remote, SG90 servo, active buzzer, LCD1602.

IR on pin 2, tilt on 3, ultrasonic Trig 4 and Echo 5, buzzer 6, LCD on 7, 8 and 10-13, servo on 9, LDR on A0.

Wiring diagram and photos are in `/docs`.

## How to run it
1. Install the Arduino IDE and the **IRremote** library (4.x). Servo and LiquidCrystal are already included.
2. Open `arduino/vault_fs/vault_fs.ino`, choose Arduino Uno and your port, and upload.
3. Close the Serial Monitor, because Node-RED needs the port.
4. Install Node-RED with these extra nodes: `node-red-dashboard` and `node-red-node-serialport`.
5. Import `node-red/flows.json`, set your COM port in the serial node (mine is COM7, 9600 baud) and press Deploy.
6. Go to `http://localhost:1880/ui`.
7. The default code is 1234.

## Process and reflection
I started the project late, around 6 December, so I didn't follow the 5-week plan. I tested each part on its own first (LED, buzzer, LDR, tilt, ultrasonic, servo, IR, LCD), and then put everything into one sketch. After that I built the Node-RED flow in steps: reading the serial data, checking it with a regex, the dashboard, statistics, controls and the extra tabs.

The biggest problem was the LCD. It stayed plain blue without any text, because I hadn't connected the contrast pin (V0), and the potentiometer I tried had come apart and was unreliable. I removed it and connected V0 to GND, which gives full contrast. Later the LCD also stayed blank in the full sketch, because the IR library blinks pin 13, which my LCD uses, and because I cleared the screen too often. Turning off the IR LED feedback and rewriting the screen without clearing it fixed that. Another problem was that the buzzer started screaming and wouldn't stop, even when I covered the LDR or unlocked the vault. At first I thought something was broken, but it was my own mistake: I had put the threshold slider on 0, so the alarm treated every light reading as "too bright". I fixed it by moving the slider back to about 300. It taught me that a setting you can change from the dashboard can also be set to a value that breaks the system.

Next time I would limit the slider to a sensible range from the start (for example 50 to 1000), so one wrong value can't make the alarm useless. I would also start earlier and commit after every working step instead of testing everything first.

I learned to build and test one part at a time instead of wiring everything at once, because then I always knew which part caused a problem. I also learned that data has to be checked before you use it (the regex in Node-RED), and that a lot of "broken" hardware turns out to be a wiring mistake or a wrong setting.

## Sources and tools used
- Elegoo starter kit tutorials, the Arduino reference and the Node-RED documentation
- Claude for step-by-step help with wiring, debugging, and drafts of the Arduino sketch and the Node-RED function nodes. I tested everything on my own hardware and I can explain and change it.
