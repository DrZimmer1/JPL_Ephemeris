<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

/*----------------------------------------------------------------------*/
// Сравнивает выборочные запросы с одиночными и полными расчётами.
$data = $argv[1];
$paths = [$data . '/de440s.bsp', $data . '/chiron_1850-01-01_2150-01-01.bsp'];
$engine = new \jpl\ephemeris($paths);
$epochs = [2451545.0, 2448778.920812315, 2461192.8139951853];
$selections = [['VENUS', 'moon', 'true_node'], ['chiron'], ['mean_south_node', 'sun', 'interpolated_lilith'],
               array_reverse(array_keys(\jpl\ephemeris::BODY_IDS))];
$results = [];
foreach ($epochs as $jd_tt) {
    foreach ($selections as $names) {
        $points = $engine->calculate_selected($names, $jd_tt);
        if (array_keys($points) !== array_map('strtolower', $names)
            || json_decode($engine->calculate_selected_json($names, $jd_tt), true, 512, JSON_THROW_ON_ERROR) != $points) {
            throw new RuntimeException('selected schema or JSON mismatch');
        }
        foreach ($points as $name => $point) {
            if ($engine->calculate($name, $jd_tt) !== $point) {
                throw new RuntimeException('selected coordinates mismatch');
            }
        }
        $results[] = $points;
    }
}
/*----------------------------------------------------------------------*/
// Проверка невалидного запроса и отсутствующих эфемерид.
$error_checks = 0;
foreach ([[], ['venus', 'VENUS'], ['venus', 'unknown'], [['venus']], [1], ['name' => 'venus'],
          ["venus\0extra"], array_fill(0, 19, 'venus')] as $names) {
    foreach (['calculate_selected', 'calculate_selected_json'] as $method) {
        try {
            $engine->$method($names, $epochs[0]);
        } catch (InvalidArgumentException $error) {
            ++$error_checks;
            continue;
        }
        throw new RuntimeException('invalid batch accepted');
    }
}
$incomplete = new \jpl\ephemeris([$paths[0]]);
if (array_keys($incomplete->calculate_selected(['venus', 'moon'], $epochs[0])) !== ['venus', 'moon']) {
    throw new RuntimeException('unrequested Chiron required');
}
try {
    $incomplete->calculate_selected(['venus', 'chiron'], $epochs[0]);
} catch (Throwable $error) {
    ++$error_checks;
    echo json_encode(['status' => 'PASS', 'error_checks' => $error_checks, 'objects' => $results], JSON_THROW_ON_ERROR);
    exit(0);
}
throw new RuntimeException('missing Chiron accepted');
