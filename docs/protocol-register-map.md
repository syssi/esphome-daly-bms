# Daly BMS BLE – Register Map: D2 vs. p81

Both protocols use Modbus function codes 0x03 / 0x06 / 0x10 with 16-bit
big-endian registers. The device address is `0xD2` for the D2 protocol and
`0x81` for p81 (the response comes from `0x51`). Many data points exist in
both protocols, but at **different register addresses**.

## Sources

The tables were checked against these sources:

| Source | Covers | What it provides |
|---|---|---|
| `docs/dalyModbusProtocol.xlsx`, `docs/Modbus protocol.xlsx` | D2 | official (older) D2 register list |
| `docs/pdus/ess-dl-bms-41_260321_0323.txt` | p81 | real frames of an ESS-DL-BMS, used to check scaling |
| `docs/pdus/daly_bms_blue_series_80_registers.txt` | D2 | real 80-register frames of a blue series BMS |
| esphome-daly-hkms-bms | p81 (RS485) | reference implementation |

All registers are 1 register (16 bit) long unless the *Regs* column says
otherwise. Values are unsigned unless an offset is given.

## Read requests

| Block | D2 | p81 |
|---|---|---|
| Real-time 1 | `D2 03 0000 0041` (0x00–0x40) | `81 03 0000 0041` (0x00–0x40); some clients read only `0040` (0x00–0x3F) |
| Real-time 2 | `D2 03 0041 002E` (0x41–0x6E) | `81 03 0041 003E` (0x41–0x7E) |
| Alarm block | — | `81 03 00A4 000A` (0xA4–0xAD, not decoded) |
| Settings 1 | `D2 03 0080 0050` (0x80–0xCF) | `81 03 0100 0051` (0x100–0x150) |
| Settings 2 | `D2 03 00D0 001E` (0xD0–0xED) | `81 03 0151 0027` (0x151–0x177) |
| Version / SN | (in settings 1) | `81 03 0178 004A` (0x178–0x1C1) |
| Settings 3 | — | `81 03 01C3 0050` (0x1C3–0x212) |
| Settings 4 | — | `81 03 0220 000B` (0x220–0x22A) |
| Settings 5 | — | `81 03 024B 0002`, `81 03 020F 0001` |

---

## Real-time Block 1 – Cells, Temperatures, Voltage, Current, SOC

| Data point | D2 register | p81 register | Offset | Regs | Unit / factor |
|---|---|---|---|---|---|
| Cell voltage 1 … 32 | 0x0000–0x001F | 0x0000–0x001F | — | 1 each | raw · 0.001 → V |
| Cell voltage 33 … 48 | — | 0x0020–0x002F | — | 1 each | raw · 0.001 → V |
| Temperature 1 … 8 | **0x0020–0x0027** | **0x0030–0x0037** | **+0x10** | 1 each | raw − 40 → °C (0 or 255: no sensor) |
| Total voltage | **0x0028** | **0x0038** | **+0x10** | 1 | raw · 0.1 → V |
| Current | **0x0029** | **0x0039** | **+0x10** | 1 | (raw − 30000) · 0.1 → A (negative = discharge) |
| SOC | **0x002A** | **0x003A** | **+0x10** | 1 | raw · 0.1 → % |
| Heartbeat ("life" signal) | — | 0x003B | — | 1 | counter, low byte increments with every poll |
| Cell count | 0x0031 | 0x003C | +0x0B | 1 | |
| Temperature sensor count | 0x0032 | 0x003D | +0x0B | 1 | |
| Max. cell voltage (value) | 0x002B | 0x003E | +0x13 | 1 | raw · 0.001 → V |
| Max. cell voltage (cell no.) | — | 0x003F | — | 1 | 1-based |
| Min. cell voltage (value) | 0x002C | 0x0040 | +0x14 | 1 | raw · 0.001 → V |
| Min. cell voltage (cell no.) | — | 0x0041 | — | 1 | 1-based (p81: first register of RT2) |

> **Why +0x10?** p81 reserves 48 cell slots (0x0000–0x002F), D2 only 32
> (0x0000–0x001F). The 16 extra registers move temperatures, voltage, current
> and SOC by exactly +0x10. After SOC p81 inserts additional fields (heartbeat,
> cell numbers of min/max), so the offset varies from there on.

> **0x003B is not SOH.** The HKMS component names it SOH, but in the ESS-DL-BMS capture the value goes 182, 242, 46,
> 106, … (+60 modulo 256 per poll), so it is a heartbeat counter.

