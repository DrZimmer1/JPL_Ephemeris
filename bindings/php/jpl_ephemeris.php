<?php
declare(strict_types=1);
namespace jpl;
require_once __DIR__ . '/spk_reader.php';

/*----------------------------------------------------------------------*/
// Автономный расчётный контекст для PHP 8.x; даты JD TT.
class ephemeris
{
    public const BODY_IDS = [
        'sun' => 10, 'moon' => 301, 'mercury' => 199, 'venus' => 299,
        'mars' => 4, 'jupiter' => 5, 'saturn' => 6, 'uranus' => 7,
        'neptune' => 8, 'pluto' => 9, 'chiron' => 20002060,
        'mean_node' => -1, 'true_node' => -2, 'mean_lilith' => -3,
        'true_lilith' => -4, 'interpolated_lilith' => -5,
        'mean_south_node' => -6, 'true_south_node' => -7,
    ];
    private const MODEL_START_JD_TT = 2268923.5;
    private const MODEL_STOP_JD_TT = 2707579.5;
    private const RAD = M_PI / 180;
    private const ARCSEC = M_PI / 648000;
    private const LIGHT_SPEED = 299792.458;
    private const SOLAR_RADIUS = 695700.0;
    private const SOLAR_GRAVITY = 2.95325008;
    private const LUNAR_GRAVITY = 403503.2355022598;
    private ephemeris_data $data;
    private array $options;
    private array $coefficients;
    private array $orientation_cache = [];
    private array $apsides = [];

    // Опции соответствуют C++ в режиме IAU 2000B.
    public function __construct(array $paths = [], array $options = [])
    {
        $this->data = new ephemeris_data();
        $defaults = [
            'light_time' => true, 'solar_deflection' => true, 'aberration' => true,
            'nutation' => true, 'slow_step_minutes' => 20.0, 'fast_step_minutes' => 5.0,
        ];
        if (array_diff_key($options, $defaults)) {
            throw new \InvalidArgumentException('unknown calculation option');
        }
        $this->options = array_replace($defaults, $options);
        foreach (['light_time', 'solar_deflection', 'aberration', 'nutation'] as $key) {
            if (!is_bool($this->options[$key])) {
                throw new \InvalidArgumentException('calculation flags must be bool');
            }
        }
        foreach (['slow_step_minutes' => 160, 'fast_step_minutes' => 20] as $key => $maximum) {
            $step = $this->options[$key];
            if ((!is_int($step) && !is_float($step)) || !($step >= 1 && $step <= $maximum)) {
                throw new \InvalidArgumentException('derivative step outside supported range');
            }
        }
        $this->coefficients = require __DIR__ . '/coefficients.php';
        foreach ($paths as $path) {
            $this->load($path);
        }
    }

    // Подключает файл и сбрасывает кеш лунных апогеев.
    public function load(string $path): void
    {
        $this->data->load($path);
        $this->apsides = [];
    }

    // Возвращает барицентрическое состояние.
    public function state(int $target, float $epoch): array
    {
        return $this->data->state($target, $epoch);
    }

    // Проверяет доступность всей цепочки центров.
    public function require_coverage(int $target, float $start, float $stop): void
    {
        $this->data->require_coverage($target, $start, $stop);
    }

    // Указывает используемую модель ориентации.
    public static function orientation_model(): string
    {
        return 'IAU2006/2000B';
    }

