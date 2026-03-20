"""
Windows <-> ESP32 Keyboard layout sync over BLE.

Connects to an already paired device via WinRT API
(works alongside HID without disconnecting the keyboard).

- Sends Windows layout changes to the keyboard (write)
- Receives layout changes from the keyboard (notify)
- System tray icon for status and exit

Requirements: pip install bleak pystray pillow
"""

import asyncio
import ctypes
import os
import sys
import struct
import threading
import uuid
import winreg

from PIL import Image, ImageDraw, ImageFont
import pystray

from winrt.windows.devices.bluetooth import BluetoothLEDevice, BluetoothCacheMode
from winrt.windows.devices.bluetooth.genericattributeprofile import (
    GattCharacteristicProperties,
    GattClientCharacteristicConfigurationDescriptorValue,
    GattCommunicationStatus,
    GattSharingMode,
    GattWriteOption,
)
from winrt.windows.devices.enumeration import DeviceInformation, DeviceInformationKind
from winrt.windows.storage.streams import DataWriter, DataReader

user32 = ctypes.windll.user32

AUTORUN_KEY = r"Software\Microsoft\Windows\CurrentVersion\Run"
AUTORUN_NAME = "ESP32KeyboardLayoutSync"

# BLE UUIDs (from ble_hid.cpp)
DEVICE_NAME = "ESP32 Keyboard"
LAYOUT_SERVICE_UUID = uuid.UUID("e97a0001-0000-4c6b-b2a8-e4c5b1e0f8a2")
LAYOUT_CHAR_UUID = uuid.UUID("e97a0002-0000-4c6b-b2a8-e4c5b1e0f8a2")

# Windows LANGID -> string for the keyboard
LANG_TO_BLE = {
    0x0409: "en",
    0x0419: "ru",
}

LAYOUT_NAMES = {
    0x0409: "EN",
    0x0419: "RU",
}

# Global state
shutdown_event = threading.Event()
tray_icon = None
current_status = "Starting..."


