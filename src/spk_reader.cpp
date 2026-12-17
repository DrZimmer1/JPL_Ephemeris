#include "spk_reader.hpp"
#include <filesystem>

namespace jpl {

/*----------------------------------------------------------------------*/
// Векторные операции в декартовой системе координат.
vector3 operator+(vector3 left, vector3 right) {
    return {left[0] + right[0], left[1] + right[1], left[2] + right[2]};
}

vector3 operator-(vector3 left, vector3 right) {
    return {left[0] - right[0], left[1] - right[1], left[2] - right[2]};
}

vector3 operator*(vector3 value, double scale) {
    return {value[0] * scale, value[1] * scale, value[2] * scale};
}

state_vector operator+(state_vector left, state_vector right) {
    return {left.position + right.position, left.velocity + right.velocity};
}

double dot(vector3 left, vector3 right) {
    return left[0] * right[0] + left[1] * right[1] + left[2] * right[2];
}

double norm(vector3 value) {
    return std::sqrt(dot(value, value));
}

vector3 cross(vector3 left, vector3 right) {
    return {left[1] * right[2] - left[2] * right[1],
            left[2] * right[0] - left[0] * right[2],
            left[0] * right[1] - left[1] * right[0]};
}

/*----------------------------------------------------------------------*/
// Чтение с ограниченным кешем; смещения отсчитываются в байтах.
void spk_kernel::read_at(size_t offset, unsigned char* destination, size_t length) const {
    if (offset > size_ || length > size_ - offset)
        throw std::runtime_error("SPK read outside file");
    if (!bytes_.empty()) {
        std::memcpy(destination, bytes_.data() + offset, length);
        return;
    }

    std::lock_guard<std::mutex> lock(io_mutex_);
    while (length) {
        const size_t base = offset / CACHE_PAGE_SIZE * CACHE_PAGE_SIZE;
        page* cached = nullptr;
        for (auto& entry : pages_) {
            if (entry.offset == base) {
                cached = &entry;
                break;
            }
        }
        if (!cached) {
            cached = &pages_[next_page_++ % CACHE_PAGE_COUNT];
            cached->offset = std::numeric_limits<size_t>::max();
            disk_.clear();
            disk_.seekg(static_cast<std::streamoff>(base));
            const auto count = std::min(CACHE_PAGE_SIZE, size_ - base);
            if (!disk_.read(reinterpret_cast<char*>(cached->data.data()),
                            static_cast<std::streamsize>(count)))
                throw std::runtime_error("SPK short read");
            cached->offset = base;
        }
        const size_t count = std::min(length, CACHE_PAGE_SIZE - (offset - base));
        std::memcpy(destination, cached->data.data() + offset - base, count);
        offset += count;
        destination += count;
        length -= count;
    }
}

// Декодирует целое независимо от порядка байтов машины.
uint64_t spk_kernel::read_integer(size_t offset, int length) const {
    unsigned char bytes[8];
    read_at(offset, bytes, size_t(length));
    uint64_t value = 0;
    for (int i = 0; i < length; ++i)
        value = (value << 8) | bytes[little_endian_ ? length - 1 - i : i];
    return value;
}

// Читает знаковое 32-битное поле DAF.
int32_t spk_kernel::read_i32(size_t offset) const {
    return static_cast<int32_t>(read_integer(offset, 4));
}

// Восстанавливает IEEE-754 без нарушения правил aliasing.
double spk_kernel::read_f64(size_t offset) const {
    const uint64_t bits = read_integer(offset, 8);
    double value;
    std::memcpy(&value, &bits, sizeof(value));
    if (!std::isfinite(value)) {
        throw std::runtime_error("nonfinite SPK data");
    }
    return value;
}

// Адреса DAF начинаются с единицы и измеряются словами по 8 байт.
double spk_kernel::read_word(uint64_t address) const {
    if (!address || address > size_ / 8) {
        throw std::runtime_error("SPK word outside file");
    }
    return read_f64(size_t(address - 1) * 8);
}

uint64_t spk_kernel::checked_count(double value, uint64_t limit) {
    if (!std::isfinite(value) || value < 0 || value > double(limit) || std::floor(value) != value)
        throw std::runtime_error("invalid SPK integer");
    return uint64_t(value);
}

/*----------------------------------------------------------------------*/
// Открывает файл и собирает каталог сегментов DAF.
spk_kernel::spk_kernel(const std::string& path, size_t memory_limit) {
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("cannot open SPK: " + path);
    }
    const auto length = file.tellg();
    if (length < 1024 || uint64_t(length) > std::numeric_limits<size_t>::max())
        throw std::runtime_error("invalid SPK size");
    size_ = size_t(length);
    if (size_ <= memory_limit) {
        bytes_.resize(size_);
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(bytes_.data()), length))
            throw std::runtime_error("SPK short read");
    } else {
        disk_ = std::move(file);
        pages_.resize(CACHE_PAGE_COUNT);
    }

    unsigned char header[96];
    read_at(0, header, sizeof(header));
    if (std::memcmp(header, "DAF/SPK ", 8)) {
        throw std::runtime_error("not DAF/SPK");
    }
    const std::string encoding(reinterpret_cast<char*>(header + 88), 8);
    if (encoding == "LTL-IEEE") little_endian_ = true;
    else if (encoding == "BIG-IEEE") little_endian_ = false;
    else throw std::runtime_error("unsupported DAF encoding");
    if (read_i32(8) != 2 || read_i32(12) != 6)
        throw std::runtime_error("invalid SPK ND/NI");

    int record = read_i32(76);
    std::vector<bool> visited(size_ / 1024 + 1);
    while (record) {
        if (record < 2 || size_t(record) >= visited.size() || visited[record])
            throw std::runtime_error("invalid DAF summary chain");
        visited[record] = true;
        const size_t offset = size_t(record - 1) * 1024;
        const int next = int(checked_count(read_f64(offset), visited.size() - 1));
        const auto count = checked_count(read_f64(offset + 16), 25);
        for (size_t i = 0; i < count; ++i) {
            const size_t pos = offset + 24 + 40 * i;
            segment_info segment{read_f64(pos), read_f64(pos + 8), read_i32(pos + 16),
                read_i32(pos + 20), read_i32(pos + 24), read_i32(pos + 28),
                uint32_t(read_i32(pos + 32)), uint32_t(read_i32(pos + 36))};
            if (segment.start > segment.stop || segment.first < 1 ||
                segment.last < segment.first || segment.last > size_ / 8)
                throw std::runtime_error("invalid segment bounds");
            segments_.push_back(segment);
        }
        record = next;
    }
}

