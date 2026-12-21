# WakeLAN for NodeMCU ESP8266

Telegram control while away and a local Web UI or HTTP API for managing Wake-on-LAN devices. The interface defaults to English and also supports Vietnamese. HTML, CSS, and JavaScript are embedded in the firmware at build time. See [API.md](API.md) for endpoint details.

![WakeLAN Web UI](docs/web-ui.png)

## Requirements

- NodeMCU 1.0 ESP-12E/12F with 4 MB flash, an always-on USB power supply, and 2.4 GHz Wi-Fi.
- A target PC connected over Ethernet. Enable Wake-on-LAN in BIOS/UEFI and Wake on Magic Packet in the Ethernet adapter driver. Hardware may support waking only from sleep. If Windows does not wake from shutdown, check Fast Startup and whether the adapter remains powered.
- Use the Ethernet adapter MAC address and reserve the PC's IP address on your router. Allow ping from the ESP if you want status checks. Ensure the router forwards broadcasts between Wi-Fi and Ethernet on the same subnet, and disable client isolation for the setup network.
- Use the device on a trusted local network. Do not forward port 80 or UDP port 9 to the Internet. Local HTTP does not encrypt credentials or sessions. Wi-Fi credentials, bot token, and device password are stored in flash, so protect physical access.

## Firmware download