    // Проверяет диапазон расчёта с консервативным запасом времени.
    public function require_calculation_coverage(int|string $target, float $start, float $stop): void
    {
        if (is_string($target)) {
            $target = self::BODY_IDS[strtolower($target)] ?? throw new \InvalidArgumentException('unknown body');
        }
        if (!is_finite($start) || !is_finite($stop) || $start > $stop) {
            throw new \InvalidArgumentException('invalid TT interval');
        }
        $derivative_margin = max($this->options['slow_step_minutes'], $this->options['fast_step_minutes']) / 1440;
        if ($start - $derivative_margin < self::MODEL_START_JD_TT ||
            $stop + $derivative_margin >= self::MODEL_STOP_JD_TT) {
            throw new \InvalidArgumentException('TT interval outside supported model interval (1500-2700)');
        }
        if (in_array($target, [-1, -3, -6], true)) {
            return;
        }
        if (($target <= 0 && !in_array($target, [-2, -4, -5, -7], true)) || $target === 399) {
            throw new \InvalidArgumentException('invalid target');
        }
        $margin = max($this->options['slow_step_minutes'], $this->options['fast_step_minutes']) / 1440;
        $first = $start - $margin;
        $last = $stop + $margin;
        if (in_array($target, [-2, -4, -5, -7], true)) {
            $lower = $target === -5 ? floor($first) - 65 : $first;
            $upper = $target === -5 ? floor($last) + 66 : $last;
            $this->data->require_coverage(301, self::tt_to_et($lower), self::tt_to_et($upper));
            $this->data->require_coverage(399, self::tt_to_et($lower), self::tt_to_et($upper));
            return;
        }
        $lower = self::tt_to_et($first);
        $upper = self::tt_to_et($last);
        $this->data->require_coverage(399, $lower, $upper);
        if ($this->options['solar_deflection'] && $target !== 10) {
            $this->data->require_coverage(10, $lower, $upper);
        }
        $this->data->require_coverage($target, $lower - ($this->options['light_time'] ? 86400 : 0), $upper);
    }

    /*----------------------------------------------------------------------*/
    // Операции с векторами и углами, единицы совпадают с C++.
    private static function normalize(float $angle): float
    {
        $value = fmod($angle, 360.0);
        return $value < 0 ? $value + 360 : $value;
    }

    // Возвращает кратчайшую знаковую разность углов.
    private static function difference(float $left, float $right): float
    {
        return self::normalize($left - $right + 180) - 180;
    }

    // Складывает декартовы векторы.
    private static function add(array $left, array $right): array
    {
        return [$left[0] + $right[0], $left[1] + $right[1], $left[2] + $right[2]];
    }

    // Вычитает декартовы векторы.
    private static function subtract(array $left, array $right): array
    {
        return [$left[0] - $right[0], $left[1] - $right[1], $left[2] - $right[2]];
    }

    // Умножает вектор на скаляр.
    private static function scale(array $value, float $factor): array
    {
        return [$value[0] * $factor, $value[1] * $factor, $value[2] * $factor];
    }

    // Вычисляет скалярное произведение.
    private static function dot(array $left, array $right): float
    {
        return $left[0] * $right[0] + $left[1] * $right[1] + $left[2] * $right[2];
    }

    // Возвращает длину вектора.
    private static function norm(array $value): float
    {
        return sqrt(self::dot($value, $value));
    }

    // Вычисляет векторное произведение.
    private static function cross(array $left, array $right): array
    {
        return [
            $left[1] * $right[2] - $left[2] * $right[1],
            $left[2] * $right[0] - $left[0] * $right[2],
            $left[0] * $right[1] - $left[1] * $right[0],
        ];
    }

    // Нормирует направление.
    private static function unit(array $value): array
    {
        $length = self::norm($value);
        if ($length <= 0) {
            throw new \RuntimeException('undefined direction');
        }
        return self::scale($value, 1 / $length);
    }

    // Поворачивает вокруг оси X.
    private static function rotate_x(array $value, float $angle): array
    {
        $cosine = cos($angle);
        $sine = sin($angle);
        return [$value[0], $cosine * $value[1] - $sine * $value[2], $sine * $value[1] + $cosine * $value[2]];
    }

    // Поворачивает вокруг оси Z.
    private static function rotate_z(array $value, float $angle): array
    {
        $cosine = cos($angle);
        $sine = sin($angle);
        return [$cosine * $value[0] - $sine * $value[1], $sine * $value[0] + $cosine * $value[1], $value[2]];
    }