// Возвращает каталог без копирования.
const std::vector<segment_info>& spk_kernel::segments() const { return segments_; }
// Показывает, загружен ли файл целиком.
bool spk_kernel::buffered() const { return !bytes_.empty(); }

/*----------------------------------------------------------------------*/
// Вычисляет координаты и производные полиномов Чебышёва (Type 2/3).
state_vector spk_kernel::evaluate_chebyshev(const segment_info& segment, double epoch) const {
    if (segment.last - segment.first < 4) {
        throw std::runtime_error("short segment");
    }
    const double initial_epoch = read_word(segment.last - 3);
    const double interval = read_word(segment.last - 2);
    const auto record_size = checked_count(read_word(segment.last - 1), 100000);
    const auto record_count = checked_count(read_word(segment.last), size_ / 8);
    const unsigned axes = segment.type == 2 ? 3 : 6;
    if (interval <= 0 || !record_count || record_size <= 2 || (record_size - 2) % axes ||
        record_count > (segment.last - segment.first - 3) / record_size ||
        record_count * record_size != segment.last - segment.first - 3)
        throw std::runtime_error("bad SPK record directory");

    const double index = (epoch - initial_epoch) / interval;
    if (!std::isfinite(index) || index < 0 || index > double(record_count))
        throw std::runtime_error("SPK record outside coverage");
    const uint64_t address = segment.first + std::min(uint64_t(index), record_count - 1) * record_size;
    const double midpoint = read_word(address);
    const double radius = read_word(address + 1);
    if (radius <= 0) {
        throw std::runtime_error("invalid SPK record radius");
    }
    const double time = (epoch - midpoint) / radius;
    if (!std::isfinite(time) || std::abs(time) > 1.000000001)
        throw std::runtime_error("invalid SPK record time");

    /*----------------------------------------------------------------------*/
    // Обратная рекурсия Кленшоу и её аналитическая производная.
    // clang-format off
    const auto coefficient_count = (record_size - 2) / axes;                                                    // ⢿⣿⡖⠦⣀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⣀⢠⣤⣴⠀⠀⠀
    state_vector result;                                                                                        // ⠈⠻⣧⠀⠀⠑⢤⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⡠⠖⠉⠀⣾⡿⠃⠀⠀⠀
    for (unsigned axis = 0; axis < axes; ++axis) {                                                              // ⠀⠀⠘⢦⡀⠀⠀⠑⣄⠀⠀⣀⣀⣀⣀⡀⠀⢀⠔⠋⠀⠀⠀⣰⠟⠁⠀⢀⣀⢠
        double poly_next = 0, poly_after = 0, deriv_next = 0, deriv_after = 0;                                  // ⠀⠀⠀⠀⠉⠢⣀⠀⠈⠂⠁⠀⠀⠀⠀⠀⠈⠈⠀⠀⣀⠴⣊⡥⠔⠒⠉⠁⠀⢸
        for (uint64_t j = coefficient_count - 1; j > 0; --j) {                                                  // ⠀⠀⠀⠀⠀⠀⠀⡋⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠹⡐⠉⠁⠀⠀⠀⠀⠀⠀⡜
            const double coefficient = read_word(address + 2 + axis * coefficient_count + j);                   // ⠀⠀⠀⠀⠀⠀⠸⠀⣠⡶⠄⠀⠀⠀⠀⠀⡠⢶⡄⠀⡇⠀⠀⠀⠀⠀⠀⠀⢠⠇
            const double poly_current = 2 * time * poly_next - poly_after + coefficient;                        // ⠀⠀⠀⠀⠀⠀⠸⠀⠻⠿⠋⠀⠀⠤⠀⠀⠙⠿⠋⠀⢇⠀⢀⣀⠠⠄⠐⠂⠉⠀
            const double deriv_current = 2 * poly_next + 2 * time * deriv_next - deriv_after;                   // ⠀⠀⠀⠀⠀⠀⠏⠀⠑⡀⠀⠠⠴⠒⠢⠔⠀⢀⠔⠁⢹⠀⠈⢦⠀⠀⠀⠀⠀⠀
            poly_after = poly_next;                                                                             // ⠀⠀⠀⠀⠀⠀⠈⢦⡔⠁⠀⠀⠀⠀⠀⠀⠀⠈⠢⡤⠛⢄⠀⠀⠑⢄⠀⠀⠀⠀
            poly_next = poly_current;                                                                           // ⠀⠀⠀⠀⠀⠀⠀⡔⠈⠒⠄⠀⠀⠀⠀⠀⠀⠔⠊⠸⡊⢁⠤⠒⠋⠁⠀⠀⠀⠀
                                                                                                                // ⠀⠀⠀⠀⠀⠀⡔⠁⠀⠀⠀⠀⡀⠀⠀⡄⠀⠀⠀⠀⢣⡠⠇⠀⠀⠀⠀⠀⠀⠀
            deriv_after = deriv_next;                                                                           // ⠀⠀⠀⠀⠀⡞⠀⠀⠀⠀⠀⠀⢡⠀⢠⠀⠀⠀⠀⢀⠀⢣⠀⠀⠀⠀⠀⠀⠀⠀
            deriv_next = deriv_current;                                                                         // ⠀⠀⠰⣮⡑⢅⠀⢆⠀⠀⠀⠀⠈⠀⠈⠀⠀⠀⠀⡌⠀⣀⠧⢶⠀⠀⠀⠀⠀⠀
        }                                                                                                       // ⠀⠀⠀⠙⢄⠀⠀⠘⢆⠀⠀⠀⢰⠀⠀⠀⠀⠀⡜⠀⠀⠀⡠⠋⠀⠀⠀⠀⠀⠀
        const double value = read_word(address + 2 + axis * coefficient_count) + time * poly_next - poly_after; // ⠀⠀⠀⠀⠑⢄⡰⠬⠦⣀⡠⠜⠀⠪⡀⣀⠮⣠⣀⡤⠊⠀
        const double derivative = (poly_next + time * deriv_next - deriv_after) / radius;
        if (axis < 3) {
            result.position[axis] = value;
            if (segment.type == 2) result.velocity[axis] = derivative;
        } else {
            result.velocity[axis - 3] = value;
        }
    }
    // clang-format on
    return result;
}

