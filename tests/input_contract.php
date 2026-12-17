<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

/*----------------------------------------------------------------------*/
// Проверяет, что неверные параметры не преобразуются молча.
function expect_invalid(callable $operation): void
{
    try {
        $operation();
    } catch (\InvalidArgumentException $error) {
        return;
    }
    throw new \RuntimeException('expected invalid argument');
}

foreach (['false', 0, 1, null] as $value) {
    expect_invalid(fn() => new \jpl\ephemeris([], ['nutation' => $value]));
}
foreach ([0, 0.5, 161, 100000, NAN, INF, true, '5'] as $value) {
    expect_invalid(fn() => new \jpl\ephemeris([], ['slow_step_minutes' => $value]));
}
expect_invalid(fn() => new \jpl\ephemeris([], ['fast_step_minutes' => 21]));
$engine = new \jpl\ephemeris();
expect_invalid(fn() => $engine->calculate('mean_node', 100000000));
expect_invalid(fn() => $engine->require_calculation_coverage('mean_node', 100000000, 100000001));
echo "PHP input contract PASS\n";