    // Схема Горнера: коэффициенты по возрастанию степени.
    private static function polynomial(array $coefficients, float $time): float
    {
        $value = array_pop($coefficients);
        while ($coefficients) {
            $value = $value * $time + array_pop($coefficients);
        }
        return $value;
    }

    // Приближённое преобразование TT в TDB.
    public static function tt_to_et(float $jd_tt): float
    {
        if (!($jd_tt >= self::MODEL_START_JD_TT && $jd_tt < self::MODEL_STOP_JD_TT)) {
            throw new \InvalidArgumentException('TT epoch outside supported model interval (1500-2700)');
        }
        $time = ($jd_tt - 2451545) / 36525;
        $anomaly = (357.5277233 + 35999.05034 * $time) * self::RAD;
        return ($jd_tt - 2451545) * 86400 + 0.001657 * sin($anomaly) + 0.000022 * sin(2 * $anomaly);
    }

    /*----------------------------------------------------------------------*/
    // IAU 2006 и 77 членов IAU 2000B, кеш на 64 эпохи.
    private function orientation(float $jd_tt): array
    {
        $key = pack('d', $jd_tt);
        if (isset($this->orientation_cache[$key])) {
            return $this->orientation_cache[$key];
        }
        $julian_centuries = ($jd_tt - 2451545) / 36525;
        $axes = [
            self::polynomial([-.052928,10.556378,.4932044,-.00031238,-.000002788,.000000026], $julian_centuries) * self::ARCSEC,
            self::polynomial([84381.412819,-46.811016,.0511268,.00053289,-.000000440,-.0000000176], $julian_centuries) * self::ARCSEC,
            self::polynomial([-.041775,5038.481484,1.5584175,-.00018522,-.000026452,-.0000000148], $julian_centuries) * self::ARCSEC,
            self::polynomial([84381.406,-46.836769,-.0001831,.00200340,-.000000576,-.0000000434], $julian_centuries) * self::ARCSEC,
        ];
        $arguments = [
            self::normalize((485868.249036 + 1717915923.2178 * $julian_centuries) / 3600) * self::RAD,
            self::normalize((1287104.79305 + 129596581.0481 * $julian_centuries) / 3600) * self::RAD,
            self::normalize((335779.526232 + 1739527262.8478 * $julian_centuries) / 3600) * self::RAD,
            self::normalize((1072260.70369 + 1602961601.2090 * $julian_centuries) / 3600) * self::RAD,
            self::normalize((450160.398036 - 6962890.5431 * $julian_centuries) / 3600) * self::RAD,
        ];
        $longitude = $obliquity = 0.0;
        foreach (array_reverse($this->coefficients['nutation_terms']) as $row) {
            $phase = 0.0;
            for ($i = 0; $i < 5; ++$i) {
                $phase += $row[$i] * $arguments[$i];
            }
            $longitude += ($row[5] + $row[6] * $julian_centuries) * sin($phase) + $row[7] * cos($phase);
            $obliquity += ($row[8] + $row[9] * $julian_centuries) * cos($phase) + $row[10] * sin($phase);
        }
        $axes[] = ($longitude / 1e7 - .000135) * self::ARCSEC;
        $axes[] = ($obliquity / 1e7 + .000388) * self::ARCSEC;
        if (count($this->orientation_cache) >= 64) {
            unset($this->orientation_cache[array_key_first($this->orientation_cache)]);
        }
        $this->orientation_cache[$key] = $axes;
        return $axes;
    }

    // Вращает ICRS в эклиптику даты.
    private static function to_ecliptic(array $value, array $axes, bool $nutation): array
    {
        return self::rotate_z(self::rotate_x(self::rotate_z($value, -$axes[0]), -$axes[1]),
            $axes[2] + ($nutation ? $axes[4] : 0));
    }