/*----------------------------------------------------------------------*/
// Type 21: интегрирует ньютоновский базис ускорения дважды по времени.
state_vector spk_kernel::evaluate_mda(const segment_info& segment, double epoch) const {
    if (segment.last - segment.first < 2) {
        throw std::runtime_error("short MDA segment");
    }
    const auto dimension = checked_count(read_word(segment.last - 1), 128);
    const auto record_count = checked_count(read_word(segment.last), size_ / 8);
    if (!dimension || !record_count) {
        throw std::runtime_error("empty MDA directory");
    }
    const uint64_t width = 4 * dimension + 11;
    const uint64_t epochs = segment.first + record_count * width;
    if (record_count * (width + 1) + record_count / 100 + 2 != uint64_t(segment.last) - segment.first + 1)
        throw std::runtime_error("invalid MDA directory");

    uint64_t low = 0, high = record_count;
    while (low < high) {
        const auto middle = low + (high - low) / 2;
        if (read_word(epochs + middle) < epoch) low = middle + 1;
        else high = middle;
    }
    if (low == record_count) {
        throw std::runtime_error("MDA time outside records");
    }
    const uint64_t address = segment.first + low * width;
    const double elapsed = epoch - read_word(address);
    const auto max_order = checked_count(read_word(address + 7 + 4 * dimension), dimension + 1);
    std::array<uint64_t, 3> orders{};
    for (int axis = 0; axis < 3; ++axis) {
        orders[axis] = checked_count(read_word(address + 8 + 4 * dimension + axis), dimension);
        if (!orders[axis] || orders[axis] >= max_order)
            throw std::runtime_error("invalid MDA integration order");
    }
    const auto order = *std::max_element(orders.begin(), orders.end());
    std::array<long double, 129> polynomial{};
    std::array<long double, 3> position_integral{}, velocity_integral{};
    polynomial[0] = 1;

    /*----------------------------------------------------------------------*/
    // Коэффициенты базиса записаны для нормированного интервала [0, 1].
    for (uint64_t j = 0; j < order; ++j) {
        long double position_weight = 0, velocity_weight = 0;
        for (uint64_t k = 0; k <= j; ++k) {
            velocity_weight += polynomial[k] / (k + 1);
            position_weight += polynomial[k] / ((k + 1) * (k + 2));
        }
        for (int axis = 0; axis < 3; ++axis) {
            if (j < orders[axis]) {
                const double difference = read_word(address + 7 + dimension + axis * dimension + j);
                position_integral[axis] += difference * position_weight;
                velocity_integral[axis] += difference * velocity_weight;
            }
        }
        if (j + 1 < order) {
            const long double step = read_word(address + 1 + j);
            if (step == 0) {
                throw std::runtime_error("zero MDA step");
            }
            const long double shift = j ? read_word(address + j) / step : 0;
            const long double scale = elapsed / step;
            for (uint64_t k = j + 1; k > 0; --k)
                polynomial[k] = polynomial[k] * shift + polynomial[k - 1] * scale;
            polynomial[0] *= shift;
        }
    }
    state_vector result;
    for (int axis = 0; axis < 3; ++axis) {
        const double position = read_word(address + 1 + dimension + 2 * axis);
        const double velocity = read_word(address + 2 + dimension + 2 * axis);
        result.position[axis] = double(position + elapsed * (velocity + elapsed * position_integral[axis]));
        result.velocity[axis] = double(velocity + elapsed * velocity_integral[axis]);
    }
    return result;
}