---

## Real-time Block 2 – Status, Capacity, MOSFETs, Temperatures

D2 keeps these fields in the first frame (0x002B–0x0040) and in the second
frame (0x0041–0x006E). p81 reads them as the "RT2" frame (0x0041–0x007E).

| Data point | D2 register | p81 register | Offset | Regs | Unit / factor |
|---|---|---|---|---|---|
| Delta cell voltage (max − min) | 0x0038 | 0x0042 | +0x0A | 1 | raw · 0.001 → V |
| Max. battery temperature (value) | 0x002D | 0x0043 | +0x16 | 1 | raw − 40 → °C |
| Max. battery temperature (sensor no.) | — | 0x0044 | — | 1 | |
| Min. battery temperature (value) | 0x002E | 0x0045 | +0x17 | 1 | raw − 40 → °C |
| Min. battery temperature (sensor no.) | — | 0x0046 | — | 1 | |
| Temperature difference | — | 0x0047 | — | 1 | raw → °C (no offset) |
| Charge / discharge status | **0x002F** | **0x0048** | **+0x19** | 1 | 0 = idle, 1 = charging, 2 = discharging |
| Charger detected | — | 0x0049 | — | 1 | 0 = no, 1 = yes |
| Load detected | — | 0x004A | — | 1 | 0 = no, 1 = yes |
| Remaining capacity | **0x0030** | **0x004B** | **+0x1B** | 1 | raw · 0.1 → Ah |
| Charging cycles | **0x0033** | **0x004C** | **+0x19** | 1 | |
| Balancer state | **0x0034** | **0x004D** | **+0x19** | 1 | D2: 0 = off, 1 = on; p81: 0 = off, 1 = passive, 2 = active |
| Active balancer flag | 0x003F | — | — | 1 | D2 only: 1 = active balancing; "reserved" in the D2 spec |
| Balance current | **0x0040** | **0x004E** | **+0x0E** | 1 | (raw − 30000) · 0.001 → A |
| Cell balancing bitmask 1–16 | 0x0041 (see note) | 0x004F | — | 1 | bit n = cell n+1 |
| Cell balancing bitmask 17–32 | — | 0x0050 | — | 1 | |
| Cell balancing bitmask 33–48 | — | 0x0051 | — | 1 | |
| Charging MOSFET | **0x0035** | **0x0052** | **+0x1D** | 1 | 0 = off, 1 = on |
| Discharging MOSFET | **0x0036** | **0x0053** | **+0x1D** | 1 | 0 = off, 1 = on |
| Pre-charge MOSFET | — | 0x0054 | — | 1 | 0 = off, 1 = on |
| Heating MOSFET | 0x0064 | 0x0055 | −0x0F | 1 | 0 = off, 1 = on |
| Fan MOSFET | — | 0x0056 | — | 1 | 0 = off, 1 = on |
| Average cell voltage | 0x0037 | 0x0057 | +0x20 | 1 | raw · 0.001 → V |
| Power | 0x0039 | 0x0058 | +0x1F | 1 | raw → W (unsigned) |
| Energy | — | 0x0059 | — | 1 | raw → Wh |
| MOSFET temperature | **0x0042** | **0x005A** | **+0x18** | 1 | raw − 40 → °C |
| Board / ambient temperature | 0x0043 (see note) | **0x005B** | +0x18 | 1 | raw − 40 → °C |
| Remaining mileage | 0x003E | 0x005E | +0x20 | 1 | raw · 0.1 → km |
| Fault status 1–4 | 0x003A–0x003D | 0x0066–0x0069 | +0x2C | 4 | bitmask, same alarms in both protocols, bytes swapped (see note) |
| Serial number (ASCII) | 0x0057–0x0062 | 0x018D–0x019A | — | 12 / 14 | ASCII, 0x00 = padding |

> **D2 0x003E / 0x003F are not cell balancing bitmasks.** The D2 spec defines
> 0x003E as remaining mileage (0.1 km). 0x003F is "reserved" in the spec and is
> used as an "active balancer" flag. D2 0x0041 corresponds to p81 0x0051
> ("balancing position") and is therefore the most likely D2 balancing bitmask, but no capture with active balancing
> confirms this yet.

> **Fault status byte order.** D2 and p81 use the same alarm bits, but in
> opposite bytes: on D2 (0x003A) the cell/total voltage
> alarms are in the low byte and the temperature alarms in the high byte; on
> p81 (0x0066) it is the other way round. The same applies to fault status 3.

