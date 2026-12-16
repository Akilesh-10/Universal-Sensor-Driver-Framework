# USDF Desktop Dashboard (add-on)

This dashboard is an optional PC-side visual frontend. It does **not** modify the STM32 firmware, Makefile, sensor drivers, or FreeRTOS project.

## Requirements
- Windows 10/11
- Python 3.10+ (Tkinter included in standard Windows Python)
- CP210x USB-UART adapter connected to STM32 USART3
- Firmware currently configured for USART3 PB10=TX, PB11=RX, 9600 baud, 8N1

## Run
1. Flash and run the existing firmware as usual.
2. Close VS Code Serial Monitor (COM ports are generally exclusive; dashboard cannot open COM3 while VS Code owns it).
3. Open PowerShell in this `dashboard` folder.
4. Install dependency:
   `python -m pip install -r requirements.txt`
5. Launch:
   `python usdf_dashboard.py`
6. Select CP210x COM port and 9600 baud, click Connect.
7. Dashboard sends `help`, `sensors`, and `status`; use action buttons or command entry for other supported CLI commands.

## Features
- Connection indicator and port/baud selection
- BMP280 temperature and pressure readouts
- MPU6050 accelerometer readouts
- Sensor registry/health labels
- Quick CLI actions: sensors, status, health, read BMP280, read MPU6050, logger status, help
- UART console and custom command entry

## Notes
- This is a UART CLI dashboard, not a new firmware protocol. It displays parsed readings from existing textual CLI responses.
- Current firmware/CLI reports INA219 as NOT_FOUND if it is not attached.
- If no response appears, press the board RESET button after connecting; verify CP2102 TXD->PB11, RXD->PB10, GND->GND.
- The VS Code Serial Monitor and this app cannot usually use the same COM port simultaneously.
