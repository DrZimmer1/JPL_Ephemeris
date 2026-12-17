# Contribution rules / Правила изменений

Use UTF-8 and four spaces. Local functions, classes and variables use snake_case; constants use UPPER_SNAKE_CASE. External API symbols follow the upstream ABI. This is an explicit project convention, including Python and PHP class names. Mathematical index names may be short when their scope is clear.

Русские комментарии кратко объясняют контракт метода и смысл нетривиального блока. Не переносите объявления через границы времени жизни объектов C++ и не меняйте порядок операций с плавающей точкой без численной проверки. Для новой модели нужны ссылки на исходные формулы, отдельные пороги и тесты. Не включайте частные приложения, эфемериды, ключи, временные файлы и непроверенные бинарники в публичный репозиторий.

Run CTest, `tests/input_contract.py`, `tests/smoke.py`, `tests/run_qa.py` and the portable checks before release. Keep results, source hashes, data hashes and platform status separate. Do not loosen tolerances to hide a regression.
