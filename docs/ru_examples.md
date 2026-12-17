# Примеры запуска и полный состав ответа

`calculate()` возвращает один объект, `calculate_all()` — словарь всех 18 штатных объектов, `calculate_all_json()` — готовую JSON-строку с тем же составом. Ниже фактический ответ Linux x86-64, IAU2006/2000B, DE440s и отдельный BSP Хирона. JD TT 2451545.0 — 1 января 2000 года, 12:00 TT (не UTC).

## Подготовка

```sh
python tools/download_ephemerides.py --chiron
```

Для точного воспроизведения чисел нужны исходные хеши из `results/current/environment.json`; новый запрос Horizons может изменить орбитальное решение Хирона. Для знакомства с форматом достаточно совместимых файлов. Выберите бинарник по ОС, архитектуре и версии Python (см. [сборку](ru_build.md)).

## Python

```sh
PYTHONPATH=bin/linux-x86_64 python examples/full_python.py ephemerides
```

```powershell
$env:PYTHONPATH = "$PWD/bin/windows/x64/cp313"
python examples/full_python.py ephemerides
```

```python
from jpl_ephemeris import ephemeris
engine = ephemeris(["ephemerides/de440s.bsp",
                    "ephemerides/chiron_1850-01-01_2150-01-01.bsp"])
print(engine.calculate("venus", 2451545.0))
print(engine.calculate_all_json(2451545.0))
```

## Полный ответ примера

```json
{
  "jd_tt": 2451545.0,
  "orientation_model": "IAU2006/2000B",
  "objects": {
    "sun": {
      "longitude": 280.36816537685814,
      "latitude": 0.00022740705197255243,
      "declination": -23.032489058347103,
      "speed": 1.019433568474415,
      "retrograde": false
    },
    "moon": {
      "longitude": 223.3148701104631,
      "latitude": 5.170871911005758,
      "declination": -10.897906408871657,
      "speed": 12.02143395669254,
      "retrograde": false
    },
    "mercury": {
      "longitude": 271.88812718984553,
      "latitude": -0.9947565627312371,
      "declination": -24.41884595940527,
      "speed": 1.5562515086418787,
      "retrograde": false
    },
    "venus": {
      "longitude": 241.5648950372927,
      "latitude": 2.06636984319388,
      "declination": -18.44871957145309,
      "speed": 1.2090414297720442,
      "retrograde": false
    },
    "mars": {
      "longitude": 327.9627294410282,
      "latitude": -1.0677945845948267,
      "declination": -13.182689455936455,
      "speed": 0.7756736057514733,
      "retrograde": false
    },
    "jupiter": {
      "longitude": 25.253057017963364,
      "latitude": -1.2621917169473815,
      "declination": 8.59424929309548,
      "speed": 0.04075875948476936,
      "retrograde": false
    },
    "saturn": {
      "longitude": 40.39567798814334,
      "latitude": -2.444858168541395,
      "declination": 12.614765635703632,
      "speed": -0.01994633600074814,
      "retrograde": true
    },
    "uranus": {
      "longitude": 314.80915049963744,
      "latitude": -0.6583350406102049,
      "declination": -17.02033948218038,
      "speed": 0.050343266914149316,
      "retrograde": false
    },
    "neptune": {
      "longitude": 303.1929869438748,
      "latitude": 0.2349920136367387,
      "declination": -19.2132464838744,
      "speed": 0.03557010084192346,
      "retrograde": false
    },
    "pluto": {
      "longitude": 251.45475334370607,
      "latitude": 10.855230539514602,
      "declination": -11.394293228194034,
      "speed": 0.03515363533019483,
      "retrograde": false
    },
    "chiron": {
      "longitude": 251.61753818911964,
      "latitude": 4.071694133094285,
      "declination": -18.140972986190476,
      "speed": 0.1143076508531901,
      "retrograde": false
    },
    "mean_node": {
      "longitude": 125.0406851033642,
      "latitude": 0.0,
      "declination": 19.005366495641688,
      "speed": -0.05295179725973765,
      "retrograde": true
    },
    "true_node": {
      "longitude": 123.95406341841014,
      "latitude": 0.0,
      "declination": 19.264465842424315,
      "speed": -0.054726650419130024,
      "retrograde": true
    },
    "mean_lilith": {
      "longitude": 263.46425057538215,
      "latitude": 3.419723149743491,
      "declination": -19.86068147668319,
      "speed": 0.11132770880931585,
      "retrograde": false
    },
    "true_lilith": {
      "longitude": 252.99420880467724,
      "latitude": 4.074648693880336,
      "declination": -18.312813963928477,
      "speed": 1.6376213932213937,
      "retrograde": false
    },
    "interpolated_lilith": {
      "longitude": 259.1670065611501,
      "latitude": 3.6877309001744774,
      "declination": -19.319904866329296,
      "speed": -0.023294466655599286,
      "retrograde": true
    },
    "mean_south_node": {
      "longitude": 305.0406851033642,
      "latitude": -0.0,
      "declination": -19.005366495641688,
      "speed": -0.052951797262466134,
      "retrograde": true
    },
    "true_south_node": {
      "longitude": 303.95406341841016,
      "latitude": -0.0,
      "declination": -19.264465842424315,
      "speed": -0.054726650420494266,
      "retrograde": true
    }
  },
  "earth_state_et_0": [
    -27566740.482806046,
    132361381.15354352,
    57418653.28625132,
    -29.78494749849545,
    -5.029753814914289,
    -2.1806450690318697
  ]
}
```