    // Вычисляет долготу, широту и склонение.
    private static function to_angles(array $value, array $axes, bool $nutation): array
    {
        if (self::norm($value) <= 0) {
            throw new \RuntimeException('undefined direction');
        }
        $equatorial = self::rotate_x($value, $axes[3] + ($nutation ? $axes[5] : 0));
        return [
            'longitude' => self::normalize(atan2($value[1], $value[0]) / self::RAD),
            'latitude' => atan2($value[2], hypot($value[0], $value[1])) / self::RAD,
            'declination' => atan2($equatorial[2], hypot($equatorial[0], $equatorial[1])) / self::RAD,
        ];
    }

    /*----------------------------------------------------------------------*/
    // Световые поправки: распределённая масса Солнца и аберрация.
    private function mass_factor(float $impact): float
    {
        if ($impact >= 1) {
            return 1 / ($impact * $impact);
        }
        $impact = max(0.0, $impact);
        $index = min((int)($impact * 256), 255);
        $offset = $impact - $index / 256;
        $row = $this->coefficients['solar_mass'][$index];
        return (($row[3] * $offset + $row[2]) * $offset + $row[1]) * $offset + $row[0];
    }

    private function bend_light(array $direction, array $observer, array $emitter, array $sun): array
    {
        $observer_radius = self::subtract($observer, $sun);
        $emitter_radius = self::subtract($emitter, $sun);
        $distance = self::norm($observer_radius);
        $source_distance = self::norm($emitter_radius);
        if ($distance <= self::SOLAR_RADIUS || $source_distance <= self::SOLAR_RADIUS) {
            return $direction;
        }
        $observer_unit = self::scale($observer_radius, 1 / $distance);
        $emitter_unit = self::scale($emitter_radius, 1 / $source_distance);
        $sum = self::add($emitter_unit, $observer_unit);
        $denominator = .5 * self::dot($sum, $sum);
        $limb = self::SOLAR_RADIUS * self::norm(self::subtract($emitter, $observer)) / ($distance * $source_distance);
        $limb_denominator = .5 * $limb * $limb;
        if ($limb_denominator <= 0) {
            return $direction;
        }
        $factor = $denominator < $limb_denominator
            ? $this->mass_factor(sqrt($denominator / $limb_denominator)) / $limb_denominator
            : 1 / $denominator;
        return self::unit(self::add($direction,
            self::scale(self::cross($direction, self::cross($observer_unit, $emitter_unit)), self::SOLAR_GRAVITY / $distance * $factor)));
    }

    // Вычисляет релятивистскую аберрацию.
    private static function aberration(array $direction, array $velocity): array
    {
        $beta = self::scale($velocity, 1 / self::LIGHT_SPEED);
        $squared = self::dot($beta, $beta);
        $projection = self::dot($direction, $beta);
        if ($squared >= 1) {
            throw new \RuntimeException('invalid observer velocity');
        }
        $factor = sqrt(1 - $squared);
        return self::scale(self::add(self::scale($direction, $factor),
            self::scale($beta, 1 + $projection / (1 + $factor))), 1 / (1 + $projection));
    }

    // Видимое геоцентрическое положение физического объекта.
    private function calculate_apparent_body(float $jd_tt, int $target): array
    {
        $epoch = self::tt_to_et($jd_tt);
        $earth = $this->data->state(399, $epoch);
        $emission = $epoch;
        for ($i = 0; $i < 8; ++$i) {
            $displacement = self::subtract($this->data->state($target, $emission), $earth);
            if (!$this->options['light_time']) {
                break;
            }
            $next = $epoch - self::norm($displacement) / self::LIGHT_SPEED;
            if (abs($next - $emission) < 1e-6) {
                break;
            }
            $emission = $next;
        }
        $direction = self::unit($displacement);
        if ($this->options['solar_deflection'] && $target !== 10) {
            $direction = $this->bend_light($direction, $earth, self::add($earth, $displacement), $this->data->state(10, $epoch));
        }
        if ($this->options['aberration']) {
            $direction = self::aberration($direction, array_slice($earth, 3));
        }
        $axes = $this->orientation($jd_tt);
        return self::to_angles(self::to_ecliptic($direction, $axes, $this->options['nutation']), $axes, $this->options['nutation']);
    }

