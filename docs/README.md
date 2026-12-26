![Strike Lite · 03 · Код и прогресс](media/section-3.svg)

[← Главная](../README.md)　 /　 [Запуск](../START_RU.md)　 ·　 [Карта](TERRA_RU.md)　 ·　 **Разработка**

## Что изменилось

[Коммиты в main](https://github.com/Atomstarz/strike-lite-terra/commits/main/)　 ·　 [Ветки](https://github.com/Atomstarz/strike-lite-terra/branches)　 ·　 [Обсуждения правок](https://github.com/Atomstarz/strike-lite-terra/pulls)　 ·　 [Разница между main и develop](https://github.com/Atomstarz/strike-lite-terra/compare/main...develop)

**Как читать историю.** В `main` лежит основная версия. В `develop` собираются изменения для проверки. Метка [`terra-pre-duel`](https://github.com/Atomstarz/strike-lite-terra/tree/terra-pre-duel) указывает на сохранённую игру с исходной картой и звуком Pulse. [Сравни её с main](https://github.com/Atomstarz/strike-lite-terra/compare/terra-pre-duel...main), чтобы увидеть все последующие правки, включая документацию.

| Этап | Что почувствует игрок | Посмотреть изменения |
| --- | --- | --- |
| **Terra** | Две арки, дворы A и B, разные позы рук у команд. Первый выстрел зависит от времени доставания. | [`6ff478a`](https://github.com/Atomstarz/strike-lite-terra/commit/6ff478ab23e41282c7c72cb96c0bb404b9bdbbe3) |
| **Pulse** | Шаги за стеной звучат иначе. Можно попросить бота о подсадке. Огонь по своим наносит уменьшенный урон. | [`f1687fc`](https://github.com/Atomstarz/strike-lite-terra/commit/f1687fcc6dfad394f0514b1a772d2c1159a7101f) |
| **Движение** | После попадания персонаж ненадолго замедляется. Появились измерения разгона и торможения. | [`b4abef0`](https://github.com/Atomstarz/strike-lite-terra/commit/b4abef00f5a427430c90a7b9b6e4790fe59c1e2f) |
| **Стрельба** | Очередь можно выучить. Урон зависит от дистанции, зоны попадания, брони и укрытия. | [`101fecf`](https://github.com/Atomstarz/strike-lite-terra/commit/101fecff00463465fa5555aa450877ccf3d4d0e0) |

[Журнал изменений](CHANGELOG.md) · [Что предстоит проверить](ROADMAP.md) · [Что пока не работает или не проверено](KNOWN_ISSUES.md)

## Где искать механику

Для первого знакомства пройди путь одного выстрела. Клиент читает кнопку, игровой цикл проверяет готовность оружия, боевой модуль вычисляет попадание. Звук и модель руки получают результат симуляции.

| Задача | Реализация | Проверка |
| --- | --- | --- |
| Запуск и меню | [Точка входа](../app/main_raylib.c) · [Интерфейс](../app/interface.c) · [Ввод](../src/Engine/input.c) | [Клавиши и мышь](../tests/input_test.c) |
| Ход матча и время | [Игровой цикл](../src/Game/game_loop.c) · [Раунд](../src/Game/match_runtime.c) | [Тики](../tests/tick_test.c) |
| Разгон, остановка, прыжок | [Движение](../src/Movement/movement_system.c) · [Скорости](../src/Movement/weapon_speeds.c) | [Физика](../tests/movement_test.c) |
| Отдача и урон | [Профили](../assets/weapons/gunplay.cfg) · [Оружие](../src/Game/weapon.c) · [Попадания](../src/Game/combat.c) | [Баллистика](../tests/gunplay_test.c) |
| Покупка и предметы на земле | [Экономика](../src/Game/economy.c) · [Обмен](../src/Game/drops.c) | [Подбор](../tests/drops_test.c) |
| Улицы, арки и тени | [Геометрия](../src/Game/level_maps.c) · [Рендер](../app/terra.c) · [Шейдер](../assets/terra/terrace.fs) | [Карта](../tests/terra_test.c) |
| Боты и подсадки | [Поведение](../src/Game/enemy.c) · [Поиск пути](../src/Game/nav.c) · [Подсадка](../src/Game/boost.c) | [Опора и прыжок](../tests/boost_test.c) |
| Оружие в руках | [Позы](../src/Game/pose.c) · [Модели](../app/viewmodel.c) · [Бойцы](../app/operator.c) | [Анимации](../tests/pose_test.c) |
| Где звучит шаг или выстрел | [Сцена](../src/Game/sound_scene.c) · [Микшер](../src/Engine/mixer.c) · [Звуки](../assets/sounds/README_RU.md) | [Стерео](../tests/sound_scene_test.c) |
| Дуэль на Foundry | [Логика дуэли](../src/Game/duel.c) · [UDP](../src/Net/net_udp.c) | [Два участника](../tests/duel_test.c) |

[Устройство симуляции](ARCHITECTURE.md) · [Границы модулей](../ARCHITECTURE.md) · [Примеры на C](#примеры-на-c)

## Что проверить в игре

1. **Остановка и стрельба.** В тире включи `stats 1`. Сделай три серии из одной точки — на ходу, сразу после встречного нажатия и из неподвижной стойки. Запиши скорость и разброс первой пули. [Консоль](CONSOLE_RU.md)
2. **Звук.** Пройди дорожку слева в тире с обычной скоростью и с зажатым Shift. Сравни слышимость с двух сторон препятствия. [Упражнения](PRACTICE_RU.md)
3. **Графика.** На одной и той же стороне Terra сравни P95 и P99 при полном и лёгком освещении. Запиши разрешение, лимит FPS и число ботов. [Запись CSV](TERRA_RU.md#производительность)

Для воспроизведения ошибки укажи короткий хеш из `git rev-parse --short HEAD`, карту, сторону, оружие и последовательность действий. Опиши отдельно ожидаемый и фактический результат.

[Оставить отчёт](https://github.com/Atomstarz/strike-lite-terra/issues/new?template=playtest.yml) · [Задачи и ошибки](https://github.com/Atomstarz/strike-lite-terra/issues) · [Проверки перед слиянием](../TESTING.md) · [Результаты прогонов](TEST_REPORT.md) · [Методика измерений](../PERFORMANCE.md)

## Примеры на C

<details>
<summary><b>Движение с учётом выбранного оружия</b></summary>

Инициализация движения и выбор скоростей для АК. Для шага симуляции передай ввод и обратные вызовы мира, как в [тесте движения](../tests/movement_test.c).

```c
#include "Movement/movement_system.h"
#include "Movement/weapon_speeds.h"

mv_weapon_speed setup_ak(mv_system *movement, mv_state *player)
{
    mv_config config = mv_config_default();
    mv_system_init(movement, &config);
    mv_state_init(player);
    return mv_to_weapon_speed(mv_find_weapon_speed("ak47"));
}
```

</details>

<details>
<summary><b>Подключение навигации бота</b></summary>

Инициализируй навигацию после создания уровня. Один контекст владеет временными буферами поиска пути. Не разделяй его между параллельными запросами. После изменения геометрии вызови `strike_nav_rebuild`.

```c
#include "Game/nav.h"
#include "Game/enemy.h"

bool setup_world(strike_level *level, strike_nav *nav, strike_enemy_world *world)
{
    if (!strike_nav_init(nav, level)) return false;
    *world = (strike_enemy_world){0};
    world->context = nav;
    world->raycast = strike_nav_raycast_callback;
    world->move_character = strike_nav_move_callback;
    world->find_path = strike_nav_find_path_callback;
    return true;
}
```

После последнего обращения к миру освободи буферы вызовом `strike_nav_destroy(nav)`. [Полный пример](../tests/nav_test.c)

</details>

[Сборка Linux](../BUILD_LINUX.md) · [Как работают ветки](../GIT_WORKFLOW.md) · [Восстановление Terra](../GIT_WORKFLOW.md#возврат-к-terra)
