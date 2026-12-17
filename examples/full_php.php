<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

/*----------------------------------------------------------------------*/
// Пути берутся из доверенной конфигурации, а не HTTP-параметров.
if ($argc !== 2) {
    fwrite(STDERR, "Usage: php examples/full_php.php DATA_DIR\n");
    exit(2);
}
$data_dir = $argv[1];
$jd_tt = 2451545.0;
$engine = new \jpl\ephemeris([
    $data_dir . '/de440s.bsp',
    $data_dir . '/chiron_1850-01-01_2150-01-01.bsp',
]);
/*----------------------------------------------------------------------*/
// Получаем полный набор одним вызовом библиотеки.
$objects = $engine->calculate_all($jd_tt);
$result = [
    'jd_tt' => $jd_tt,
    'orientation_model' => $engine->orientation_model(),
    'objects' => $objects,
    'earth_state_et_0' => $engine->state(399, 0.0),
];
echo json_encode($result, JSON_PRETTY_PRINT | JSON_THROW_ON_ERROR), PHP_EOL;