def create_tray_image(text="KB", color="#4488ff"):
    """Create a small icon with text for the system tray."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw.rounded_rectangle([2, 2, 62, 62], radius=12, fill=color)
    try:
        font = ImageFont.truetype("arial.ttf", 28)
    except OSError:
        font = ImageFont.load_default()
    bbox = draw.textbbox((0, 0), text, font=font)
    x = (64 - bbox[2] + bbox[0]) // 2
    y = (64 - bbox[3] + bbox[1]) // 2
    draw.text((x, y), text, fill="white", font=font)
    return img


def update_tray(status_text, icon_text=None, color=None):
    """Update tray icon tooltip and optionally the icon image."""
    global current_status, tray_icon
    current_status = status_text
    if tray_icon:
        tray_icon.title = f"ESP32 Layout Sync — {status_text}"
        if icon_text and color:
            tray_icon.icon = create_tray_image(icon_text, color)


def on_tray_exit(icon, item):
    """Exit menu callback."""
    shutdown_event.set()
    icon.stop()


def ensure_autostart():
    """Add self to Windows autostart (HKCU\\...\\Run)."""
    if not getattr(sys, 'frozen', False):
        return

    exe_path = sys.executable
    try:
        key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, AUTORUN_KEY, 0, winreg.KEY_READ)
        try:
            val, _ = winreg.QueryValueEx(key, AUTORUN_NAME)
            if val == exe_path:
                winreg.CloseKey(key)
                return
        except FileNotFoundError:
            pass
        winreg.CloseKey(key)

        key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, AUTORUN_KEY, 0, winreg.KEY_WRITE)
        winreg.SetValueEx(key, AUTORUN_NAME, 0, winreg.REG_SZ, exe_path)
        winreg.CloseKey(key)
    except OSError:
        pass


def remove_autostart():
    """Remove self from Windows autostart."""
    try:
        key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, AUTORUN_KEY, 0, winreg.KEY_WRITE)
        winreg.DeleteValue(key, AUTORUN_NAME)
        winreg.CloseKey(key)
    except OSError:
        pass


def is_autostart_enabled():
    """Check if autostart registry entry exists."""
    try:
        key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, AUTORUN_KEY, 0, winreg.KEY_READ)
        winreg.QueryValueEx(key, AUTORUN_NAME)
        winreg.CloseKey(key)
        return True
    except (FileNotFoundError, OSError):
        return False


def on_toggle_autostart(icon, item):
    """Toggle autostart on/off."""
    if is_autostart_enabled():
        remove_autostart()
    else:
        ensure_autostart()


def get_keyboard_layout():
    hwnd = user32.GetForegroundWindow()
    tid = user32.GetWindowThreadProcessId(hwnd, None)
    hkl = user32.GetKeyboardLayout(tid)
    return hkl & 0xFFFF


def layout_name(lang_id):
    return LAYOUT_NAMES.get(lang_id, f"0x{lang_id:04X}")


async def find_paired_device():
    """Find ESP32 Keyboard among paired BLE devices (no scanning)."""
    update_tray("Searching...", "...", "#888888")

    selector = BluetoothLEDevice.get_device_selector_from_pairing_state(True)
    props = ["System.Devices.Aep.DeviceAddress", "System.Devices.Aep.IsConnected"]
    devices = await DeviceInformation.find_all_async(
        selector, props, DeviceInformationKind.ASSOCIATION_ENDPOINT
    )

    for i in range(devices.size):
        d = devices.get_at(i)
        if DEVICE_NAME.lower() in (d.name or "").lower():
            return d

    return None


async def write_layout(char, layout_str):
    """Write layout string to the characteristic."""
    writer = DataWriter()
    data = layout_str.encode("utf-8")
    for b in data:
        writer.write_byte(b)
    result = await char.write_value_with_result_async(
        writer.detach_buffer(), GattWriteOption.WRITE_WITH_RESPONSE
    )
    return result.status == GattCommunicationStatus.SUCCESS


def on_notify(sender, args):
    """Notify callback — keyboard changed layout."""
    reader = DataReader.from_buffer(args.characteristic_value)
    length = reader.unconsumed_buffer_length
    data = bytes(reader.read_byte() for _ in range(length))
    layout = data.decode("utf-8", errors="replace")
    update_tray(f"Layout: {layout.upper()}", layout.upper(), "#4488ff")


async def main():
    ensure_autostart()

    # 1. Find paired device
    device_info = await find_paired_device()
    if not device_info:
        update_tray("Device not found", "??", "#cc4444")
        # Retry loop
        while not shutdown_event.is_set():
            await asyncio.sleep(5)
            device_info = await find_paired_device()
            if device_info:
                break
        if shutdown_event.is_set():
            return

    # 2. Connect (without breaking HID)
    ble_device = await BluetoothLEDevice.from_id_async(device_info.id)
    if not ble_device:
        update_tray("Connection failed", "!!", "#cc4444")
        return

    update_tray("Connected", "OK", "#44aa44")

    # 3. Get layout service
    all_svc = await ble_device.get_gatt_services_async(BluetoothCacheMode.CACHED)

    svc_result = await ble_device.get_gatt_services_for_uuid_async(
        LAYOUT_SERVICE_UUID, BluetoothCacheMode.CACHED
    )
    if svc_result.status != GattCommunicationStatus.SUCCESS or svc_result.services.size == 0:
        update_tray("Service not found", "!!", "#cc4444")
        ble_device.close()
        return

    service = svc_result.services.get_at(0)

    # Open with shared access (alongside HID)
    open_status = await service.open_async(GattSharingMode.SHARED_READ_AND_WRITE)
    if open_status != 1:
        update_tray("Service open failed", "!!", "#cc4444")
        ble_device.close()
        return

    # 4. Get characteristic
    char_result = await service.get_characteristics_for_uuid_async(
        LAYOUT_CHAR_UUID, BluetoothCacheMode.CACHED
    )
    if char_result.status != GattCommunicationStatus.SUCCESS or char_result.characteristics.size == 0:
        update_tray("Characteristic not found", "!!", "#cc4444")
        ble_device.close()
        return

    char = char_result.characteristics.get_at(0)
    props = char.characteristic_properties

    # 5. Subscribe to notify
    has_notify = bool(props & GattCharacteristicProperties.NOTIFY)
    if has_notify:
        char.add_value_changed(on_notify)
        await char.write_client_characteristic_configuration_descriptor_async(
            GattClientCharacteristicConfigurationDescriptorValue.NOTIFY
        )

    # 6. Send current layout
    current = get_keyboard_layout()
    ble_val = LANG_TO_BLE.get(current)
    if ble_val:
        await write_layout(char, ble_val)
        update_tray(f"Layout: {layout_name(current)}", layout_name(current), "#4488ff")

    # 7. Monitor loop
    while not shutdown_event.is_set():
        new = get_keyboard_layout()
        if new != current:
            ble_val = LANG_TO_BLE.get(new)
            if ble_val:
                await write_layout(char, ble_val)
            update_tray(f"Layout: {layout_name(new)}", layout_name(new), "#4488ff")
            current = new

        await asyncio.sleep(0.05)

    # Unsubscribe
    if has_notify:
        await char.write_client_characteristic_configuration_descriptor_async(
            GattClientCharacteristicConfigurationDescriptorValue.NONE
        )

    ble_device.close()


def run_async_main():
    """Run the async main loop in a separate thread."""
    asyncio.run(main())


if __name__ == "__main__":
    # Build tray menu
    menu = pystray.Menu(
        pystray.MenuItem(
            "Autostart",
            on_toggle_autostart,
            checked=lambda item: is_autostart_enabled(),
        ),
        pystray.Menu.SEPARATOR,
        pystray.MenuItem("Exit", on_tray_exit),
    )

    tray_icon = pystray.Icon(
        "ESP32LayoutSync",
        create_tray_image("KB", "#4488ff"),
        "ESP32 Layout Sync — Starting...",
        menu,
    )

    # Run BLE logic in background thread
    ble_thread = threading.Thread(target=run_async_main, daemon=True)
    ble_thread.start()

    # Tray icon runs on the main thread (required on Windows)
    tray_icon.run()
