<?php
declare(strict_types=1);
require_once __DIR__ . '/../bindings/php/jpl_ephemeris.php';

// Один контекст на весь набор проверок; строки запроса в JSON.
$engine = new jpl\ephemeris(array_slice($argv, 1));
while (($line = fgets(STDIN)) !== false) {
    $request = json_decode($line, true, 512, JSON_THROW_ON_ERROR);
    $result = $request['mode'] === 'state'
        ? $engine->state($request['target'], $request['time'])
        : $engine->calculate($request['target'], $request['time']);
    echo json_encode($result, JSON_THROW_ON_ERROR | JSON_PRESERVE_ZERO_FRACTION) . "\n";
}