// Отбирает поддерживаемую систему отсчёта и метод интерполяции.
state_vector spk_kernel::evaluate(const segment_info& segment, double epoch) const {
    if (segment.frame != 1 || (segment.type != 2 && segment.type != 3 && segment.type != 21))
        throw std::runtime_error("unsupported SPK frame/type");
    if (segment.type == 21) {
        return evaluate_mda(segment, epoch);
    }
    return evaluate_chebyshev(segment, epoch);
}

/*----------------------------------------------------------------------*/
// Разрешает цепочку центров до барицентра Солнечной системы.
coverage_error::coverage_error(int body, double time)
    : std::runtime_error("no SPK coverage for target " + std::to_string(body) + " at ET " + std::to_string(time)),
      target(body), epoch(time) {}

// Добавляет проверенный файл в каталог.
void ephemeris::load(const std::string& path, size_t memory_limit) {
    kernels_.push_back(std::make_shared<spk_kernel>(path, memory_limit));
}

// Находит приоритетный сегмент и его цепочку центров.
state_vector ephemeris::resolve(int target, double epoch, std::vector<int>& chain, bool metadata_only) const {
    if (target == 0) {
        return {};
    }
    if (chain.size() >= 32 || std::find(chain.begin(), chain.end(), target) != chain.end())
        throw std::runtime_error("SPK center cycle");
    chain.push_back(target);
    for (auto kernel = kernels_.rbegin(); kernel != kernels_.rend(); ++kernel) {
        const auto& segments = (*kernel)->segments();
        for (auto segment = segments.rbegin(); segment != segments.rend(); ++segment) {
            if (segment->target != target || epoch < segment->start || epoch > segment->stop) {
                continue;
            }
            if (segment->frame != 1 || (segment->type != 2 && segment->type != 3 && segment->type != 21))
                throw std::runtime_error("unsupported SPK frame/type");
            const auto local = metadata_only ? state_vector{} : (*kernel)->evaluate(*segment, epoch);
            const auto center = resolve(segment->center, epoch, chain, metadata_only);
            chain.pop_back();
            return local + center;
        }
    }
    throw coverage_error(target, epoch);
}

