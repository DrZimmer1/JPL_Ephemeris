# Пакетный API 0.1.2 RC3

Пять операций: одиночный `calculate`, полный `calculate_all`, полный `calculate_all_json`, выборочный `calculate_selected`, выборочный `calculate_selected_json`. Все высокоуровневые даты — JD TT, не Unix timestamp. Каждый объект содержит `longitude`, `latitude`, `declination` (градусы), `speed` (градусы/сутки), `retrograde` (булев). Результаты геоцентрические, тропические. Дома и аспекты не вычисляются.

## PHP и Python

```php
$objects = $engine->calculate_selected(['venus', 'moon', 'true_node'], $jd_tt);
echo $engine->calculate_selected_json(['venus', 'moon', 'true_node'], $jd_tt);
echo $engine->calculate_all_json($jd_tt);
```

```python
objects = engine.calculate_selected(['venus', 'moon', 'true_node'], jd_tt)
print(engine.calculate_selected_json(['venus', 'moon', 'true_node'], jd_tt))
print(engine.calculate_all_json(jd_tt))
```

PHP требует индексированный список строк; Python — list или tuple строк. Порядок сохраняется, имена приводятся к нижнему регистру ASCII. От 1 до 18 имён, без повторов, пробелов и неизвестных ключей. Полный каталог: sun, moon, mercury, venus, mars, jupiter, saturn, uranus, neptune, pluto, chiron, mean_node, true_node, mean_lilith, true_lilith, interpolated_lilith, mean_south_node, true_south_node. Для выборочного запроса Хирон нужен только если запрошен; требуются данные всех зависимых центров и световых поправок. Проверка покрытия консервативна, как в RC2. При ошибке весь запрос отклоняется.

## C++17

```cpp
const auto objects = engine.calculate_selected(jd_tt, {"venus", "moon", "true_node"});
const auto json = engine.calculate_selected_json(jd_tt, {"venus", "moon", "true_node"});
const auto full = engine.calculate_all(jd_tt);
const auto full_json = engine.calculate_all_json(jd_tt);
```

`coordinate_batch` — вектор `named_coordinates`, поля `name`, `value`. Имена указывают на статический каталог; их не освобождают. JSON — `std::string`. Исключения C++ при ошибке.

## C ABI

```c
const char* names[] = {"venus", "moon", "true_node"};
jpl_named_coordinates selected[3];
int status = jpl_calculate_selected(ctx, jd_tt, names, 3, selected, 3);
char* json = NULL;
status = jpl_calculate_selected_json(ctx, jd_tt, names, 3, &json);
if (status == JPL_OK) { puts(json); jpl_free_json(json); json = NULL; }
```

Полный массив: `jpl_calculate_all(ctx, jd_tt, output, JPL_STANDARD_BODY_COUNT)`, где `output` — массив из минимум 18 структур. Полный JSON: `jpl_calculate_all_json(ctx, jd_tt, &json)`. Для JSON слот должен быть инициализирован NULL; буфер освобождает только `jpl_free_json` из той же библиотеки. Для массива память выделяет вызывающая сторона. `name` — статическая строка библиотеки, не освобождать; действительна до выгрузки библиотеки. На ошибке массив и слот не меняются. `jpl_last_error()` — сообщение; коды 0/1/2 сохранены. ABI 1 расширен аддитивно пятью экспортами, старые сигнатуры и структуры не менялись. Для новых функций требуется новая библиотека, старые бинарники их не экспортируют. C++ потребителей следует пересобрать из-за изменения заголовков и версии.

Примеры всех четырёх языков: `examples/selected_*`. Проверки: `tests/acceptance/check_batch.py`, `tests/selected_api.php`, `tests/acceptance/android/native_acceptance.cpp`.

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
