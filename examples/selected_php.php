<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

/*----------------------------------------------------------------------*/
// Выборочный запрос не требует файла Хирона.
$data = $argv[1];
$engine = new \jpl\ephemeris([$data . '/de440s.bsp']);
$jd_tt = 2448778.920812315;
echo $engine->calculate_selected_json(['venus', 'moon', 'true_node'], $jd_tt), PHP_EOL;

// Полный каталог требует также эфемериды Хирона.
$engine->load($data . '/chiron_1850-01-01_2150-01-01.bsp');
echo $engine->calculate_all_json($jd_tt), PHP_EOL;