> **D2 0x0043** is "reserved" in the D2 spec. The
> component reads it as board temperature; with no sensor attached it is 0.

---

## p81-only Real-time Registers

| Register | Data point | Regs | Unit / factor |
|---|---|---|---|
| 0x005C | Heating temperature | 1 | raw − 40 → °C |
| 0x005D | Heating current | 1 | raw ("A/bit") |
| 0x005F | Current limiting state | 1 | 0 = limiting on, 1 = limiting off |
| 0x0060 | Current limit value | 1 | (raw − 30000) · 0.1 → A |
| 0x0061–0x0063 | RTC | 3 | bytes YY MM / DD hh / mm ss |
| 0x0064 | Remaining charging time | 1 | raw · 0.1 → min |
| 0x0065 | DI / DO state | 1 | high byte = DI, low byte = DO |
| 0x006A | Standby sampling current | 1 | (raw − 30000) · 0.1 → A |
| 0x006B | Wake-up source | 1 | 0 = key, 1 = button, 2 = RS485, 3 = CAN, 4 = current, 5 = Bluetooth |
| 0x006C | RSOC | 1 | raw · 0.1 → % |
| 0x006D–0x0073 | New fault codes 0/1 … 12/13 | 7 | bitmask, one register per pair of fault codes |
| 0x0074 | Sampling current | 1 | (raw − 30000) · 0.1 → A |
| 0x0075 | Sampling current coefficient | 1 | raw · 0.001 |
| 0x0076 | Sampling current offset | 1 | raw · 0.1 → A |
| 0x0077 | Sampling current AD value | 1 | raw |
| 0x0078 | PWM1 duty cycle | 1 | raw · 0.1 → % |
| 0x0079 | PWM1 voltage | 1 | raw |
| 0x007A–0x007B | Bluetooth firmware version | 2 | |
| 0x007C | Current limit NTC temperature | 1 | raw → °C |
| 0x007E | Communication interface type | 1 | |
| 0x007F | Switch module control logic | 1 | |
| 0x00A4–0x00AD | Alarm block | 10 | meaning not decoded |

---

## Settings Registers

The p81 settings block is **not** the D2 block at another base address: its
layout differs. The p81 values below come from the settings frames of an
ESS-DL-BMS (`docs/pdus/ess-dl-bms-41_260321_0323.txt`). The D2 → p81
assignment lists the p81 register that holds the same setting.

| Data point | D2 register | p81 register | Regs D2 / p81 | Unit / factor | Value in the p81 capture |
|---|---|---|---|---|---|
| Rated capacity | 0x0080 | 0x0109–0x010A | 1 / 2 | D2: raw · 0.1 → Ah; p81: 32 bit, raw · 0.001 → Ah | 314000 → 314 Ah |
| Cell reference voltage | 0x0081 | 0x0114 | 1 / 1 | mV | 3200 mV |
| Acquisition board count | 0x0082 | 0x0102 | 1 / 1 | | 1 |
| Board 1 / 2 / 3 cell count | 0x0083–0x0085 | 0x0103–0x0105 | 3 / 3 | | 16 / 0 / 0 |
| Board 1 / 2 / 3 temperature sensor count | 0x0086–0x0088 | 0x0106–0x0108 | 3 / 3 | | 4 / 0 / 0 |
| Battery type | 0x0089 | 0x0113 | 1 / 1 | 0 = LFP, 1 = NMC, 2 = LTO, 3 = sodium-ion (p81 only) | 0 |
| Sleep wait time | 0x008A | 0x0115 | 1 / 1 | s | 0xFFFF |
| Balancer activation voltage | 0x00A3 | 0x011A | 1 / 1 | mV | 3400 mV |
| Balancer voltage difference | 0x00A4 | 0x011B | 1 / 1 | mV | 20 mV |
| Charging MOS switch | 0x00A5 | 0x0121 | 1 / 1 | 0 = off, 1 = on | 1 |
| Discharging MOS switch | 0x00A6 | 0x0122 | 1 / 1 | 0 = off, 1 = on | 1 |
| SOC setting | 0x00A7 | 0x0116 | 1 / 1 | raw · 0.1 → % | 834 → 83.4 % |
| MOS temperature protection | 0x00A8 | — | 1 / — | raw − 40 → °C | (p81: see MOS thresholds 0x0166 ff.) |
| Software version (ASCII) | 0x00A9–0x00B0 | 0x0178–0x017E | 8 / 7 | ASCII | "41_260321_0323" |
| Hardware version (ASCII) | 0x00B1–0x00B8 | 0x017F–0x0185 | 8 / 7 | ASCII | "ESS-DL-BMS" |
| Machine / battery code (ASCII) | 0x00B9–0x00C8 | 0x019B–0x01AA | 16 / 16 | ASCII | |
| Parameter password (ASCII) | 0x00C9–0x00CB | 0x0126–0x0128 | 3 / 3 | ASCII | "123456" |
| Production date | 0x00CC–0x00CD | 0x0129–0x012A | 2 / 2 | bytes YY MM DD 00 | |
| Battery string count | 0x00CE | 0x0101 | 1 / 1 | | 16 |
| Balance switch | 0x00CF | 0x0119 | 1 / 1 | 0 = off, 1 = on | 1 |
| Active balance current | 0x00D0 | 0x011C | 1 / 1 | raw · 0.1 → A | 20 → 2.0 A |
| Communication method | 0x00D1 | 0x012B | 1 / 1 | enum (RS485, CAN) | 1 |
| Inverter manufacturer | 0x00D2 | 0x012C | 1 / 1 | enum (protocol list) | 10 |
| RTC | 0x00D4–0x00D6 | 0x0123–0x0125 | 3 / 3 | bytes YY MM / DD hh / mm ss | |
| Force start switch | 0x00D7 | 0x012E | 1 / 1 | | |
| Heating switch | 0x00D8 | 0x012F | 1 / 1 | | |

