<?php
declare(strict_types=1);

namespace jpl;

/*----------------------------------------------------------------------*/
// Ошибка покрытия содержит проблемный объект и эпоху TDB.
class coverage_error extends \RuntimeException
{
    public int $target;
    public float $epoch;

    public function __construct(int $target, float $epoch)
    {
        $this->target = $target;
        $this->epoch = $epoch;
        parent::__construct("no SPK coverage for target $target at ET $epoch");
    }
}

/*----------------------------------------------------------------------*/
// Работа с DAF без загрузки всего файла в память PHP.
class spk_kernel
{
    private const PAGE_SIZE = 65536;
    private const PAGE_COUNT = 8;
    private $file;
    private int $size;
    private bool $little_endian;
    private array $pages = [];
    private array $segments = [];

    // Читает заголовок и цепочку записей с описаниями сегментов.
    public function __construct(string $path)
    {
        if (PHP_INT_SIZE < 8) {
            throw new \RuntimeException('64-bit PHP required');
        }
        if (!is_file($path) || !is_readable($path) || str_contains($path, '://')) {
            throw new \RuntimeException('SPK path must be a readable local file');
        }
        $this->file = @fopen($path, 'rb');
        if ($this->file === false) {
            throw new \RuntimeException("cannot open SPK: $path");
        }
        $this->size = fstat($this->file)['size'];
        $header = $this->read_at(0, 96);
        if (substr($header, 0, 8) !== 'DAF/SPK ') {
            throw new \RuntimeException('not DAF/SPK');
        }
        $encoding = substr($header, 88, 8);
        if ($encoding !== 'LTL-IEEE' && $encoding !== 'BIG-IEEE') {
            throw new \RuntimeException('unsupported DAF encoding');
        }
        $this->little_endian = $encoding === 'LTL-IEEE';
        if ($this->read_i32(8) !== 2 || $this->read_i32(12) !== 6) {
            throw new \RuntimeException('invalid SPK ND/NI');
        }
        $record = $this->read_i32(76);
        $visited = [];
        while ($record !== 0) {
            if ($record < 2 || $record > intdiv($this->size, 1024) || isset($visited[$record])) {
                throw new \RuntimeException('invalid DAF summary chain');
            }
            $visited[$record] = true;
            $offset = ($record - 1) * 1024;
            $next = $this->checked_count($this->read_f64($offset), intdiv($this->size, 1024));
            $count = $this->checked_count($this->read_f64($offset + 16), 25);
            for ($i = 0; $i < $count; ++$i) {
                $pos = $offset + 24 + 40 * $i;
                $segment = [
                    'start' => $this->read_f64($pos),
                    'stop' => $this->read_f64($pos + 8),
                    'target' => $this->read_i32($pos + 16),
                    'center' => $this->read_i32($pos + 20),
                    'frame' => $this->read_i32($pos + 24),
                    'type' => $this->read_i32($pos + 28),
                    'first' => $this->read_i32($pos + 32),
                    'last' => $this->read_i32($pos + 36),
                ];
                if ($segment['start'] > $segment['stop'] || $segment['first'] < 1 ||
                    $segment['last'] < $segment['first'] || $segment['last'] > intdiv($this->size, 8)) {
                    throw new \RuntimeException('invalid segment bounds');
                }
                $this->segments[] = $segment;
            }
            $record = $next;
        }
    }

    // Закрывает дескриптор при уничтожении объекта.
    public function __destruct()
    {
        if (is_resource($this->file)) {
            fclose($this->file);
        }
    }

    // Возвращает метаданные, а не содержимое полиномов.
    public function segments(): array
    {
        return $this->segments;
    }

