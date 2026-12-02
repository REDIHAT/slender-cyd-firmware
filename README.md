<p align="center">
  <img src="./media/pictures/redihat_logo.png" alt="REDIHAT LABS" width="240" />
</p>

<h1 align="center">Slender CYD Firmware</h1>

<p align="center">
  <strong>Official Slender CYD Firmware by REDIHAT LABS</strong><br/>
  Built for the 2.8&quot; ESP32 Cheap Yellow Display (<code>ESP32-2432S028</code>) with Slender CYD + E07 PA hardware pinouts, portrait-first UI, red-on-black terminal palette, and all active jamming and MouseJacking features removed.
</p>

<p align="center">
  <a href="https://redihat.github.io/slender-cyd-firmware/"><strong>Open Official Web Flasher (GitHub Pages) &rarr;</strong></a>
</p>

---

## Highlights & Defaults

- **Target Hardware**: 2.8&quot; CYD (`ESP32-2432S028`, 4MB Flash, ILI9341 SPI LCD + XPT2046 resistive touch)
- **Display & Theme Defaults**:
  - **Orientation**: Portrait (`ROTATION=0`, `240x320`)
  - **Color Scheme**: Red text (`#FF0000` / `0xF800`) on pure Black (`#000000` / `0x0000`) background
  - **Brightness**: `100%`
  - **Screen Timeout / Auto-Dim**: Disabled (`dimmerSet = 0`, always on)
  - **Boot Screen**: **Slender CYD by REDIHAT LABS** with embedded REDIHAT LABS boot logo
- **WebUI & Default Credentials**:
  - **Wi-Fi AP**: `SlenderCYD` / `slendercyd`
  - **mDNS URL**: `http://slender.local`
  - **WebUI Login**: `admin` / `slender`
- **No Active Jamming or MouseJack Modules**:
  - All active RF/2.4GHz/BLE/IR/SDR jamming code and menus have been removed (`rf_jammer`, `nrf_jammer`, `nrf_jammer_api`, `ir_jammer`, `sdr`, `nrf_mousejack`, and BLE NRF24 Jam / Jam & Connect).
  - Passive monitoring tools such as `Jam Detect` are retained.
- **Hardware VSPI Coexistence**:
  - SD Card (`CS=5`), CC1101 (`CS=27`), NRF24 (`CSN=26`), and PN532 (`SS=17`) share the ESP32 hardware `VSPI` bus (`SCK=18`, `MISO=19`, `MOSI=23`) with non-clobbering CS parking and hardware SPI transactions for PN532 so SD card access stays reliable.

---

## Pinout (`ESP32-2432S028` — Slender CYD + E07 PA)

| Subsystem | Signal | GPIO | Notes |
| --- | --- | --- | --- |
| **Display (ILI9341, HSPI)** | MISO / MOSI / SCLK | `12` / `13` / `14` | Standard 2.8&quot; CYD display SPI |
| | CS / DC / RST / BL | `15` / `2` / `-1` / `21` | Backlight PWM (`100%` default) |
| **Touch (XPT2046)** | MISO / MOSI / CLK | `39` / `32` / `25` | Dedicated touch SPI |
| | CS / IRQ | `33` / `36` | Portrait calibration supported |
| **Shared VSPI Bus** | SCK / MISO / MOSI | `18` / `19` / `23` | Shared by SD, CC1101, NRF24, PN532 |
| **microSD** | CS | `5` | Hardware VSPI |
| **CC1101 + E07-433M20S PA** | CS | `27` | Default RF module (`CC1101_SPI_MODULE`) |
| | GDO0 (TX) / GDO2 (RX) | `22` / `35` | Shared TX/RX data pins |
| | `TX_EN` / `RX_EN` | `4` / `0` | Automatic PA/LNA switching; `GPIO0` released on power-off |
| **NRF24L01+PA+LNA** | CSN (Default) | `26` | Avoids conflict with CC1101 E07 `TX_EN` (`GPIO4`) |
| | CSN (Alt Preset) | `4` | Selectable via **`Slender Std (CSN=4)`** preset in NRF24 menu |
| | CE / IRQ | `16` / `17` | `syncOtherRadio` disabled on preset switch |
| **PN532 NFC/RFID (SPI)** | SS | `17` | Default RFID module (`PN532_SPI_MODULE`) via hardware VSPI |
| **IR** | TX / RX | `22` / `35` | Configurable in settings |
| **GPS (UART)** | RX / TX | `1` / `3` | `9600` baud default |

> **Note on NRF24 CSN (`GPIO26` vs `GPIO4`)**: When using an E07-433M20S Sub-GHz PA module (`TX_EN=4`), keep NRF24 on the default **`CSN=26`** wiring. For standard non-PA builds where NRF24 CSN is wired to `GPIO4`, choose the **`Slender Std (CSN=4)`** pin preset inside the NRF24 menu (CC1101 PA control automatically skips toggling `GPIO4` when NRF24 owns `CSN=4`).

---

## Flashing Firmware

### Option 1: Browser Web Flasher (Recommended)
Flash straight from Chrome, Edge, or Brave over USB with zero tools installed:
- **Web Flasher**: https://redihat.github.io/slender-cyd-firmware/

### Option 2: `esptool` CLI
A prebuilt merged binary (`bootloader.bin` + `partitions.bin` + `firmware.bin`, ready to flash at address `0x0`) is included in [`firmware/Slender-CYD-2432S028-merged.bin`](./firmware/Slender-CYD-2432S028-merged.bin):

- **Merged binary size**: `3,964,944` bytes (`0x3c8010`)
- **SHA-256**: `8f4669d177f4d82059605c6dfc8153322904ce99d2dca39a0d8a22ac03e24127`

Flash using `esptool` (replace `COMx` or `/dev/ttyUSB0` with your CYD serial port):

```sh
esptool --chip esp32 --port COMx --baud 921600 write_flash 0x0 firmware/Slender-CYD-2432S028-merged.bin
```

---

## Building from Source (PlatformIO)

1. Clone with submodules:

   ```sh
   git clone --recursive https://github.com/REDIHAT/slender-cyd-firmware.git
   cd slender-cyd-firmware
   ```

2. Build the default `Slender-CYD` environment:

   ```sh
   pio run -e Slender-CYD
   ```

   PlatformIO compiles the firmware and generates the merged `0x0` image (`Slender-CYD.bin`).

   > **Windows Note**: If you hit `WindowsLongPathError` during `esp32-arduino-libs` extraction or `SmartRC-CC1101-Driver-Lib` clone, enable `core.longpaths` (or map a short drive letter with `subst`) when building.

---

## Credits & License

- Built on top of [`BruceDevices/firmware`](https://github.com/BruceDevices/firmware) (see [`LICENSE`](./LICENSE) and [`THIRD_PARTY.md`](./THIRD_PARTY.md) for AGPL-3.0 and third-party notices).
- Customized, rebranded, de-jammed, and maintained by **REDIHAT LABS**.

> **Disclaimer**: Provided for authorized security research, education, and hardware testing only. Comply with all local laws and regulations.
