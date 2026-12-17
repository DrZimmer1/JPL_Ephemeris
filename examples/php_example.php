<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

$engine = new \jpl\ephemeris([$argv[1]]);
$engine->require_calculation_coverage('venus', 2451545.0, 2451545.0);
echo json_encode($engine->calculate('venus', 2451545.0)), PHP_EOL;