> The D2 spec lists 0x00CE–0x00E5 as "IP address". Newer D2 firmware uses 0x00CE–0x00D8 for the fields above instead.

> 0x00A4–0x00AD is an alarm block on p81 devices, so the D2 addresses of the
> MOS switches must not be written there.

### Alarm thresholds

D2 has two levels per alarm and no delay or recovery registers. p81 has three
levels: level 1 and 2 at 0x0130–0x016D, level 3 at 0x01C3–0x01E9. Delays on
p81 are in ms. The values in the last column are from the ESS-DL-BMS capture.

| Alarm | D2 L1 / L2 | p81 L1 / L2 / L2 recovery / L2 delay | p81 L3 / L3 recovery / L3 delay | Unit / factor | Capture (L1 / L2) |
|---|---|---|---|---|---|
| Cell voltage too high | 0x008B / 0x008C | 0x0130 / 0x0131 / 0x0132 / 0x0133 | 0x01C3 / 0x01C4 / 0x01C5 | mV | 3450 / 3550 mV |
| Cell voltage too low | 0x008D / 0x008E | 0x0134 / 0x0135 / 0x0136 / 0x0137 | 0x01C6 / 0x01C7 / 0x01C8 | mV | 2800 / 2700 mV |
| Total voltage too high | 0x008F / 0x0090 | 0x0138 / 0x0139 / 0x013A / 0x013B | 0x01C9 / 0x01CA / 0x01CB | raw · 0.1 → V | 55.2 / 56.2 V |
| Total voltage too low | 0x0091 / 0x0092 | 0x013C / 0x013D / 0x013E / 0x013F | 0x01CC / 0x01CD / 0x01CE | raw · 0.1 → V | 45.6 / 44.0 V |
| Charging current too high | 0x0093 / 0x0094 | 0x0140 / 0x0141 / — / 0x0142 | 0x0143 / — / 0x0144 | (raw − 30000) · 0.1 → A (negative = charging) | −160 / −200 A |
| Discharging current too high | 0x0095 / 0x0096 | 0x0145 / 0x0146 / — / 0x0147 | 0x0148 / — / 0x0149 | (raw − 30000) · 0.1 → A | 160 / 200 A |
| Charging temperature too high | 0x0097 / 0x0098 | 0x014A / 0x014B / 0x014C / 0x014D | 0x01CF / 0x01D0 / 0x01D1 | raw − 40 → °C | 50 / 55 °C |
| Charging temperature too low | 0x0099 / 0x009A | 0x014E / 0x014F / 0x0150 / 0x0151 | 0x01D2 / 0x01D3 / 0x01D4 | raw − 40 → °C | 5 / 0 °C |
| Discharging temperature too high | 0x009B / 0x009C | 0x0152 / 0x0153 / 0x0154 / 0x0155 | 0x01D5 / 0x01D6 / 0x01D7 | raw − 40 → °C | 50 / 55 °C |
| Discharging temperature too low | 0x009D / 0x009E | 0x0156 / 0x0157 / 0x0158 / 0x0159 | 0x01D8 / 0x01D9 / 0x01DA | raw − 40 → °C | −15 / 0 °C |
| Cell voltage difference too high | 0x009F / 0x00A0 | 0x015A / 0x015B / 0x015C / 0x015D | 0x01DB / 0x01DC / 0x01DD | mV | 450 / 500 mV |
| Temperature difference too high | 0x00A1 / 0x00A2 | 0x015E / 0x015F / 0x0160 / 0x0161 | 0x01DE / 0x01DF / 0x01E0 | raw → °C (no offset) | 10 / 15 °C |
| SOC too low | — | 0x0162 / 0x0163 / 0x0164 / 0x0165 | 0x01E1 / 0x01E2 / 0x01E3 | raw · 0.1 → % | 0 / 0 % |
| MOS temperature too high | (0x00A8, one level) | 0x0166 / 0x0167 / 0x0168 / 0x0169 | 0x01E4 / 0x01E5 / 0x01E6 | raw − 40 → °C | 95 / 100 °C |
| Ambient temperature too high | — | 0x016A / 0x016B / 0x016C / 0x016D | 0x01E7 / 0x01E8 / 0x01E9 | raw − 40 → °C | 65 / 70 °C |

