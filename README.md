# ESP32-S3 BLE Keyboard

A touchscreen Bluetooth Low Energy keyboard and mouse built on the **LilyGo T-Display-S3**. Features multiple keyboard layouts (English, Russian, Numbers, Media, Function keys), a trackpad mouse mode, deep sleep for battery saving, and a Windows companion app for automatic language sync.

## Features

- **BLE HID** composite device (keyboard + mouse + media controls)
- **5 keyboard layouts**: English QWERTY, Russian Cyrillic, Numbers/Symbols, Media controls, Function keys (F1-F12, navigation)
- **Mouse trackpad mode** with cursor movement, scroll, tap-to-click, and long-press for right click
- **Modifier keys** (Ctrl, Alt, Shift, Win) with sticky toggle support
- **Deep sleep** after 60 seconds of inactivity (<1 mA), wake by button press
- **Battery monitoring** with on-screen indicator
- **iPhone-style touch** — action on finger release with key preview popup
- **Windows layout sync** — companion tray app keeps EN/RU layout in sync over BLE

## Hardware

| Component | Details |
|-----------|---------|
| Board | LilyGo T-Display-S3 |
| MCU | ESP32-S3 (dual-core 240 MHz, 16 MB flash, 8 MB PSRAM) |
| Display | 1.9" IPS LCD, 170x320, 8-bit parallel interface |
| Touch | CST816/CST328 capacitive touch (I2C) |
| Battery | Li-Ion 3.7V with voltage divider on GPIO4 |
| Buttons | GPIO0 (mode switch), GPIO14 (layout cycle) |

## Build & Flash