`jd_tt`, `orientation_model`, `objects` и `earth_state_et_0` — оболочка примера. Каждый `calculate()` возвращает только пять полей объекта. `state(399, 0.0)` возвращает шесть чисел в порядке x, y, z, vx, vy, vz: км и км/с, барицентрический ICRS/J2000, секунды TDB от J2000. Это другой интерфейс и не геоцентрическая долгота.

## Поля и единицы

| Поле | Тип | Смысл |
|---|---|---|
| `longitude` | float | Тропическая геоцентрическая долгота, градусы [0, 360) |
| `latitude` | float | Эклиптическая широта, градусы |
| `declination` | float | Экваториальное склонение, градусы |
| `speed` | float | Знаковая производная долготы, градусы/сутки |
| `retrograde` | bool | `speed < 0`; в C ABI целое 0/1 |

## Идентификаторы

| Имя Python/PHP | ID C/C++ | Объект |
|---|---:|---|
| `sun` | 10 | Солнце |
| `moon` | 301 | Луна |
| `mercury` | 199 | Меркурий |
| `venus` | 299 | Венера |
| `mars` | 4 | Марс |
| `jupiter` | 5 | Юпитер |
| `saturn` | 6 | Сатурн |
| `uranus` | 7 | Уран |
| `neptune` | 8 | Нептун |
| `pluto` | 9 | Плутон |
| `chiron` | 20002060 | Хирон |
| `mean_node` | -1 | Средний северный узел |
| `true_node` | -2 | Истинный северный узел |
| `mean_lilith` | -3 | Средняя Лилит |
| `true_lilith` | -4 | Истинная Лилит |
| `interpolated_lilith` | -5 | Интерполированная Лилит |
| `mean_south_node` | -6 | Средний южный узел |
| `true_south_node` | -7 | Истинный южный узел |

Для внешних планет используются барицентры планетных систем. Хирон требует отдельный BSP; Земля доступна как сырой вектор (NAIF 399), но не входит в штатный список геоцентрических объектов. Дополнительные физические тела можно вычислять по NAIF ID при наличии поддерживаемых сегментов и цепочки центров. Дома, ASC, аспекты, знаки, часовые пояса и трактовки не возвращаются.

## PHP

```sh
php examples/full_php.php ephemerides
```

```php
<?php
require_once __DIR__ . "/bindings/php/jpl_ephemeris.php";
$engine = new \jpl\ephemeris([
    __DIR__ . "/ephemerides/de440s.bsp",
    __DIR__ . "/ephemerides/chiron_1850-01-01_2150-01-01.bsp",
]);
header("Content-Type: application/json; charset=UTF-8");
echo $engine->calculate_all_json(2451545.0);
```

CLI нужен только для демонстрации; на хостинге можно вызывать те же методы из PHP-кода без `exec` и FFI. Пример сохраняет тот же набор полей.

