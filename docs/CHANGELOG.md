# Журнал изменений

[← Разработка](README.md) · [Terra](#terra--тестовая-сборка) · [Pulse](#pulse--тестовая-сборка) · [Коммиты на GitHub](https://github.com/Atomstarz/strike-lite-terra/commits/main/)

Записи идут от ранних к поздним, начиная с изменений после `8054116`. Для сравнения версий смотри [историю проекта](README.md#что-изменилось).

## [IMPLEMENTED] 0.2 Gunplay Reforged

- [DONE] Для 13 стволов зафиксированы параметры первой пули. У пяти автоматов отдельные рисунки. Убраны зависимость от номера варианта и скачок разброса. Усилены штрафы при падении и приземлении.
- [DONE] Ограничено поглощение урона. В магазине появились шлем, комплект и ремонт. Защита выжившего сохраняется. В бесплатном 5×5 стартовый комплект полный.
- [DONE] Введены семь поворачивающихся зон, общие множители урона, правила материалов и буфер пересечений карты. В дуэли учитывается присед. Для ботов с обычным оружием убраны фиксированные 30 и 22 единицы урона.
- [PARTIAL] Оставшиеся ограничения и объём проверок приведены в KNOWN_ISSUES.md и TEST_REPORT.md.

### [DONE] Созданы

- `assets/weapons/gunplay.cfg`
- `docs/ARCHITECTURE.md`
- `docs/CHANGELOG.md`
- `docs/KNOWN_ISSUES.md`
- `docs/ROADMAP.md`
- `docs/TECHNICAL_AUDIT.md`
- `docs/TEST_REPORT.md`
- `src/Game/gunplay.inc`
- `tests/gunplay_test.c`
- `tools/embed_gunplay.py`

### [DONE] Изменены

- `.gitignore`
- `CMakeLists.txt`
- `app/interface.c`
- `app/main_raylib.c`
- `docs/BOXES_RU.md`
- `docs/CONSOLE_RU.md`
- `src/Game/armory.c`
- `src/Game/combat.c`
- `src/Game/duel.c`
- `src/Game/economy.c`
- `src/Game/economy.h`
- `src/Game/enemy.c`
- `src/Game/enemy.h`
- `src/Game/game_loop.c`
- `src/Game/level.c`
- `src/Game/level.h`
- `src/Game/match_runtime.c`
- `src/Game/match_runtime.h`
- `src/Game/player.c`
- `src/Game/player.h`
- `src/Game/pose.c`
- `src/Game/weapon.c`
- `src/Game/weapon.h`
- `tests/boxes_test.c`
- `tests/duel_test.c`
- `tests/enemy_test.c`
- `tests/game_loop_test.c`
- `tests/player_test.c`
- `tests/weapon_test.c`

## [PARTIAL] Начало 0.3 Movement Precision

- [DONE] В свободной игре команда motion выводит восемь измерений. Последний контрстрейф хранится отдельно от обычного торможения.
- [IMPLEMENTED] Добавлено кратковременное замедление от реального урона у игрока и ботов вне сетевой дуэли. Для настройки баланса нужно оценить эффект в живом матче.
- [DONE] Изменены app/main_raylib.c, src/Game/console.c, src/Game/enemy.c, src/Game/enemy.h, src/Game/game_loop.c, src/Game/game_loop.h, src/Game/match_runtime.c, src/Game/player.c, src/Game/player.h, tests/console_test.c, tests/game_loop_test.c, docs/CONSOLE_RU.md, docs/ARCHITECTURE.md, docs/CHANGELOG.md, docs/ROADMAP.md, docs/TEST_REPORT.md и docs/KNOWN_ISSUES.md. Новых файлов в этом модуле нет.

## [IMPLEMENTED] Локальная сборка Teamplay

- [DONE] Сниженный союзный урон и штраф $300. Командная подсадка через boost. Плавная стабилизация оптики без задержки спуска. В бою убраны искусственные подтверждения попаданий.
- [DONE] Матчи Boxes до 13 побед и существующая механика баннихопа сохранены. Новых действий на клавиатуре нет. Файлы настроек совместимы.
- [PENDING] Изменения не зафиксированы в Git и не опубликованы. Гранаты и тренер не разрабатывались.

### [DONE] Созданы

- `src/Game/boost.c`
- `tests/boost_test.c`

### [DONE] Изменены

- `CMakeLists.txt`
- `app/main_raylib.c`
- `assets/weapons/gunplay.cfg`
- `docs/ARCHITECTURE.md`
- `docs/BOXES_RU.md`
- `docs/CHANGELOG.md`
- `docs/CONSOLE_RU.md`
- `docs/KNOWN_ISSUES.md`
- `docs/ROADMAP.md`
- `docs/TEST_REPORT.md`
- `src/Game/combat.c`
- `src/Game/console.c`
- `src/Game/enemy.c`
- `src/Game/enemy.h`
- `src/Game/game_loop.c`
- `src/Game/gunplay.inc`
- `src/Game/match_runtime.c`
- `src/Game/match_runtime.h`
- `src/Game/player.c`
- `src/Game/player.h`
- `src/Game/weapon.c`
- `src/Game/weapon.h`
- `tests/combat_test.c`
- `tests/console_test.c`
- `tests/game_loop_test.c`
- `tests/gunplay_test.c`

## 0.3 и 0.4 · Сборка Stereo

- [DONE] В одиночной игре один тик для движения, стрельбы, ИИ и раунда. По умолчанию 64 Гц. Для теста есть 128 Гц. При переключении частоты длительность шума приземления и скорость анимации ботов сохраняются.
- [DONE] Подключены события матча, позиционные шаги и выстрелы, сигналы бомбы, звуки оружия и новый стереомикшер. В меню добавлена вкладка «Звук». В тире слева есть дорожка для сравнения шести поверхностей.
- [IMPLEMENTED] Исправлено завершение аудиопотока в Raylib 5.0. Проверены виртуальный выход и повторные запуски. Прослушивание на аппаратуре и настройка баланса впереди.

### Новые файлы относительно Teamplay

- `src/Engine/mixer.c`
- `src/Engine/mixer.h`
- `src/Game/sound_scene.c`
- `src/Game/sound_scene.h`
- `tests/sound_scene_test.c`
- `tests/tick_test.c`
- `tools/audio_probe.c`

### Изменённые файлы относительно Teamplay

- `CMakeLists.txt`
- `app/audio_raylib.c`
- `app/audio_raylib.h`
- `app/interface.c`
- `app/main_raylib.c`
- `app/surfaces.c`
- `docs/ARCHITECTURE.md`
- `docs/BINDINGS_RU.md`
- `docs/BOXES_RU.md`
- `docs/CHANGELOG.md`
- `docs/KNOWN_ISSUES.md`
- `docs/PRACTICE_RU.md`
- `docs/ROADMAP.md`
- `docs/TEST_REPORT.md`
- `src/Engine/audio.c`
- `src/Engine/audio.h`
- `src/Engine/settings.c`
- `src/Engine/settings.h`
- `src/Game/game_loop.c`
- `src/Game/game_loop.h`
- `src/Game/level.h`
- `src/Game/level_maps.c`
- `src/Game/match_runtime.c`
- `src/Game/objectives.c`
- `src/Game/objectives.h`
- `src/Game/player.c`
- `tests/audio_test.c`
- `tests/game_loop_test.c`
- `tests/objectives_test.c`
- `tests/settings_test.c`
- `tools/check.sh`
- `tools/ui_egl.c`

## Pulse · Тестовая сборка

- [DONE] Перенесены выстрел АК и восемь вариантов шагов по бетону из одобренного примера. Добавлена поддержка внешнего банка и восстановления синтезированного эффекта при отсутствии WAV. Стрельба и движение не изменены.
- [DONE] Новые файлы в assets/sounds — README_RU.md, ak47.wav, ak47_cover.wav и concrete_1.wav … concrete_8.wav.
- [DONE] Изменены app/audio_raylib.c, src/Engine/audio.c и audio.h, src/Engine/mixer.c и mixer.h, src/Game/sound_scene.c, тесты audio_test.c, sound_scene_test.c и tick_test.c. Обновлены ARCHITECTURE.md, TEST_REPORT.md, KNOWN_ISSUES.md, ROADMAP.md и CHANGELOG.md в docs.
- [PARTIAL] Остальные стволы и покрытия используют предыдущие звуки. Выбор следующих записей зависит от прослушивания этой версии.

## Terra · Тестовая сборка

- Одна новая карта с двумя дворами, центральной башней, двумя сводами и разными подходами к A и B. Выбор мышью и прямой запуск за каждую сторону.
- Статическое направленное освещение и мягкое затенение у основания стен, материалы фасадов и мостовой. Полный и облегчённый режимы. Таймер, подсказки и боезапас получили контрастный фон.
- Пятнадцать суставов для поз бойцов. Добавлены детали экипировки, фаланги пальцев, часы, отдельные позы КТ и атаки, жесты для M4A4, M4A1-S, AWP, Glock, USP-S, Butterfly и M9 Bayonet.
- Готовность выстрела согласована с анимацией. В обычных матчах стартовые пистолеты зависят от команды. Сохранены прежние номера отделок, добавлена «Заводская». Звуковые файлы Pulse не менялись.
- Подробности и инструкции находятся в TERRA_RU.md. Локальная основа Pulse зафиксирована как f1687fc. Изменения Terra оставлены для просмотра.
