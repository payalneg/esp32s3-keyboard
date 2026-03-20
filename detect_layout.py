"""
Мониторинг раскладки Windows <-> ESP32 Keyboard по BLE.

Подключается к уже спаренному устройству через WinRT API
(работает параллельно с HID, не отключая клавиатуру).

- Отправляет смену раскладки Windows на клавиатуру (write)
- Получает смену раскладки с клавиатуры (notify)

Требования: pip install bleak  (для winrt-* зависимостей)
"""

import asyncio
import ctypes
import struct
import uuid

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

# BLE — из ble_hid.cpp
DEVICE_NAME = "ESP32 Keyboard"
LAYOUT_SERVICE_UUID = uuid.UUID("e97a0001-0000-4c6b-b2a8-e4c5b1e0f8a2")
LAYOUT_CHAR_UUID = uuid.UUID("e97a0002-0000-4c6b-b2a8-e4c5b1e0f8a2")

# Windows LANGID -> строка для клавиатуры
LANG_TO_BLE = {
    0x0409: "en",
    0x0419: "ru",
}

LAYOUT_NAMES = {
    0x0409: "EN",
    0x0419: "RU",
}


def get_keyboard_layout():
    hwnd = user32.GetForegroundWindow()
    tid = user32.GetWindowThreadProcessId(hwnd, None)
    hkl = user32.GetKeyboardLayout(tid)
    return hkl & 0xFFFF


def layout_name(lang_id):
    return LAYOUT_NAMES.get(lang_id, f"0x{lang_id:04X}")


async def find_paired_device():
    """Найти ESP32 Keyboard среди спаренных BLE-устройств (без сканирования)."""
    print(f"Поиск '{DEVICE_NAME}' среди спаренных устройств...")

    selector = BluetoothLEDevice.get_device_selector_from_pairing_state(True)
    props = ["System.Devices.Aep.DeviceAddress", "System.Devices.Aep.IsConnected"]
    devices = await DeviceInformation.find_all_async(
        selector, props, DeviceInformationKind.ASSOCIATION_ENDPOINT
    )

    for i in range(devices.size):
        d = devices.get_at(i)
        if DEVICE_NAME.lower() in (d.name or "").lower():
            print(f"Найдено: {d.name} [{d.id}]")
            return d

    # Показать что нашлось
    print("Не найдено! Спаренные BLE-устройства:")
    for i in range(devices.size):
        d = devices.get_at(i)
        print(f"  {d.name or '(без имени)'}")
    return None


async def write_layout(char, layout_str):
    """Записать строку раскладки в характеристику."""
    writer = DataWriter()
    data = layout_str.encode("utf-8")
    for b in data:
        writer.write_byte(b)
    result = await char.write_value_with_result_async(
        writer.detach_buffer(), GattWriteOption.WRITE_WITH_RESPONSE
    )
    return result.status == GattCommunicationStatus.SUCCESS


def on_notify(sender, args):
    """Колбэк notify — клавиатура сменила раскладку."""
    reader = DataReader.from_buffer(args.characteristic_value)
    length = reader.unconsumed_buffer_length
    data = bytes(reader.read_byte() for _ in range(length))
    layout = data.decode("utf-8", errors="replace")
    print(f"[Клавиатура -> ПК] Раскладка: '{layout}'")


async def main():
    print("=== ESP32 Keyboard — Layout Sync ===\n")

    # 1. Найти спаренное устройство
    device_info = await find_paired_device()
    if not device_info:
        return

    # 2. Подключиться (не разрывая HID)
    ble_device = await BluetoothLEDevice.from_id_async(device_info.id)
    if not ble_device:
        print("Не удалось открыть устройство!")
        return

    print("Подключено к BLE-устройству")

    # 3. Показать все сервисы для отладки
    all_svc = await ble_device.get_gatt_services_async(BluetoothCacheMode.CACHED)
    print(f"\nВсе сервисы (status={all_svc.status}, count={all_svc.services.size}):")
    for i in range(all_svc.services.size):
        s = all_svc.services.get_at(i)
        print(f"  [{s.uuid}]")

    # 4. Получить layout-сервис
    print(f"\nИщу layout-сервис {LAYOUT_SERVICE_UUID}...")
    svc_result = await ble_device.get_gatt_services_for_uuid_async(
        LAYOUT_SERVICE_UUID, BluetoothCacheMode.CACHED
    )
    if svc_result.status != GattCommunicationStatus.SUCCESS or svc_result.services.size == 0:
        print(f"Layout-сервис не найден! (status={svc_result.status})")
        ble_device.close()
        return

    service = svc_result.services.get_at(0)

    # Открыть с разделяемым доступом (параллельно с HID)
    open_status = await service.open_async(GattSharingMode.SHARED_READ_AND_WRITE)
    if open_status != 1:  # 1 = Success
        print(f"Не удалось открыть сервис (status={open_status})")
        ble_device.close()
        return

    # 4. Получить характеристику
    char_result = await service.get_characteristics_for_uuid_async(
        LAYOUT_CHAR_UUID, BluetoothCacheMode.CACHED
    )
    if char_result.status != GattCommunicationStatus.SUCCESS or char_result.characteristics.size == 0:
        print("Layout-характеристика не найдена!")
        ble_device.close()
        return

    char = char_result.characteristics.get_at(0)
    props = char.characteristic_properties
    print(f"Характеристика найдена (properties: {props})")

    # 5. Подписка на notify
    has_notify = bool(props & GattCharacteristicProperties.NOTIFY)
    if has_notify:
        char.add_value_changed(on_notify)
        cccd_result = await char.write_client_characteristic_configuration_descriptor_async(
            GattClientCharacteristicConfigurationDescriptorValue.NOTIFY
        )
        if cccd_result == GattCommunicationStatus.SUCCESS:
            print("Подписка на notify — ОК")
        else:
            print(f"Не удалось подписаться на notify (status={cccd_result})")
    else:
        print("Notify не поддерживается (обнови прошивку)")

    # 6. Отправить текущую раскладку
    current = get_keyboard_layout()
    ble_val = LANG_TO_BLE.get(current)
    if ble_val:
        ok = await write_layout(char, ble_val)
        status = "ОК" if ok else "ошибка"
        print(f"Начальная раскладка: {layout_name(current)} -> '{ble_val}' ({status})")

    print("\nМониторинг... (Ctrl+C для выхода)\n")

    # 7. Мониторинг
    try:
        while True:
            new = get_keyboard_layout()
            if new != current:
                ble_val = LANG_TO_BLE.get(new)
                print(f"[ПК -> Клавиатура] {layout_name(current)} -> {layout_name(new)}")
                if ble_val:
                    ok = await write_layout(char, ble_val)
                    if not ok:
                        print("  Ошибка отправки!")
                else:
                    print("  Раскладка не поддерживается")
                current = new

            await asyncio.sleep(0.05)
    except KeyboardInterrupt:
        print("\nОстановка...")

    # Отписка
    if has_notify:
        await char.write_client_characteristic_configuration_descriptor_async(
            GattClientCharacteristicConfigurationDescriptorValue.NONE
        )

    ble_device.close()
    print("Отключено.")


if __name__ == "__main__":
    asyncio.run(main())