## C и C++

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cc -Iinclude examples/full_c.c -Lbuild -ljpl_ephemeris -o full_c
LD_LIBRARY_PATH=build ./full_c ephemerides/de440s.bsp ephemerides/chiron_1850-01-01_2150-01-01.bsp
c++ -std=c++17 -Iinclude examples/full_cpp.cpp build/libjpl_core.a -pthread -o full_cpp
./full_cpp ephemerides/de440s.bsp ephemerides/chiron_1850-01-01_2150-01-01.bsp
```

Вывод TSV, заголовок и первая строка (полные 18 строк в файлах ниже):

```text
body	longitude	latitude	declination	speed	retrograde
sun	280.36816537685814	0.00022740705197255243	-23.032489058347103	1.0194335684744149	0
```

`jpl_calculate()` записывает `jpl_coordinates` и возвращает код 0/1/2, а не JSON. C++ возвращает структуру координат. Для C контекст освобождается `jpl_destroy()`.

## Предварительная проверка и ошибка покрытия

```python
engine.require_calculation_coverage("venus", 2451545.0, 2451546.0)
incomplete = ephemeris(["ephemerides/de440s.bsp"])
try:
    incomplete.require_calculation_coverage("chiron", 2451545.0, 2451546.0)
except LookupError as error:
    print(type(error).__name__, str(error))
```

При контексте только с DE440s проверка Хирона выдаёт `LookupError`. PHP бросает исключение; C ABI возвращает `JPL_NO_COVERAGE` (2), текст доступен через `jpl_last_error()`. Не возвращайте нулевые координаты вместо ошибки.

Фактический вывод примера ошибки:

```text
LookupError no SPK coverage for target 20002060 at ET -87600.000083
```

## Файлы фактических ответов

- [python_full.json](../results/examples/python_full.json)
- [php_full.json](../results/examples/php_full.json)
- [c_full.tsv](../results/examples/c_full.tsv)
- [cpp_full.tsv](../results/examples/cpp_full.tsv)


## Полный и выборочный запросы RC3

```python
nodes = ["venus", "moon", "true_node"]
print(engine.calculate_selected_json(nodes, 2448778.920812315))
print(engine.calculate_all_json(2448778.920812315))
```

```php
$nodes = ["venus", "moon", "true_node"];
echo $engine->calculate_selected_json($nodes, 2448778.920812315);
echo $engine->calculate_all_json(2448778.920812315);
```

Фактический выборочный ответ Linux RC3 (JD TT 2448778.920812315):

```json
{
  "venus": {
    "longitude": 72.73696790079127,
    "latitude": -0.17333477432458977,
    "declination": 22.15386844417055,
    "speed": 1.2285409131655276,
    "retrograde": false
  },
  "moon": {
    "longitude": 132.38812097647386,
    "latitude": -3.5095376599160555,
    "declination": 13.715048740400528,
    "speed": 14.465142692946385,
    "retrograde": false
  },
  "true_node": {
    "longitude": 270.7275349981742,
    "latitude": 0,
    "declination": -23.438221169452095,
    "speed": 0.01882088613587766,
    "retrograde": false
  }
}
```

C и C++ также поддерживают полный и выборочный массив/JSON; см. [пакетный API](ru_batch_api.md) и `examples/selected_*`.

## Допустимые имена объектов для выборочного расчёта

Готовый одномерный массив из 18 допустимых имён (порядок полного ответа):

```json
[
  "sun", "moon", "mercury", "venus",
  "mars", "jupiter", "saturn", "uranus",
  "neptune", "pluto", "chiron", "mean_node",
  "true_node", "mean_lilith", "true_lilith", "interpolated_lilith",
  "mean_south_node", "true_south_node"
]
```

`mean_node` и `true_node` — средний и истинный **северные** лунные узлы. Южные узлы имеют отдельные имена `mean_south_node` и `true_south_node`. Названия трёх Лилит различаются: `mean_lilith`, `true_lilith`, `interpolated_lilith`. `chiron` требует собственного BSP; остальные точки не требуют файла Хирона. Все имена — ASCII, без пробелов, регистр не учитывается; на выходе ключи приводятся к нижнему регистру. Передавайте от 1 до 18 разных имён, без повторов. Неизвестное имя отклоняет весь запрос. Числовые NAIF ID допускаются в одиночном низкоуровневом интерфейсе, но не в этом массиве.

Python: `from jpl_ephemeris import BODY_IDS; supported_nodes = list(BODY_IDS)`.
PHP: `$supported_nodes = array_keys(\jpl\ephemeris::BODY_IDS);`.
Список также доступен в [supported_nodes.json](supported_nodes.json).

## Демонстрация PHP на хостинге

Готовый архив для проверки автономного PHP на обычном хостинге: [examples/JPL_PHP_HOSTING_DEMO_RC3.zip](../examples/JPL_PHP_HOSTING_DEMO_RC3.zip). Внутри — `test.php`, `all.php`, `selected.php`, необходимые BSP, примеры ожидаемых ответов и краткая инструкция `README_RU.txt`.