    /*----------------------------------------------------------------------*/
    // Лунные точки: средние элементы и оскулирующая орбита.
    private function mean_lunar(float $jd_tt, int $target): array
    {
        $julian_centuries = ($jd_tt - 2451545) / 36525;
        $node = self::polynomial([450160.398036,-6962890.5431,7.4722,.007702,-.00005939], $julian_centuries) / 3600;
        $latitude_arg = self::polynomial([335779.526232,1739527262.8478,-12.7512,-.001037,.00000417], $julian_centuries) / 3600;
        $anomaly = self::polynomial([485868.249036,1717915923.2178,31.8792,.051635,-.00024470], $julian_centuries) / 3600;
        $direction = [1.0, 0.0, 0.0];
        if ($target === -3) {
            $direction = self::rotate_x(self::rotate_z($direction, self::normalize($latitude_arg - $anomaly + 180) * self::RAD), 5.1453964 * self::RAD);
        } elseif ($target === -6) {
            $direction = self::scale($direction, -1);
        }
        $axes = $this->orientation($jd_tt);
        return self::to_angles(self::rotate_z($direction, self::normalize($node) * self::RAD + ($this->options['nutation'] ? $axes[4] : 0)), $axes, $this->options['nutation']);
    }

    // Вычисляет узлы и оскулирующий апогей.
    private function lunar_point(float $jd_tt, int $target): array
    {
        $moon = $this->data->relative(301, 399, self::tt_to_et($jd_tt));
        $axes = $this->orientation($jd_tt);
        $radius = self::to_ecliptic($moon, $axes, false);
        $velocity = self::to_ecliptic(array_slice($moon, 3), $axes, false);
        $momentum = self::cross($radius, $velocity);
        if ($target === -2 || $target === -7) {
            $direction = [-$momentum[1], $momentum[0], 0.0];
            if ($target === -7) {
                $direction = self::scale($direction, -1);
            }
        } else {
            $direction = self::scale(self::subtract(self::scale(self::cross($velocity, $momentum), 1 / self::LUNAR_GRAVITY), self::unit($radius)), -1);
        }
        return self::to_angles(self::rotate_z($direction, $this->options['nutation'] ? $axes[4] : 0), $axes, $this->options['nutation']);
    }

    /*----------------------------------------------------------------------*/
    // Реальные апогеи: радиальная скорость меняет знак с плюса на минус.
    private function radial_rate(float $jd_tt): float
    {
        $moon = $this->data->relative(301, 399, self::tt_to_et($jd_tt));
        return self::dot($moon, array_slice($moon, 3)) / self::norm($moon);
    }

    // Уточняет момент апогея делением пополам.
    private function apogee_root(float $low, float $high): array
    {
        if ($this->radial_rate($low) < 0 || $this->radial_rate($high) > 0) {
            throw new \RuntimeException('invalid apogee bracket');
        }
        for ($i = 0; $i < 45 && $high - $low > 1e-8; ++$i) {
            $middle = ($low + $high) / 2;
            if ($this->radial_rate($middle) > 0) {
                $low = $middle;
            } else {
                $high = $middle;
            }
        }
        $jd_tt = ($low + $high) / 2;
        $axes = $this->orientation($jd_tt);
        $angles = self::to_angles(self::to_ecliptic($this->data->relative(301, 399, self::tt_to_et($jd_tt)), $axes, false), $axes, false);
        return [$jd_tt, $angles['longitude'], $angles['latitude']];
    }

