<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

/*----------------------------------------------------------------------*/
// Проверяет штатный набор и тождественность одиночного и пакетного вызовов.
$data_dir = $argv[1];
$paths = [
    $data_dir . '/de440s.bsp',
    $data_dir . '/chiron_1850-01-01_2150-01-01.bsp',
];
$epochs = [2451545.0, 2448778.920812315, 2461192.8139951853];
$engine = new \jpl\ephemeris($paths);
$results = [];
$missing_chiron_rejected = true;
foreach ($epochs as $jd_tt) {
    $objects = $engine->calculate_all($jd_tt);
    if (array_keys($objects) !== array_keys(\jpl\ephemeris::BODY_IDS)
        || json_decode($engine->calculate_all_json($jd_tt), true, 512, JSON_THROW_ON_ERROR) != $objects) {
        throw new RuntimeException('batch schema or JSON mismatch');
    }
    foreach ($objects as $name => $point) {
        if ($engine->calculate($name, $jd_tt) !== $point || !is_bool($point['retrograde'])) {
            throw new RuntimeException('single and batch mismatch');
        }
    }
    $results[] = $objects;
}
/*----------------------------------------------------------------------*/
// Неполный набор данных не должен выдавать частичный ответ.
$incomplete = new \jpl\ephemeris([$paths[0]]);
foreach (['calculate_all', 'calculate_all_json'] as $method) {
    try {
        $incomplete->$method($epochs[0]);
        $missing_chiron_rejected = false;
    } catch (\jpl\coverage_error $error) {
        // Ожидаемый отказ при отсутствии данных Хирона.
    }
}
if (!$missing_chiron_rejected) {
    throw new RuntimeException('missing Chiron was not rejected');
}
echo json_encode(['objects' => $results, 'missing_chiron_rejected' => true], JSON_THROW_ON_ERROR);