    /*----------------------------------------------------------------------*/
    // Блочное чтение с ограничением памяти в 512 Кб.
    private function read_at(int $offset, int $length): string
    {
        if ($offset < 0 || $offset > $this->size || $length > $this->size - $offset) {
            throw new \RuntimeException('SPK read outside file');
        }
        $result = '';
        while ($length > 0) {
            $base = intdiv($offset, self::PAGE_SIZE) * self::PAGE_SIZE;
            if (!isset($this->pages[$base])) {
                if (count($this->pages) === self::PAGE_COUNT) {
                    unset($this->pages[array_key_first($this->pages)]);
                }
                $count = min(self::PAGE_SIZE, $this->size - $base);
                if (fseek($this->file, $base) !== 0) {
                    throw new \RuntimeException('SPK seek failed');
                }
                $page = '';
                while (strlen($page) < $count) {
                    $chunk = fread($this->file, $count - strlen($page));
                    if ($chunk === false || $chunk === '') {
                        throw new \RuntimeException('SPK short read');
                    }
                    $page .= $chunk;
                }
                $this->pages[$base] = $page;
            }
            $count = min($length, self::PAGE_SIZE - ($offset - $base));
            $result .= substr($this->pages[$base], $offset - $base, $count);
            $offset += $count;
            $length -= $count;
        }
        return $result;
    }

    // Знаковое 32-битное целое из записи DAF.
    private function read_i32(int $offset): int
    {
        $value = unpack($this->little_endian ? 'V' : 'N', $this->read_at($offset, 4))[1];
        return $value >= 2147483648 ? $value - 4294967296 : $value;
    }

    // Число IEEE-754 с проверкой конечности.
    private function read_f64(int $offset): float
    {
        $value = unpack($this->little_endian ? 'e' : 'E', $this->read_at($offset, 8))[1];
        if (!is_finite($value)) {
            throw new \RuntimeException('nonfinite SPK data');
        }
        return $value;
    }

    // Одно слово по адресу DAF, адреса начинаются с единицы.
    private function read_word(int $address): float
    {
        if ($address < 1 || $address > intdiv($this->size, 8)) {
            throw new \RuntimeException('SPK word outside file');
        }
        return $this->read_f64(($address - 1) * 8);
    }

    // Целочисленные поля в конце сегмента хранятся как double.
    private function checked_count(float $value, int $limit): int
    {
        if ($value < 0 || $value > $limit || floor($value) !== $value) {
            throw new \RuntimeException('invalid SPK integer');
        }
        return (int)$value;
    }

    /*----------------------------------------------------------------------*/
    // Type 2/3: полином Чебышёва и аналитическая производная.
    private function evaluate_chebyshev(array $segment, float $epoch): array
    {
        $first = $segment['first'];
        $last = $segment['last'];
        if ($last - $first < 4) {
            throw new \RuntimeException('short segment');
        }
        $initial = $this->read_word($last - 3);
        $interval = $this->read_word($last - 2);
        $size = $this->checked_count($this->read_word($last - 1), 100000);
        $count = $this->checked_count($this->read_word($last), intdiv($this->size, 8));
        $axes = $segment['type'] === 2 ? 3 : 6;
        if ($interval <= 0 || $count < 1 || $size <= 2 || ($size - 2) % $axes !== 0 ||
            $count * $size !== $last - $first - 3) {
            throw new \RuntimeException('bad SPK record directory');
        }
        $index = ($epoch - $initial) / $interval;
        if (!is_finite($index) || $index < 0 || $index > $count) {
            throw new \RuntimeException('SPK record outside coverage');
        }
        $address = $first + min((int)$index, $count - 1) * $size;
        $radius = $this->read_word($address + 1);
        if ($radius <= 0) {
            throw new \RuntimeException('invalid SPK record radius');
        }
        $time = ($epoch - $this->read_word($address)) / $radius;
        if (!is_finite($time) || abs($time) > 1.000000001) {
            throw new \RuntimeException('invalid SPK record time');
        }
        $coefficients = intdiv($size - 2, $axes);
        $result = array_fill(0, 6, 0.0);
        for ($axis = 0; $axis < $axes; ++$axis) {
            $b1 = $b2 = $d1 = $d2 = 0.0;
            for ($j = $coefficients - 1; $j > 0; --$j) {
                $next_b = 2 * $time * $b1 - $b2 + $this->read_word($address + 2 + $axis * $coefficients + $j);
                $next_d = 2 * $b1 + 2 * $time * $d1 - $d2;
                $b2 = $b1;
                $b1 = $next_b;
                $d2 = $d1;
                $d1 = $next_d;
            }
            $result[$axis] = $this->read_word($address + 2 + $axis * $coefficients) + $time * $b1 - $b2;
            if ($segment['type'] === 2) {
                $result[$axis + 3] = ($b1 + $time * $d1 - $d2) / $radius;
            }
        }
        return $result;
    }

