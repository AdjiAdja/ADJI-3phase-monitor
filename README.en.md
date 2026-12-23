<p align="center"><img src="docs/img/banner.png" alt="Arci Instruments Fieldline PM3-150" width="100%"></p>

<p align="center"><a href="README.md">Bahasa Indonesia</a> · <b>English</b></p>

**Arci Instruments Fieldline PM3-150** is a 220/380 V three-phase power monitor rated for **150 A per phase**, from schematic and PCB to firmware. One ESP32-C3 reads three PZEM-004T modules, shows the data on an OLED and a local web page, and publishes it over MQTT.

<p align="center"><img src="docs/img/board-3d.gif" alt="Fieldline PM3-150 Rev B board rotating" width="720"></p>

> [!CAUTION]
> This project handles 220/380 V mains. HW Rev B is a prototype that has **not been physically tested**. It is not a protection device or a billing meter.

## Features

- **Per phase and total:** voltage, current, power, energy, frequency and power factor.
- **Alarms:** lost phase, voltage out of range and overload, raised after about 6 seconds.
- **Energy never runs backwards:** the count survives PZEM register rollover and power cuts.
- **Browser setup:** WiFi, MQTT, CT factor, alarm limits and PZEM addresses, with no reflashing.
- **Unique password per device:** there is no default password.
- **Isolation on the PCB:** at least 8 mm between the mains and 5 V sides.

## How 150 A fits a 100 A sensor

A 200/5 A current transformer divides the current by 40. Its secondary wire passes 4 times through the PZEM's own CT, which gives a final factor of 10. A 150 A load reads as 15 A, and load current never crosses the board.

## Quick start

```bash
cd firmware
pip install platformio
pio run -t upload
```

Join the `ADJI-<device-id>` WiFi network (the password appears on the OLED) and open `http://192.168.4.1`.

## Repository

| Folder | Contents |
| --- | --- |
| [`hardware`](hardware) | KiCad project, Gerbers, schematic PDF and BOM |
| [`firmware`](firmware) | PlatformIO firmware and host-side logic tests |
| [`docs`](docs) | Installation, MQTT format, PRD and an interactive 3D model (in Indonesian) |

## Status

Done: schematic (ERC 0 errors), 2-layer PCB Rev B (0.55 mm clearance, 0.8 mm minimum drill, 0 DRC violations), firmware 0.1.1 (compiles, 25 logic checks pass). A two-page [datasheet](docs/datasheet-PM3-150.pdf) is in `docs`.

Next: assembly and 5 V bring-up, mains testing and calibration, Grafana dashboard, RS485 Modbus RTU, OTA updates and MQTT over TLS.

Component shapes in the 3D images are illustrative. Component positions, traces and board size come from the KiCad files.

## License

Firmware is under [MIT](firmware/LICENSE). Hardware design and documentation are under [CERN-OHL-P-2.0](hardware/LICENSE). The ADJI name and logo are not included, see [LICENSE.md](LICENSE.md).
