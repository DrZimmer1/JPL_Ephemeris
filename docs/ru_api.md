# Интерфейсы библиотеки

Дата высокоуровневого расчёта — юлианская дата TT. Низкоуровневый `state` принимает секунды TDB от J2000 (JD 2451545.0). Преобразование UTC, календаря, часового пояса и исторического ΔT выполняется вызывающим приложением. Результат: `longitude`, `latitude`, `declination` в градусах, `speed` в градусах/сутки, `retrograde` — признак отрицательной скорости. Сырые координаты и скорости — км и км/с, барицентрические ICRS/J2000.

## Python

```python
from jpl_ephemeris import ephemeris

engine = ephemeris(['ephemerides/de440s.bsp',
                    'ephemerides/chiron_1850-01-01_2150-01-01.bsp'])
engine.require_calculation_coverage('venus', 2461041.5, 2461318.5)
print(engine.calculate('venus', 2451545.0))
print(engine.calculate_all_json(2451545.0))
print(engine.state(399, 0.0))
print(engine.orientation_model())
```

`LookupError` — недостаточное покрытие, `RuntimeError` — ошибка формата/расчёта. `load(path)` добавляет файл, а не очищает контекст; последний подходящий сегмент имеет приоритет. Для смены поколения создавайте новый экземпляр.

## PHP

```php
<?php
require_once __DIR__ . '/bindings/php/jpl_ephemeris.php';
$engine = new \jpl\ephemeris([
    __DIR__ . '/ephemerides/de440s.bsp',
    __DIR__ . '/ephemerides/chiron_1850-01-01_2150-01-01.bsp',
]);
$engine->require_calculation_coverage('venus', 2461041.5, 2461318.5);
echo $engine->calculate_all_json(2451545.0);
```

Настройки передаются вторым аргументом, ассоциативным массивом. Храните файлы вне публичного каталога сайта. PHP всегда читает блоками; настройка `memory_limit` контекста относится только к C++ и Python. Ловите исключения, не отдавайте клиенту файловые пути.

## C++

```cpp
#include "astronomy.hpp"

int main() {
    jpl::ephemeris data;
    data.load("ephemerides/de440s.bsp");
    jpl::astronomy engine(data);
    engine.require_coverage(2451545.0, 2451546.0, 299);
    const auto venus = engine.calculate(2451545.0, 299);
    return venus.retrograde ? 1 : 0;
}
```


## C ABI

Заголовок `include/jpl_c.h`: `jpl_create(NULL)` создаёт стандартный контекст; `jpl_load`, `jpl_state`, `jpl_require_coverage`, `jpl_require_calculation_coverage`, `jpl_calculate`, `jpl_destroy`. Код 0 — успех, 2 — отсутствие покрытия, 1 — иная ошибка. `jpl_last_error()` возвращает сообщение текущего потока; копируйте его до следующего вызова. Контекст освобождает вызывающая сторона. Не уничтожайте контекст во время выполняющегося вызова.

## Идентификаторы

Солнце 10, Луна 301, Меркурий 199, Венера 299, Марс 4, Юпитер 5, Сатурн 6, Уран 7, Нептун 8, Плутон 9, Хирон 20002060. Для внешних планет используются барицентры систем, как в стандартных планетарных BSP. Средний/истинный северный узел -1/-2, средняя/истинная/интерполированная Лилит -3/-4/-5, южные узлы -6/-7. Для произвольного физического тела передавайте NAIF ID, если его цепочка центров доступна. Узлы и Лилит не являются физическими телами; `state()` для них не определён.

`astronomy` хранит снимок каталога BSP через shared_ptr на неизменяемые читалки. Создание снимка и исходный `load()` не должны выполняться одновременно. C ABI `jpl_load()` заменяет снимок транзакционно; `jpl_abi_version()` возвращает 1, Windows cdecl. Python проверяет типы опций, PHP принимает строго bool. Интервал модели: 1500–2700 TT, сырые состояния не ограничиваются.

Полный пример всех 18 объектов, пяти полей и сырых векторов: [примеры](ru_examples.md).


## Пакетные запросы

Все четыре интерфейса поддерживают полный и выборочный запросы. Пять новых экспортов C ABI добавлены без изменения старых сигнатур. Полный контракт, управление памятью и примеры: [пакетный API](ru_batch_api.md).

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