    /*----------------------------------------------------------------------*/
    // Type 21: интегрирование расширенных разделённых разностей.
    private function evaluate_mda(array $segment, float $epoch): array
    {
        $first = $segment['first'];
        $last = $segment['last'];
        if ($last - $first < 2) {
            throw new \RuntimeException('short MDA segment');
        }
        $dimension = $this->checked_count($this->read_word($last - 1), 128);
        $count = $this->checked_count($this->read_word($last), intdiv($this->size, 8));
        $width = 4 * $dimension + 11;
        if (!$dimension || !$count || $count * ($width + 1) + intdiv($count, 100) + 2 !== $last - $first + 1) {
            throw new \RuntimeException('invalid MDA directory');
        }
        $epochs = $first + $count * $width;
        $low = 0;
        $high = $count;
        while ($low < $high) {
            $middle = $low + intdiv($high - $low, 2);
            if ($this->read_word($epochs + $middle) < $epoch) {
                $low = $middle + 1;
            } else {
                $high = $middle;
            }
        }
        if ($low === $count) {
            throw new \RuntimeException('MDA time outside records');
        }
        $address = $first + $low * $width;
        $elapsed = $epoch - $this->read_word($address);
        $max_order = $this->checked_count($this->read_word($address + 7 + 4 * $dimension), $dimension + 1);
        $orders = [];
        for ($axis = 0; $axis < 3; ++$axis) {
            $order = $this->checked_count($this->read_word($address + 8 + 4 * $dimension + $axis), $dimension);
            if (!$order || $order >= $max_order) {
                throw new \RuntimeException('invalid MDA integration order');
            }
            $orders[] = $order;
        }
        $order = max($orders);
        $polynomial = array_fill(0, $order + 1, 0.0);
        $polynomial[0] = 1.0;
        $position_integral = $velocity_integral = [0.0, 0.0, 0.0];
        for ($j = 0; $j < $order; ++$j) {
            $position_weight = $velocity_weight = 0.0;
            for ($k = 0; $k <= $j; ++$k) {
                $velocity_weight += $polynomial[$k] / ($k + 1);
                $position_weight += $polynomial[$k] / (($k + 1) * ($k + 2));
            }
            for ($axis = 0; $axis < 3; ++$axis) {
                if ($j < $orders[$axis]) {
                    $difference = $this->read_word($address + 7 + $dimension + $axis * $dimension + $j);
                    $position_integral[$axis] += $difference * $position_weight;
                    $velocity_integral[$axis] += $difference * $velocity_weight;
                }
            }
            if ($j + 1 < $order) {
                $step = $this->read_word($address + 1 + $j);
                if ($step == 0.0) {
                    throw new \RuntimeException('zero MDA step');
                }
                $shift = $j ? $this->read_word($address + $j) / $step : 0.0;
                $scale = $elapsed / $step;
                for ($k = $j + 1; $k > 0; --$k) {
                    $polynomial[$k] = $polynomial[$k] * $shift + $polynomial[$k - 1] * $scale;
                }
                $polynomial[0] *= $shift;
            }
        }
        $result = array_fill(0, 6, 0.0);
        for ($axis = 0; $axis < 3; ++$axis) {
            $position = $this->read_word($address + 1 + $dimension + 2 * $axis);
            $velocity = $this->read_word($address + 2 + $dimension + 2 * $axis);
            $result[$axis] = $position + $elapsed * ($velocity + $elapsed * $position_integral[$axis]);
            $result[$axis + 3] = $velocity + $elapsed * $velocity_integral[$axis];
        }
        return $result;
    }