### p81-only Settings

| Register | Data point | Regs | Unit / factor |
|---|---|---|---|
| 0x0100 | Sub-board address | 1 | |
| 0x010B–0x010C | Actual capacity | 2 | 32 bit, raw · 0.001 → Ah |
| 0x010D–0x010E | Total charged | 2 | 32 bit, raw · 0.001 → Ah |
| 0x010F–0x0110 | Total discharged | 2 | 32 bit, raw · 0.001 → Ah |
| 0x0111 | Heating start temperature | 1 | raw − 40 → °C |
| 0x0112 | Heating stop temperature | 1 | raw − 40 → °C |
| 0x0117 | SOH setting | 1 | raw · 0.1 → % |
| 0x0118 | SOH attenuation per 100 cycles | 1 | raw |
| 0x011D | Current limit | 1 | raw |
| 0x011E | Current sampling resistor | 1 | raw |
| 0x011F | Zero drift current | 1 | raw · 0.1 → A |
| 0x0120 | Key logic | 1 | enum (disabled, discharge + sleep, discharge, charge/discharge, charge/discharge + sleep) |
| 0x012D | UART baud rate | 1 | enum |
| 0x016E | Short circuit current | 1 | raw → A |
| 0x016F | Short circuit delay | 1 | raw (unit unknown) |
| 0x0170 | CAN termination resistor | 1 | 0 = off, 1 = on |
| 0x0171 | RS485 termination resistor | 1 | 0 = off, 1 = on |
| 0x0172 | Buzzer / light alarm | 1 | 0 = off, 1 = on |
| 0x0173 | SOC calibration current | 1 | raw · 0.1 → A |
| 0x0174 | Device type | 1 | |
| 0x0176 | Current sampling mode | 1 | enum (VADC, CADC) |
| 0x0177 | Hardware short circuit protection | 1 | 0 = off, 1 = on |
| 0x0186–0x018C | Platform version | 7 | ASCII |
| 0x01AB–0x01C2 | IP address | 24 | ASCII |
| 0x01EA–0x01F0 | Sub-board software version | 7 | ASCII |
| 0x01F1–0x01F4 | Sub-board hardware version | 4 | ASCII |
| 0x01F5 | Fan start temperature | 1 | raw − 40 → °C |
| 0x01F6 | Self-consumption current | 1 | raw (unit unclear) |
| 0x01F7 | Manual heating switch | 1 | 0 = off, 1 = on |
| 0x01F8 | Manual fan switch | 1 | 0 = off, 1 = on |
| 0x01F9 | Pre-charge function | 1 | 0 = off, 1 = on |
| 0x01FA | Active balance module | 1 | 0 = off, 1 = on |
| 0x01FB | Balance cut-off voltage | 1 | mV |
| 0x01FC | Balance box print version switch | 1 | |
| 0x01FD | External current limit module | 1 | enum |
| 0x01FE | Tieta protocol | 1 | enum |
| 0x01FF | Tiecheng protocol | 1 | enum |
| 0x0200–0x0202 | MAC address | 3 | |
| 0x0203–0x020C | BLE module name | 10 | ASCII |
| 0x020F | Capacity learning switch | 1 | |
| 0x0220 | One-wire protocol | 1 | enum |
| 0x0221 | Scheduled heating duration | 1 | s |
| 0x0222–0x0224 | Scheduled heating start time | 3 | bytes YY MM / DD hh / mm ss |
| 0x0225 | Scheduled heating enabled | 1 | |
| 0x0226 | Golf cart / third-party protocol | 1 | enum |
| 0x0227 | SOC calibration 0 % voltage | 1 | mV |
| 0x0228 | SOC calibration 0 % delay | 1 | ms |
| 0x0229 | SOC calibration 100 % voltage | 1 | mV |
| 0x022A | SOC calibration 100 % delay | 1 | ms |
| 0x024B | NTC switch | 1 | |