[Download WakeLAN v1.0.1 for NodeMCU ESP8266](https://github.com/TMT4869/esp8266-WOL/releases/download/v1.0.1/WakeLAN-nodemcuv2.bin) · [Release notes and checksums](https://github.com/TMT4869/esp8266-WOL/releases/tag/v1.0.1)

For a NodeMCU 1.0 ESP-12E/12F with 4 MB flash, write the image at offset `0x0` with esptool. Replace `COM7` with your board's serial port.

```powershell
py -m pip install esptool==4.11.0
py -m esptool --chip esp8266 --port COM7 write_flash --flash_mode dio --flash_freq 40m --flash_size 4MB 0x0 WakeLAN-nodemcuv2.bin
```

For firmware updates, write the image without performing a full flash erase to keep the existing LittleFS configuration. Open the serial monitor at 115200 baud and follow the first-time setup steps below if the board is new.

## Build and flash

Install PlatformIO Core or the PlatformIO VS Code extension. From PowerShell in the project directory, create the environment and build the firmware:

```powershell
py -m venv .venv
.\.venv\Scripts\python.exe -m pip install platformio==6.2.0
$env:PLATFORMIO_CORE_DIR = "$PWD\.pio-core"
.\.venv\Scripts\pio.exe run
.\.venv\Scripts\pio.exe device list
.\.venv\Scripts\pio.exe run -t upload --upload-port COM7
.\.venv\Scripts\pio.exe device monitor --port COM7 --baud 115200
```

Replace `COM7` with the port shown for your board. The firmware image is `.pio/build/nodemcuv2/firmware.bin`. A filesystem upload is not required. `scripts/roots.py` embeds CA certificates from the PlatformIO certifi package. LittleFS is formatted on first boot only when the partition is blank. If the serial monitor reports `Configuration unavailable`, check the flash layout and back up data before taking recovery steps.

## First-time Web UI setup

1. Open the serial monitor at 115200 baud and note the generated device password. Connect to the `ESP-WOL-Setup` Wi-Fi network using that password, then open `http://192.168.4.1/`.
2. Sign in with the same password. Go to **Settings → Wi-Fi → Edit**, enter your 2.4 GHz network name and password, then select **Connect to Wi-Fi**. The ESP8266 tests the connection before saving it.
3. After it connects, reconnect your phone or computer to your home Wi-Fi and open `http://wakelan.local/`. If mDNS is unavailable, use the LAN address printed by the serial monitor or shown by your router.
4. Open **Devices → Add device** and enter a name, IP address, and Ethernet MAC address. Select **Wake** to send a wake packet or **Check** to ping the PC. A device that does not reply to ping may still be powered on.
5. Settings let you change the hostname, device password, and Telegram configuration.

## Telegram setup

Create a private bot with `/newbot` in [@BotFather](https://t.me/BotFather). In a private chat with the bot, send `/start`. Before configuring the firmware, retrieve your numeric Telegram user ID with PowerShell:

```powershell
$token = Read-Host 'Telegram bot token' -MaskInput
$pending = Invoke-RestMethod "https://api.telegram.org/bot$token/getUpdates"
$pending.result.message | Select-Object text,from
$uid = Read-Host 'Your numeric Telegram user ID'
Invoke-WakeLan telegram @{token=$token;userId=$uid;language='en'}
Remove-Variable token
```

For the API method, first connect to the device and define the `Invoke-WakeLan` helper shown in the API section below. Alternatively, configure the token, user ID, and language under **Settings → Telegram Bot** in the Web UI. Keep the token private. Do not use the bot with another polling client or webhook. The bot needs DNS, NTP time, and HTTPS access. Send `/devices`, choose a device, then choose **Wake up** or **Check**. The bot supports up to 10 devices. Send `/language` to choose English or Vietnamese. `/start` and `/help` also open the device menu. Only the configured Telegram user in a private chat can control the device.

## HTTP API setup

The API is available at `http://192.168.4.1` while connected to the setup AP, or at `http://wakelan.local` on the LAN. Use PowerShell 7. Log in, then configure Wi-Fi in the same session. Password input is hidden:

```powershell
$base = 'http://192.168.4.1'
function Connect-WakeLan {
    $body = @{password=(Read-Host 'Device password' -MaskInput)} | ConvertTo-Json
    $login = Invoke-RestMethod "$base/api/login" -Method Post -ContentType 'application/json' -Body $body
    $script:wakeHeaders = @{Authorization="Bearer $($login.session)"}
}
function Invoke-WakeLan([string]$Route, [hashtable]$Data) {
    $body = [Text.Encoding]::UTF8.GetBytes(($Data | ConvertTo-Json -Compress))
    Invoke-RestMethod "$base/api/$Route" -Headers $wakeHeaders -Method Post -ContentType 'application/json' -Body $body
}
function Get-WakeLanState {
    Invoke-RestMethod "$base/api/state" -Headers $wakeHeaders
}
Connect-WakeLan
Invoke-WakeLan wifi @{ssid=(Read-Host 'Home SSID'); password=(Read-Host 'Home Wi-Fi password' -MaskInput)}
```

After Wi-Fi is saved, the setup AP closes about 10 seconds later. If the connection attempt fails within 25 seconds, the previous settings are retained. Reconnect to the home network and use the new device address. To add a device and wake it:

```powershell
$base = 'http://wakelan.local'
Get-WakeLanState
$pc = Invoke-WakeLan device @{name='Studio PC'; ip='192.168.1.24'; mac='02:4A:BC:82:66:01'}
Invoke-WakeLan wake @{id=$pc.id}
(Get-WakeLanState).devices
```

Use the target PC's actual reserved IP and Ethernet MAC. The request sends a real wake packet. See [API.md](API.md) for all routes, response codes, and device status values.

## Wi-Fi and password recovery

- After boot, hold FLASH for 5 seconds to open the setup AP for 10 minutes. Use the current device password. If Wi-Fi has not been configured, the AP stays open. Do not hold FLASH while powering on or resetting the board because it may enter firmware download mode.
- To reset a forgotten password, send `RESET_DEVICE_PASSWORD` followed by LF over USB serial, then press FLASH within 30 seconds. Record the new password and release FLASH to reboot. The new password is used for both AP and admin login. Existing home Wi-Fi, Telegram, and device entries are preserved.
- After changing the hostname, use the new name with `.local` or the router-assigned IP. Telegram does not depend on mDNS.

## License

Licensed under [PolyForm Noncommercial 1.0.0](LICENSE). Commercial use requires prior written permission from [TMT4869](https://github.com/TMT4869).
