![Strike Lite — Terra. Постер игры](docs/media/terra-cover.webp)

<p align="center">
  <a href="START_RU.md"><img width="32%" src="docs/media/start.svg" alt="Запуск и управление"></a>
  <a href="docs/TERRA_RU.md"><img width="32%" src="docs/media/guide.svg" alt="Карта Terra и маршруты"></a>
  <a href="docs/README.md"><img width="32%" src="docs/media/project.svg" alt="Разработка и устройство проекта"></a>
</p>

**Strike Lite** — тактический шутер от первого лица на C11 для Linux. Сыграй **5 на 5 с ботами** на улицах Terra, отработай остановку на полигоне или сравни отдачу винтовок в тире.

<p align="center">
  <a href="docs/media/arch.webp"><img width="49%" src="docs/media/arch.webp" alt="Вход в арку со стороны атаки, M4A1-S"></a>
  <a href="docs/media/tower.webp"><img width="49%" src="docs/media/tower.webp" alt="Центральная башня с позиции у арки, AWP"></a>
</p>

## Первый матч

**Исходники GitHub** → [Собрать игру на Linux](BUILD_LINUX.md) · **Готовый архив** → [Запустить готовую сборку](START_RU.md)

Если игра уже собрана, открой терминал в корне проекта. Эта команда сразу отправит тебя в защиту на Terra.

```bash
./build/strike_lite --terra ct
```

Для атаки замени `ct` на `t`. В начале раунда нажми <kbd>B</kbd> для покупки, <kbd>Esc</kbd> закроет магазин. Для стрельбы по мишеням запусти игру без аргументов и выбери **Играть → Тренировка стрельбы**.

[Управление](docs/BINDINGS_RU.md) · [Команды консоли](docs/CONSOLE_RU.md) · [Полигон 5×5](docs/BOXES_RU.md) · [Где хранятся настройки](docs/PROFILE_RU.md)

## Две дороги к цели

[![План Terra. Точка A слева за аркой, около 51 м от старта атаки. К B ведёт правая улица, около 55 м.](docs/media/routes.svg)](docs/TERRA_RU.md)

[Пройти оба маршрута по кадрам из игры](docs/TERRA_RU.md) · [Посмотреть анимацию ножа](docs/TERRA_RU.md#ножи)

## За разработкой

| Что хочется узнать | Куда заглянуть |
| --- | --- |
| Что изменилось в игре | [История версий](docs/README.md#что-изменилось) · [Последние коммиты](https://github.com/Atomstarz/strike-lite-terra/commits/main/) |
| Что проверяем дальше | [План работ](docs/ROADMAP.md) · [Открытые PR](https://github.com/Atomstarz/strike-lite-terra/pulls) |
| Где лежит код механики | [Путеводитель по модулям](docs/README.md) · [Как обрабатывается выстрел](docs/ARCHITECTURE.md) |
| Как проверить FPS на ноутбуке | [Замер времени кадра](docs/TERRA_RU.md#производительность) · [Результаты тестов](docs/TEST_REPORT.md#время-кадра-в-terra) |

**Сохранённая Terra** · [`6ff478a`](https://github.com/Atomstarz/strike-lite-terra/tree/terra-pre-duel) · [Сравнить с текущей версией](https://github.com/Atomstarz/strike-lite-terra/compare/terra-pre-duel...main) · [Открыть исходную версию отдельно](GIT_WORKFLOW.md#возврат-к-terra)

На сохранённой версии прошли **33 теста**. Замеры графики проводились на программном рендерере. Стабильные 60 FPS на Intel HD 620 ещё предстоит проверить. [Известные ограничения](docs/KNOWN_ISSUES.md)

**Нашёл проблему в матче?** [Оставить отчёт](https://github.com/Atomstarz/strike-lite-terra/issues/new?template=playtest.yml) · [Посмотреть существующие задачи](https://github.com/Atomstarz/strike-lite-terra/issues)