    // Определяет четыре соседних апогея для интерполяции C².
    private function apogee_window(float $jd_tt): array
    {
        if ($this->apsides && $this->apsides[1][0] <= $jd_tt && $jd_tt <= $this->apsides[2][0]) {
            return $this->apsides;
        }
        $roots = [];
        $low = floor($jd_tt) - 65;
        $rate = $this->radial_rate($low);
        for ($i = 1; $i <= 131; ++$i) {
            $high = $low + 1;
            $next_rate = $this->radial_rate($high);
            if ($rate > 0 && $next_rate <= 0) {
                $roots[] = $this->apogee_root($low, $high);
            }
            $low = $high;
            $rate = $next_rate;
        }
        $next = 0;
        while (isset($roots[$next]) && $roots[$next][0] <= $jd_tt) {
            ++$next;
        }
        if ($next < 2 || count($roots) - $next < 2) {
            throw new \RuntimeException('insufficient apogee coverage');
        }
        $this->apsides = array_slice($roots, $next - 2, 4);
        return $this->apsides;
    }

    // Общие производные в узлах обеспечивают гладкость соседних полиномов.
    private static function quintic(array $times, array $values, float $jd_tt): float
    {
        $node_derivatives = static function (int $i) use ($times, $values): array {
            $left = $times[$i] - $times[$i - 1];
            $right = $times[$i + 1] - $times[$i];
            $left_slope = ($values[$i] - $values[$i - 1]) / $left;
            $right_slope = ($values[$i + 1] - $values[$i]) / $right;
            return [($right * $left_slope + $left * $right_slope) / ($left + $right), 2 * ($right_slope - $left_slope) / ($left + $right)];
        };
        $width = $times[2] - $times[1];
        $fraction = ($jd_tt - $times[1]) / $width;
        $start = $node_derivatives(1);
        $stop = $node_derivatives(2);
        $c0 = $values[1];
        $c1 = $width * $start[0];
        $c2 = .5 * $width * $width * $start[1];
        $gap = $values[2] - $c0 - $c1 - $c2;
        $slope = $width * $stop[0] - $c1 - 2 * $c2;
        $curvature = $width * $width * $stop[1] - 2 * $c2;
        return self::polynomial([$c0, $c1, $c2,
            10 * $gap - 4 * $slope + .5 * $curvature,
            -15 * $gap + 7 * $slope - $curvature,
            6 * $gap - 3 * $slope + .5 * $curvature], $fraction);
    }

    // Интерполирует координаты между реальными апогеями.
    private function interpolate_lunar_apogee(float $jd_tt): array
    {
        $window = $this->apogee_window($jd_tt);
        $times = array_column($window, 0);
        $latitude = array_column($window, 2);
        $longitude = [$window[0][1]];
        for ($i = 1; $i < 4; ++$i) {
            $longitude[] = $longitude[$i - 1] + self::difference($window[$i][1], $window[$i - 1][1]);
        }
        $axes = $this->orientation($jd_tt);
        $lon = self::quintic($times, $longitude, $jd_tt) * self::RAD + ($this->options['nutation'] ? $axes[4] : 0);
        $lat = self::quintic($times, $latitude, $jd_tt) * self::RAD;
        return self::to_angles([cos($lat) * cos($lon), cos($lat) * sin($lon), sin($lat)], $axes, $this->options['nutation']);
    }

    /*----------------------------------------------------------------------*/
    // Диспетчер физических объектов и условных точек.
    public function point(float $jd_tt, int $target): array
    {
        if (!($jd_tt >= self::MODEL_START_JD_TT && $jd_tt < self::MODEL_STOP_JD_TT)) {
            throw new \InvalidArgumentException('TT epoch outside supported model interval (1500-2700)');
        }
        if (in_array($target, [-1, -3, -6], true)) {
            return $this->mean_lunar($jd_tt, $target);
        }
        if (in_array($target, [-2, -4, -7], true)) {
            return $this->lunar_point($jd_tt, $target);
        }
        if ($target === -5) {
            return $this->interpolate_lunar_apogee($jd_tt);
        }
        if ($target <= 0 || $target === 399) {
            throw new \InvalidArgumentException('invalid geocentric target');
        }
        return $this->calculate_apparent_body($jd_tt, $target);
    }

