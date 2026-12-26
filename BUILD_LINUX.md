# Сборка для Linux

[← Главная](README.md)　 /　 [Первый матч](START_RU.md)　 /　 **Сборка**

Если в папке уже есть исполняемый файл `strike_lite`, переходи к [запуску](START_RU.md). Ниже — сборка **из исходников** для Linux x86-64 с X11 или XWayland и OpenGL 3.3.

## 1. Подготовь систему

**Debian 13 или Ubuntu**

```bash
sudo apt update
sudo apt install build-essential cmake git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev
```

<details>
<summary><b>Arch Linux</b></summary>

```bash
sudo pacman -S --needed base-devel cmake git libx11 libxrandr libxi libxcursor libxinerama mesa alsa-lib
```

</details>

Для других дистрибутивов нужны компилятор C11, CMake от 3.16, Git и заголовки X11, OpenGL и ALSA. CMake сначала ищет установленную raylib. Если её нет, параметр `STRIKE_FETCH_RAYLIB=ON` разрешает скачать raylib 5.0 во время настройки проекта.

## 2. Открой проект

Если исходники уже распакованы, открой каталог с `CMakeLists.txt` и папками `app`, `assets`, `src`. Если нужен новый клон, потребуется доступ к приватному репозиторию.

```bash
git clone https://github.com/Atomstarz/strike-lite-terra.git
cd strike-lite-terra
```

## 3. Собери клиент и проверь тесты

Выполняй команды из корня проекта. Сборка использует два параллельных задания.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DSTRIKE_BUILD_RAYLIB_APP=ON -DSTRIKE_FETCH_RAYLIB=ON
cmake --build build --parallel 2
(cd build && ctest --output-on-failure)
```

Убедись, что CMake напечатал `Raylib found: building playable strike_lite desktop app`. Если прошли тесты, но нет `build/strike_lite`, могло собраться только ядро. Проверь сообщения о raylib. При конфликте со старым кешем используй новый каталог `build-terra` вместо `build` во всех командах.

## 4. Войди в матч

```bash
./build/strike_lite --terra ct
```

Оставь текущей папку проекта, чтобы клиент нашёл `assets`. Для атаки замени `ct` на `t`. [Управление и режимы](START_RU.md)

## Без CMake

Для проверки ядра достаточно компилятора C11 и Bash. На сохранённой Terra скрипт запускает 33 теста. Сам игровой клиент без raylib при этом не создаётся.

```bash
bash tools/check.sh
```

Если есть готовая статическая raylib 5.0, укажи каталог с `include/raylib.h` и `libraylib.a`. Этот способ использовался при проверке сохранённой версии.

```bash
RAYLIB_DIR=/path/to/raylib bash tools/check.sh
./build/strike_lite --terra ct
```

[Проверки графики и звука](TESTING.md) · [Журнал тестов](docs/TEST_REPORT.md) · [Ограничения](docs/KNOWN_ISSUES.md)