    // Отбирает метод по типу сегмента и проверяет систему отсчёта.
    public function evaluate(array $segment, float $epoch): array
    {
        if ($segment['frame'] !== 1 || !in_array($segment['type'], [2, 3, 21], true)) {
            throw new \RuntimeException('unsupported SPK frame/type');
        }
        return $segment['type'] === 21
            ? $this->evaluate_mda($segment, $epoch)
            : $this->evaluate_chebyshev($segment, $epoch);
    }
}

/*----------------------------------------------------------------------*/
// Набор BSP; позднее загруженные сегменты имеют приоритет.
class ephemeris_data
{
    private array $kernels = [];

    // Подключает файл без копирования данных в память.
    public function load(string $path): void
    {
        $this->kernels[] = new spk_kernel($path);
    }

    // Разрешает цепочку координатных центров до барицентра.
    private function resolve(int $target, float $epoch, array $chain, bool $metadata_only): array
    {
        if ($target === 0) {
            return array_fill(0, 6, 0.0);
        }
        if (count($chain) >= 32 || in_array($target, $chain, true)) {
            throw new \RuntimeException('SPK center cycle');
        }
        $chain[] = $target;
        foreach (array_reverse($this->kernels) as $kernel) {
            foreach (array_reverse($kernel->segments()) as $segment) {
                if ($segment['target'] !== $target || $epoch < $segment['start'] || $epoch > $segment['stop']) {
                    continue;
                }
                if ($segment['frame'] !== 1 || !in_array($segment['type'], [2, 3, 21], true)) {
                    throw new \RuntimeException('unsupported SPK frame/type');
                }
                $local = $metadata_only ? array_fill(0, 6, 0.0) : $kernel->evaluate($segment, $epoch);
                $center = $this->resolve($segment['center'], $epoch, $chain, $metadata_only);
                return array_map(static fn($left, $right) => $left + $right, $local, $center);
            }
        }
        throw new coverage_error($target, $epoch);
    }

    // Барицентрические координаты в км и км/с.
    public function state(int $target, float $epoch): array
    {
        if (!is_finite($epoch)) {
            throw new \InvalidArgumentException('invalid ET');
        }
        return $this->resolve($target, $epoch, [], false);
    }

    // Координаты относительно заданного центра.
    public function relative(int $target, int $center, float $epoch): array
    {
        return array_map(static fn($left, $right) => $left - $right,
            $this->state($target, $epoch), $this->state($center, $epoch));
    }

    // Проверяет непрерывное покрытие и обязательные координатные центры.
    public function require_coverage(int $target, float $start, float $stop): void
    {
        if (!is_finite($start) || !is_finite($stop) || $start > $stop) {
            throw new \InvalidArgumentException('invalid ET interval');
        }
        $edges = [$start, $stop];
        foreach ($this->kernels as $kernel) {
            foreach ($kernel->segments() as $segment) {
                foreach ([$segment['start'], $segment['stop']] as $edge) {
                    if ($edge > $start && $edge < $stop) {
                        $edges[] = $edge;
                    }
                }
            }
        }
        sort($edges, SORT_NUMERIC);
        for ($i = 0; $i < count($edges); ++$i) {
            $this->resolve($target, $edges[$i], [], true);
            if (isset($edges[$i + 1]) && $edges[$i] < $edges[$i + 1]) {
                $this->resolve($target, $edges[$i] + ($edges[$i + 1] - $edges[$i]) / 2, [], true);
            }
        }
    }
}