---

## Other Commands

| Command | D2 address | p81 address | Registers | Value |
|---|---|---|---|---|
| Balancer switch (read / write) | 0x00CF | 0x0119 (settings block) | 1 | 0 = off, 1 = on |
| Firmware / hardware version (read) | 0x00A9 | 0x0178 | 32 (D2) / 74 (p81) | |
| Password (read, D2) | 0x00C9 | 0x0126 | 3 | ASCII |
| Restart | 0x00F0 | 0x00F0 | 1 | 0x0000 |
| Shutdown / sleep | 0x00F1 | 0x00F1 | 1 | 1 |
| Reset current to zero | 0x00F2 | 0x00F2 | 1 | 1 |
| Reset (D2) / current calibration value (p81) | 0x00F3 | 0x00F3 | 1 | p81: offset 30000 (30000 = 0 A) |
| Transport mode (p81) | — | 0x00FE | 1 | 1 |
| Aging mode (p81) | — | 0x00FD | 1 | unverified |
| Clear local data (p81) | — | 0x00FF | 1 | unverified |

> To reset the current on p81 devices, write 0x00F2 = 1 and 0x00F3 = 30000
> (0 A), either in one frame (`81 10 00 F2 00 02 04 00 01 75 30 …`) or as two
> single register writes. 0x00F2 = 2 together with a calibration value in
> 0x00F3 calibrates the current.

> Reading 0x00CF on a p81 device returns 0xFFFF: the register isn't
> implemented there.

---

## Summary

| Section | Offset D2 → p81 | Reason |
|---|---|---|
| Cells (0x0000–) | — | same base address, p81 has more slots |
| Temperatures, voltage, current, SOC | **+0x10** | 16 extra cell slots in p81 |
| Min/max values, status, capacity, MOSFETs | variable (+0x0A … +0x20) | p81 inserts additional fields |
| Fault status 1–4 | +0x2C | 0x3A–0x3D → 0x66–0x69 |
| Settings | no constant offset | different base address and layout |
| Alarm thresholds | no constant offset | p81 adds recovery values, delays and a third level |
| Balancer switch | 0x00CF → 0x0119 | part of the p81 settings block |
| Restart, shutdown, reset current | 0 | identical |
| Version | different | different address and frame size |

---

## Corrections to the previous version of this document

- p81 real-time block 1 is 0x00–0x40 (65 registers), not 64.
- Added the min. cell voltage (D2 0x2C, p81 0x40) and its cell number (p81 0x41).
- Delta cell voltage exists on p81 at 0x42; it does not need to be calculated.
- Added temperature difference (p81 0x47), charger and load detection (p81 0x49/0x4A), fan MOSFET (p81 0x56) and remaining mileage (D2 0x3E, p81 0x5E).
- D2 0x3E/0x3F are not cell balancing bitmasks: 0x3E is remaining mileage, 0x3F is the active balancer flag. The D2 bitmask is most likely 0x41.
- Heating MOSFET also exists on D2 (0x64).
- p81 alarm flags are fault status 1–4 at 0x66–0x69 (byte order swapped compared with D2) plus the new fault codes at 0x6D–0x73, not 0x6D–0x6E.
- Sleep wait time p81 0x115 is confirmed.
- p81 alarm thresholds start at 0x130 (levels 1 and 2), not at 0x1C3 (only level 3 is there).
- Added length and resolution for every register, the full threshold mapping and the p81-only registers.
- Restart is written with 0x0000, not 1. p81 0xFE is "enter transport mode". 0xFD and 0xFF are unverified.