    // Возвращает все углы, скорость в градусах/сутки и флаг ретро.
    public function calculate(int|string $target, float $jd_tt): array
    {
        if (is_string($target)) {
            $target = self::BODY_IDS[strtolower($target)] ?? throw new \InvalidArgumentException('unknown body');
        }
        $result = $this->point($jd_tt, $target);
        $rapid = in_array($target, [301, -2, -4, -7], true);
        $step = $this->options[$rapid ? 'fast_step_minutes' : 'slow_step_minutes'] / 1440;
        $outer_left = $jd_tt - $step;
        $outer_right = $jd_tt + $step;
        $inner_left = $jd_tt - $step / 2;
        $inner_right = $jd_tt + $step / 2;
        if (!($outer_left < $inner_left && $inner_left < $inner_right && $inner_right < $outer_right)) {
            throw new \InvalidArgumentException('derivative step below JD resolution');
        }

        /*----------------------------------------------------------------------*/
        // Центральные разности с фактическим шагом по юлианской дате.
        $outer = self::difference(
            $this->point($outer_right, $target)['longitude'],
            $this->point($outer_left, $target)['longitude']
        ) / ($outer_right - $outer_left);
        $inner = self::difference(
            $this->point($inner_right, $target)['longitude'],
            $this->point($inner_left, $target)['longitude']
        ) / ($inner_right - $inner_left);
        $ratio = (($outer_right - $outer_left) / ($inner_right - $inner_left)) ** 2;
        $result['speed'] = ($ratio * $inner - $outer) / ($ratio - 1);
        $result['retrograde'] = $result['speed'] < 0;
        return $result;
    }

    /*----------------------------------------------------------------------*/
    // Проверяет список имён и рассчитывает только запрошенные точки.
    public function calculate_selected(array $names, float $jd_tt): array
    {
        $requested = [];
        $objects = [];
        if (count($names) < 1 || count($names) > count(self::BODY_IDS)
            || array_keys($names) !== range(0, count($names) - 1)) {
            throw new \InvalidArgumentException('body list must contain 1..18 names');
        }

        /*----------------------------------------------------------------------*/
        // Нормализация и валидация до начала расчёта.
        foreach ($names as $name) {
            if (!is_string($name)) {
                throw new \InvalidArgumentException('body name must be a string');
            }
            $normalized = strtolower($name);
            if (!isset(self::BODY_IDS[$normalized])) {
                throw new \InvalidArgumentException('unknown body: ' . $name);
            }
            if (isset($requested[$normalized])) {
                throw new \InvalidArgumentException('duplicate body: ' . $name);
            }
            $requested[$normalized] = self::BODY_IDS[$normalized];
        }
        foreach ($requested as $target) {
            $this->require_calculation_coverage($target, $jd_tt, $jd_tt);
        }

        /*----------------------------------------------------------------------*/
        // Возвращает объекты в порядке запроса, не вычисляя остальные точки.
        foreach ($requested as $name => $target) {
            $objects[$name] = $this->calculate($target, $jd_tt);
        }
        return $objects;
    }

    // Возвращает выборочный набор в виде JSON.
    public function calculate_selected_json(array $names, float $jd_tt): string
    {
        return json_encode($this->calculate_selected($names, $jd_tt),
            JSON_PRETTY_PRINT | JSON_UNESCAPED_UNICODE | JSON_THROW_ON_ERROR);
    }

    // Возвращает полный штатный каталог.
    public function calculate_all(float $jd_tt): array
    {
        return $this->calculate_selected(array_keys(self::BODY_IDS), $jd_tt);
    }

    // Возвращает полный набор координат в виде JSON-строки.
    public function calculate_all_json(float $jd_tt): string
    {
        return $this->calculate_selected_json(array_keys(self::BODY_IDS), $jd_tt);
    }
}