**Requirements:** [PlatformIO](https://platformio.org/)

```bash
# Build
pio run -e BLE-Keyboard

# Upload
pio run -t upload -e BLE-Keyboard
```

The T-Display-S3 SDK libraries are included in the `T-Display-S3/lib/` directory.

## Controls

| Action | Result |
|--------|--------|
| **Button 1** (GPIO0) | Toggle keyboard / mouse mode |
| **Button 2** (GPIO14) | Cycle layouts: EN → RU → Media → FN → EN |
| **Hold Button 2** on boot | Clear all BLE bonds and restart |
| **Touchscreen tap** (keyboard mode) | Send key on finger release |
| **Touchscreen drag** (mouse mode) | Move cursor (left area) / scroll (right area) |
| **Long press** (mouse mode) | Right click (with progress ring indicator) |

## Keyboard Layouts

- **EN** — Full QWERTY with modifiers and shortcut bar (Ctrl+Alt+Del, language toggle)
- **RU** — Full Russian Cyrillic layout (custom bitmap font rendering)
- **123** — Numbers 0-9, punctuation, symbols (shifted variants via Shift)
- **Media** — Volume +/-, Mute, Previous, Play/Pause, Next
- **Fn** — F1-F12, arrows, Home, End, PgUp, PgDn, Insert, Delete

## Windows Layout Sync

A companion Python app (`detect_layout.py`) runs in the system tray and synchronizes the active Windows keyboard layout (EN/RU) with the ESP32 over BLE.

```bash
pip install bleak pystray pillow pywin32
python detect_layout.py
```

To build a standalone `.exe`:
```bash
python build_exe.py
```

## Project Structure

```
src/
  main.cpp          — Main loop, mode switching, buttons, sleep/wake
  ble_hid.cpp/.h    — BLE HID initialization and report sending
  keyboard_ui.cpp/.h— Layout rendering, touch handling, visual feedback
  mouse_mode.cpp/.h — Trackpad gestures, acceleration, click detection
  pin_config.h      — Pin definitions for T-Display-S3
  cyrillic_font.h   — Russian character bitmap data
boards/             — Custom PlatformIO board definition
T-Display-S3/       — T-Display-S3 SDK libraries
detect_layout.py    — Windows layout sync companion app
build_exe.py        — PyInstaller build script
platformio.ini      — PlatformIO project configuration
```

---

# ESP32-S3 BLE Keyboard (RU)

Сенсорная Bluetooth-клавиатура и мышь на базе **LilyGo T-Display-S3**. Несколько раскладок (английская, русская, цифры, медиа, функциональные клавиши), режим трекпада, глубокий сон для экономии батареи и компаньон-приложение для Windows для автоматической синхронизации языка.

## Возможности

- **BLE HID** — композитное устройство (клавиатура + мышь + медиа)
- **5 раскладок**: английская QWERTY, русская кириллица, цифры/символы, медиа-управление, функциональные клавиши (F1-F12, навигация)
- **Режим трекпада** — перемещение курсора, прокрутка, тап для клика, долгое нажатие для правого клика
- **Клавиши-модификаторы** (Ctrl, Alt, Shift, Win) с залипанием
- **Глубокий сон** через 60 секунд бездействия (<1 мА), пробуждение кнопкой
- **Мониторинг батареи** с индикатором на экране
- **Тач как на iPhone** — действие при отпускании пальца с превью клавиши
- **Синхронизация раскладки с Windows** — трей-приложение синхронизирует EN/RU через BLE

## Железо

| Компонент | Описание |
|-----------|----------|
| Плата | LilyGo T-Display-S3 |
| МК | ESP32-S3 (двухъядерный 240 МГц, 16 МБ флеш, 8 МБ PSRAM) |
| Дисплей | 1.9" IPS LCD, 170x320, 8-битный параллельный интерфейс |
| Тач | Ёмкостный CST816/CST328 (I2C) |
| Батарея | Li-Ion 3.7В с делителем напряжения на GPIO4 |
| Кнопки | GPIO0 (переключение режима), GPIO14 (смена раскладки) |

## Сборка и прошивка

**Требования:** [PlatformIO](https://platformio.org/)

```bash
# Сборка
pio run -e BLE-Keyboard

# Прошивка
pio run -t upload -e BLE-Keyboard
```

Библиотеки T-Display-S3 SDK включены в директорию `T-Display-S3/lib/`.

## Управление

| Действие | Результат |
|----------|-----------|
| **Кнопка 1** (GPIO0) | Переключение клавиатура / мышь |
| **Кнопка 2** (GPIO14) | Смена раскладки: EN → RU → Media → FN → EN |
| **Удержание кнопки 2** при загрузке | Очистка всех BLE-сопряжений и перезагрузка |
| **Тап по экрану** (режим клавиатуры) | Отправка клавиши при отпускании пальца |
| **Свайп по экрану** (режим мыши) | Перемещение курсора (левая часть) / прокрутка (правая часть) |
| **Долгое нажатие** (режим мыши) | Правый клик (с индикатором прогресса) |

## Раскладки

- **EN** — Полная QWERTY с модификаторами и панелью быстрого доступа (Ctrl+Alt+Del, переключение языка)
- **RU** — Полная русская раскладка (растровый шрифт кириллицы)
- **123** — Цифры 0-9, знаки препинания, символы (варианты через Shift)
- **Media** — Громкость +/-, без звука, назад, воспроизведение/пауза, вперёд
- **Fn** — F1-F12, стрелки, Home, End, PgUp, PgDn, Insert, Delete

## Синхронизация раскладки с Windows

Компаньон-приложение на Python (`detect_layout.py`) работает в системном трее и синхронизирует активную раскладку Windows (EN/RU) с ESP32 по BLE.

```bash
pip install bleak pystray pillow pywin32
python detect_layout.py
```

Для сборки `.exe`:
```bash
python build_exe.py
```

## Структура проекта

```
src/
  main.cpp          — Главный цикл, переключение режимов, кнопки, сон/пробуждение
  ble_hid.cpp/.h    — Инициализация BLE HID и отправка отчётов
  keyboard_ui.cpp/.h— Отрисовка раскладок, обработка касаний, визуальная обратная связь
  mouse_mode.cpp/.h — Жесты трекпада, ускорение, обнаружение клика
  pin_config.h      — Определения пинов для T-Display-S3
  cyrillic_font.h   — Растровые данные русских символов
boards/             — Пользовательское определение платы PlatformIO
T-Display-S3/       — Библиотеки T-Display-S3 SDK
detect_layout.py    — Компаньон-приложение синхронизации раскладки Windows
build_exe.py        — Скрипт сборки через PyInstaller
platformio.ini      — Конфигурация проекта PlatformIO
```