// Проверяет весь интервал, включая разрывы и смены приоритетных сегментов.
void ephemeris::require_coverage(int target, double start, double stop) const {
    if (!std::isfinite(start) || !std::isfinite(stop) || start > stop)
        throw std::invalid_argument("invalid ET interval");
    std::vector<double> edges{start, stop};
    for (const auto& kernel : kernels_) {
        for (const auto& segment : kernel->segments()) {
            if (segment.start > start && segment.start < stop) edges.push_back(segment.start);
            if (segment.stop > start && segment.stop < stop) edges.push_back(segment.stop);
        }
    }
    std::sort(edges.begin(), edges.end());
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    std::vector<int> chain;
    for (size_t i = 0; i < edges.size(); ++i) {
        resolve(target, edges[i], chain, true);
        if (i + 1 < edges.size()) {
            const double midpoint = edges[i] + (edges[i + 1] - edges[i]) / 2;
            if (midpoint > edges[i] && midpoint < edges[i + 1])
                resolve(target, midpoint, chain, true);
        }
    }
}

// Барицентрические координаты, км и км/с; время ET в секундах TDB.
state_vector ephemeris::state(int target, double epoch) const {
    if (!std::isfinite(epoch)) {
        throw std::invalid_argument("invalid ET");
    }
    std::vector<int> chain;
    return resolve(target, epoch, chain, false);
}

// Координаты относительно произвольного центра.
state_vector ephemeris::relative(int target, int center, double epoch) const {
    const auto body_state = state(target, epoch);
    const auto center_state = state(center, epoch);
    return {body_state.position - center_state.position, body_state.velocity - center_state.velocity};
}

} // namespace jpl
