//  для каждой пары (n,k) генерируются случайные
//  пороговые k-значные функции; функции с фиктивными переменными
//  отбрасываются и заменяются новыми; среди принятых ищется максимальный
//  угол между векторами коэффициентов роста delta и возрастания lambda.
//
//  ЗАПУСК
//    ./ess --test    самопроверка
//    ./ess --plan    смета
//    ./ess           прогон (зерно случайное, CSV дописывается)
//
//  ВЫХОД
//    essential.csv         длинный формат, дописывается; колонки:
//      seed;k;n;computed;drawn;accepted;rejected;accept_rate;seconds;
//      theta;delta;lambda;weights;thresholds;note
//    essential_matrix.csv  матрица k x n последнего прогона

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <thread>
#include <atomic>
#include <iomanip>
#include <random>


constexpr int64_t WEIGHT_RANGE = 5000;    
constexpr size_t  MIN_ACCEPTED = 800000;    

struct ThresholdFunction {
    int n{};
    int k{};
    std::vector<int64_t> weights{};  
    std::vector<int64_t> thresholds{};
};

struct Coefficients {
    std::vector<int64_t> delta{};
    std::vector<int64_t> lambda{};
};

// переиспользуемые буферы потока: выделяются один раз
struct Workspace {
    std::vector<int> ft{};      
    std::vector<int64_t> tb{};  
};

// результат одной клетки
struct CellResult {
    int n{};
    int k{};
    bool computed{false};
    size_t drawn{};        // всего сгенерировано
    size_t accepted{};     // принято (существенно зависят от всех переменных)
    size_t rejected{};     // отброшено (есть фиктивная переменная)
    size_t degenerate{};   // угол не определён (не должно случаться)
    double seconds{};
    long double theta{-1.0L};
    ThresholdFunction best{};
    Coefficients best_coef{};
    uint64_t seed{};
    std::string note{};
};

// настройки прогона
struct Settings {
    int n_min{2};
    int n_max{10};
    int k_min{2};
    int k_max{40};
    size_t max_samples{10000000};    // потолок ПРИНЯТЫХ функций на клетку
    size_t min_samples{MIN_ACCEPTED};
    double soft_seconds{300.0};      // сверх минимума не инвестируем больше
    double total_hours{24.0};        // мягкая цель, не жёсткая стена
    double cell_max_seconds{3600.0}; // жёсткий потолок секунд на клетку
    int threads{0};                  // 0 = все аппаратные
    uint64_t seed{};                 // случайное при старте
    std::string out_prefix{"essential"};
    bool test{false};
    bool plan{false};
};

// элемент плана
struct PlanItem {
    int n{};
    int k{};
    bool planned{false};
    size_t samples{};          // сколько ПРИНЯТЫХ набрать
    double need_seconds{};     // время ровно на минимум
    double allowance{};        // лимит секунд
    long double cost{};        // операций на одну ГЕНЕРАЦИЮ
    std::string note{};
};

// ------------------------------ прототипы ----------------------------

// целое равномерно из [lo;hi]
int64_t rand_int(std::mt19937_64& rng, int64_t lo, int64_t hi);

// случайное зерно прогона: аппаратный генератор + системные часы
uint64_t make_random_seed();

// генерация одной функции по протоколу диссертации;
// если целых внутри интервала порогов меньше k+1, веса перегенерируются
void generate_function(std::mt19937_64& rng, int n, int k,
                       ThresholdFunction& f, Workspace& ws);

// значение f(x) буквально по определению 1.18; только для эталона и тестов
int function_value(const ThresholdFunction& f, std::vector<int>& x, size_t i, int t);

// ОСНОВНОЙ ВЫЧИСЛИТЕЛЬ: перебор всех k^(n-1) точек решётки по каждой i,
// указатель по порогам, тождество для lambda
void compute_coefficients(const ThresholdFunction& f, Coefficients& c, Workspace& ws);

// ЭТАЛОН: буквальные двойные суммы и полный пересчёт L, без ускорений
Coefficients reference_coefficients(const ThresholdFunction& f);

// КРИТЕРИЙ СУЩЕСТВЕННОСТИ: все Delta_i != 0 (точное условие, см. шапку)
bool is_essential(const Coefficients& c);

// угол между векторами: acos(dot/(|Delta|*|lambda|)); -1 если вектор нулевой
long double angle_between(const Coefficients& c);

// оценка операций на одну ГЕНЕРАЦИЮ: n * k^(n-1) * (n + 2k)
long double cost_per_function(int n, int k);

// проверка, что Delta и lambda заведомо помещаются в int64
bool coefficients_fit_int64(int n, int k);

// прогон клетки: набираем samples ПРИНЯТЫХ, не дольше allowance;
// отброшенные не计入 минимум, но учитываются в drawn/rejected
CellResult run_cell(int n, int k, const Settings& s, size_t samples, double allowance);

// калибровка: замер скорости (операций/с) и доли принятых функций
void calibrate(const Settings& s, double& rate, double& accept_rate);

// план: прочерк только если минимум не влезает даже в cell_max
std::vector<PlanItem> build_plan(const Settings& s, double rate, double accept_rate);

// печать сметы в CSV на stdout
void print_plan(const std::vector<PlanItem>& plan, double accept_rate);

// самопроверка
bool self_test();

// ручные случаи с независимо посчитанными Delta, lambda, углом
bool test_known_cases();

// сверка быстрого вычислителя с эталоном (малые + крупные случаи)
bool test_against_reference(int amount);

// ручные случаи существенности: существенная, нулевой вес, ненулевой вес
bool test_essentiality_cases();

// НЕЗАВИСИМАЯ проверка критерия: прямым перебором решётки выясняем,
// зависит ли f от x_i, и сравниваем с (Delta_i != 0)
bool test_essentiality_criterion(int amount);

// проверка генератора: диапазоны, строгость порогов, попадание в интервал
bool test_generator(int amount);

// строка вектора целых через пробел
std::string join_ints(const std::vector<int64_t>& v);

// дописывание строки в длинный CSV; заголовок только при создании файла
void append_csv(const std::string& path, const CellResult& r);

// запись матрицы k x n (пустая клетка = прочерк), перезаписывается
void write_matrix(const std::string& path, const std::vector<CellResult>& all,
                  const Settings& s);

// -------------------------------- main -------------------------------

int main(int argc, char* argv[]) {
    Settings s{};
    for(int i{1}; i < argc; ++i) {
        std::string arg{argv[i]};
        auto next = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : "0"; };
        if(arg == "--n-min") { s.n_min = atoi(next().c_str()); }
        else if(arg == "--n-max") { s.n_max = atoi(next().c_str()); }
        else if(arg == "--k-min") { s.k_min = atoi(next().c_str()); }
        else if(arg == "--k-max") { s.k_max = atoi(next().c_str()); }
        else if(arg == "--max-samples") { s.max_samples = (size_t)atoll(next().c_str()); }
        else if(arg == "--min-samples") { s.min_samples = (size_t)atoll(next().c_str()); }
        else if(arg == "--soft-seconds") { s.soft_seconds = atof(next().c_str()); }
        else if(arg == "--hours") { s.total_hours = atof(next().c_str()); }
        else if(arg == "--cell-max") { s.cell_max_seconds = atof(next().c_str()); }
        else if(arg == "--threads") { s.threads = atoi(next().c_str()); }
        else if(arg == "--out") { s.out_prefix = next(); }
        else if(arg == "--test") { s.test = true; }
        else if(arg == "--plan") { s.plan = true; }
        else { std::cerr << "Неизвестный аргумент: " << arg << "\n"; return 1; }
    }
    if(s.threads <= 0) {
        s.threads = (int)std::thread::hardware_concurrency();
        if(s.threads <= 0) { s.threads = 1; }
    }
    if(s.n_min < 2) { s.n_min = 2; }
    if(s.k_min < 2) { s.k_min = 2; }
    if(s.min_samples == 0) { s.min_samples = MIN_ACCEPTED; }

    s.seed = make_random_seed();
    std::cerr << "Зерно прогона: " << s.seed << "\n";
    std::cerr << "Потоков: " << s.threads << "; только существенно зависящие функции\n";
    std::cerr << "Минимум принятых на клетку: " << s.min_samples
              << "; потолок: " << s.max_samples
              << "; мягкий потолок времени сверх минимума: " << s.soft_seconds << " с\n";
    std::cerr << "Сетка n=" << s.n_min << ".." << s.n_max
              << ", k=" << s.k_min << ".." << s.k_max
              << "; бюджет " << s.total_hours << " ч, потолок клетки "
              << s.cell_max_seconds << " с\n";

    if(!self_test()) {
        std::cerr << "Самопроверка не пройдена. Останов.\n";
        return 1;
    }
    if(s.test) { return 0; }

    double rate{}, accept_rate{};
    calibrate(s, rate, accept_rate);
    std::cerr << "Калибровка: " << std::fixed << std::setprecision(0) << rate
              << " операций/с; доля принятых " << std::setprecision(4) << accept_rate << "\n";

    std::vector<PlanItem> plan = build_plan(s, rate, accept_rate);
    if(s.plan) { print_plan(plan, accept_rate); return 0; }

    size_t planned_cells{0};
    double planned_seconds{};
    for(const PlanItem& p : plan) {
        if(!p.planned) { continue; }
        ++planned_cells;
        planned_seconds += std::max(p.need_seconds * 1.25,
                                    std::min(p.allowance, s.soft_seconds));
    }
    std::cerr << "План: считается " << planned_cells << " клеток из " << plan.size()
              << ", оценка " << std::setprecision(2) << planned_seconds / 3600.0 << " ч\n";

    const std::string long_path = s.out_prefix + ".csv";
    std::vector<CellResult> all{};
    const double budget = s.total_hours * 3600.0;
    const auto t_start = std::chrono::steady_clock::now();
    const int cols = s.n_max - s.n_min + 1;
    size_t done_planned{0};
    double measured_rate = rate;
    double measured_accept = accept_rate;

    // обход по строкам: сначала k, внутри по n
    for(int k{s.k_min}; k <= s.k_max; ++k) {
        for(int n{s.n_min}; n <= s.n_max; ++n) {
            PlanItem& item = plan[(size_t)((k - s.k_min) * cols + (n - s.n_min))];
            CellResult r{};
            r.n = n; r.k = k; r.seed = s.seed;

            if(!item.planned) {
                r.computed = false;
                r.note = item.note;
                std::cerr << "k=" << k << " n=" << n << " -- прочерк (" << item.note << ")\n";
            } else {
                const double elapsed = std::chrono::duration<double>(
                    std::chrono::steady_clock::now() - t_start).count();
                const size_t left = (planned_cells > done_planned)
                                  ? (planned_cells - done_planned) : 1;
                const double fair = (budget - elapsed) / (double)left;
                const double ar = std::max(0.02, measured_accept);

                // время, нужное ровно на минимум при текущей измеренной скорости
                const double need = (double)s.min_samples * (double)item.cost
                                  / (measured_rate * ar);
                // минимум гарантирован; бюджет влияет только на bonus сверху
                double allowance = std::min(s.cell_max_seconds,
                                            std::max(need * 1.25, fair));
                allowance = std::max(allowance, 1.0);

                const long double avail = (long double)allowance
                                        * (long double)measured_rate
                                        * (long double)ar / item.cost;
                size_t samples = (size_t)std::min((long double)s.max_samples, avail);

                // мягкий потолок: сверх минимума не инвестируем больше soft_seconds
                const long double soft_avail = (long double)s.soft_seconds
                                             * (long double)measured_rate
                                             * (long double)ar / item.cost;
                if((long double)samples > soft_avail) {
                    samples = (size_t)std::max((long double)s.min_samples, soft_avail);
                }

                if(samples < s.min_samples) {
                    r.computed = false;
                    r.note = "прочерк: времени хватает только на "
                           + std::to_string(samples) + " принятых";
                    std::cerr << "k=" << k << " n=" << n << " -- " << r.note << "\n";
                    all.push_back(r);
                    append_csv(long_path, r);
                    ++done_planned;
                    continue;
                }

                std::cerr << "k=" << k << " n=" << n << ": цель " << samples
                          << " принятых, лимит " << (int)allowance << " с ... " << std::flush;
                r = run_cell(n, k, s, samples, allowance);
                r.seed = s.seed;

                if(r.accepted < s.min_samples) {
                    r.computed = false;
                    r.note = "недобор: принято " + std::to_string(r.accepted)
                           + " из " + std::to_string(s.min_samples);
                    std::cerr << "\n  " << r.note << " (сгенерировано " << r.drawn << ")\n";
                } else {
                    if(k == 2 || k == 3) {
                        r.note = "контроль теорем 2.1/2.2: угол 0";
                        if(r.theta > 1e-9L) {
                            r.note = "ВНИМАНИЕ: при k<=3 угол не ноль";
                            std::cerr << "\n!!! НАРУШЕНА ТЕОРЕМА при k=" << k << "\n";
                        }
                    }
                    std::cerr << "готово за " << std::fixed << std::setprecision(1) << r.seconds
                              << " с, theta=" << std::setprecision(6) << (double)r.theta
                              << ", принято " << r.accepted << " из " << r.drawn << "\n";
                }

                if(r.seconds > 0.5 && r.drawn > 0) {
                    const double ops = (double)r.drawn * (double)item.cost / r.seconds;
                    measured_rate = 0.7 * measured_rate + 0.3 * ops;
                    const double a = (double)r.accepted / (double)r.drawn;
                    if(a > 0.0) { measured_accept = 0.7 * measured_accept + 0.3 * a; }
                }
                ++done_planned;
            }
            all.push_back(r);
            append_csv(long_path, r);
        }
        write_matrix(s.out_prefix + "_matrix.csv", all, s);
    }
    write_matrix(s.out_prefix + "_matrix.csv", all, s);

    const double total = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t_start).count();
    std::cerr << "\nГотово за " << std::fixed << std::setprecision(2) << total / 3600.0
              << " ч. Зерно " << s.seed << ".\nФайлы: " << long_path
              << ", " << s.out_prefix << "_matrix.csv\n";
    return 0;
}

// ----------------------------- реализации ----------------------------

int64_t rand_int(std::mt19937_64& rng, int64_t lo, int64_t hi) {
    std::uniform_int_distribution<int64_t> d(lo, hi);
    return d(rng);
}

uint64_t make_random_seed() {
    std::random_device rd{};
    uint64_t a = ((uint64_t)rd() << 32) ^ (uint64_t)rd();
    const uint64_t t = (uint64_t)std::chrono::high_resolution_clock::now()
                       .time_since_epoch().count();
    a ^= t + 0x9E3779B97F4A7C15ULL + (a << 6) + (a >> 2);
    return a;
}

void generate_function(std::mt19937_64& rng, int n, int k,
                       ThresholdFunction& f, Workspace& ws) {
    f.n = n; f.k = k;
    f.weights.resize((size_t)n);
    int64_t lo{}, hi{};
    int attempts{0};
    while(true) {
        ++attempts;
        lo = 0; hi = 0;
        for(size_t i{0}; i < (size_t)n; ++i) {
            f.weights[i] = rand_int(rng, -(WEIGHT_RANGE - 1), WEIGHT_RANGE - 1);
            if(f.weights[i] < 0) { lo += (int64_t)(k - 1) * f.weights[i]; }
            else if(f.weights[i] > 0) { hi += (int64_t)(k - 1) * f.weights[i]; }
            // нулевой вес не входит ни в одну сумму
        }
        // внутри (lo;hi) целые lo+1..hi-1, их hi-lo-1; нужно k+1 различных
        if(hi - lo - 1 >= (int64_t)(k + 1)) { break; }
        if(attempts > 64) {   // предохранитель, вероятность ~1e-7
            f.weights[0] = WEIGHT_RANGE / 2;
            lo = 0; hi = 0;
            for(int64_t a : f.weights) {
                if(a < 0) { lo += (int64_t)(k - 1) * a; }
                else if(a > 0) { hi += (int64_t)(k - 1) * a; }
            }
            break;
        }
    }
    // k+1 РАЗЛИЧНЫХ порогов: определение требует строгих неравенств
    ws.tb.clear();
    while(ws.tb.size() < (size_t)(k + 1)) {
        const int64_t v = rand_int(rng, lo + 1, hi - 1);
        bool dup{false};
        for(int64_t u : ws.tb) { if(u == v) { dup = true; break; } }
        if(!dup) { ws.tb.push_back(v); }
    }
    std::sort(ws.tb.begin(), ws.tb.end());
    // крайние по определению -+inf, берём средние k-1
    f.thresholds.assign(ws.tb.begin() + 1, ws.tb.end() - 1);
}

int function_value(const ThresholdFunction& f, std::vector<int>& x, size_t i, int t) {
    x[i] = t;
    int64_t L{};
    for(size_t j{0}; j < x.size(); ++j) { L += f.weights[j] * (int64_t)x[j]; }
    int v{};
    while((size_t)v < f.thresholds.size() && f.thresholds[(size_t)v] <= L) { ++v; }
    return v;
}

void compute_coefficients(const ThresholdFunction& f, Coefficients& c, Workspace& ws) {
    const size_t n = (size_t)f.n;
    const int k = f.k;
    const size_t m = f.thresholds.size();   // m = k-1
    c.delta.assign(n, 0);
    c.lambda.assign(n, 0);
    ws.ft.resize((size_t)k);

    // число точек решётки по всем координатам, кроме i-й: k^(n-1)
    size_t points{1};
    for(size_t j{0}; j + 1 < n; ++j) { points *= (size_t)k; }

    for(size_t i{0}; i < n; ++i) {
        const int64_t ai = f.weights[i];
        int64_t d{}, l{};
        for(size_t p{0}; p < points; ++p) {
            // раскладываем p в координаты всех переменных, кроме i-й,
            // и считаем S = L при x_i = 0
            size_t code{p};
            int64_t S{};
            for(size_t j{0}; j < n; ++j) {
                if(j == i) { continue; }
                const int xj = (int)(code % (size_t)k);
                code /= (size_t)k;
                S += f.weights[j] * (int64_t)xj;
            }
            // УСКОРЕНИЕ 1: указатель по порогам.
            // L(t) = S + ai*t монотонно, индекс только двигается в одну сторону
            if(ai >= 0) {
                size_t ptr{};
                for(int t{0}; t < k; ++t) {
                    const int64_t L = S + ai * (int64_t)t;
                    while(ptr < m && f.thresholds[ptr] <= L) { ++ptr; }
                    ws.ft[(size_t)t] = (int)ptr;
                }
            } else {
                size_t ptr{m};
                for(int t{0}; t < k; ++t) {
                    const int64_t L = S + ai * (int64_t)t;
                    while(ptr > 0 && f.thresholds[ptr - 1] > L) { --ptr; }
                    ws.ft[(size_t)t] = (int)ptr;
                }
            }
            // определение 2.4
            d += (int64_t)ws.ft[(size_t)(k - 1)] - (int64_t)ws.ft[0];
            // УСКОРЕНИЕ 2: тождество вместо двойной суммы по l<eps
            for(int t{0}; t < k; ++t) {
                l += (int64_t)(2 * t - k + 1) * (int64_t)ws.ft[(size_t)t];
            }
        }
        c.delta[i] = d;
        c.lambda[i] = l;
    }
}

Coefficients reference_coefficients(const ThresholdFunction& f) {
    const size_t n = (size_t)f.n;
    const int k = f.k;
    Coefficients c{};
    c.delta.assign(n, 0);
    c.lambda.assign(n, 0);
    size_t points{1};
    for(size_t j{0}; j + 1 < n; ++j) { points *= (size_t)k; }
    std::vector<int> x(n, 0);
    for(size_t i{0}; i < n; ++i) {
        for(size_t p{0}; p < points; ++p) {
            size_t code{p};
            for(size_t j{0}; j < n; ++j) {
                if(j == i) { continue; }
                x[j] = (int)(code % (size_t)k);
                code /= (size_t)k;
            }
            // определение 2.4 буквально
            c.delta[i] += (int64_t)function_value(f, x, i, k - 1)
                        - (int64_t)function_value(f, x, i, 0);
            // определение 2.5 буквально: двойная сумма, без тождества
            for(int l{0}; l <= k - 2; ++l) {
                for(int e{l + 1}; e <= k - 1; ++e) {
                    c.lambda[i] += (int64_t)function_value(f, x, i, e)
                                 - (int64_t)function_value(f, x, i, l);
                }
            }
        }
    }
    return c;
}

bool is_essential(const Coefficients& c) {
    // f монотонна по x_i => все слагаемые Delta_i одного знака
    // => Delta_i = 0 <=> f постоянна по x_i
    for(int64_t v : c.delta) { if(v == 0) { return false; } }
    return true;
}

long double angle_between(const Coefficients& c) {
    long double dot{}, nd{}, nl{};
    for(size_t i{0}; i < c.delta.size(); ++i) {
        const long double d = (long double)c.delta[i];
        const long double l = (long double)c.lambda[i];
        dot += d * l; nd += d * d; nl += l * l;
    }
    if(nd <= 0.0L || nl <= 0.0L) { return -1.0L; }
    long double cv = dot / (sqrtl(nd) * sqrtl(nl));
    if(cv > 1.0L) { cv = 1.0L; }
    if(cv < -1.0L) { cv = -1.0L; }
    if(1.0L - cv < 1e-18L) { return 0.0L; }   // пропорциональные векторы
    return acosl(cv);
}

long double cost_per_function(int n, int k) {
    long double points{1.0L};
    for(int j{0}; j + 1 < n; ++j) { points *= (long double)k; }
    return (long double)n * points * ((long double)n + 2.0L * (long double)k);
}

bool coefficients_fit_int64(int n, int k) {
    long double points{1.0L};
    for(int j{0}; j + 1 < n; ++j) { points *= (long double)k; }
    const long double bound = points * (long double)(k - 1)
                            * ((long double)k * (long double)(k - 1) / 2.0L);
    return bound < 4.6e18L;
}

CellResult run_cell(int n, int k, const Settings& s, size_t samples, double allowance) {
    CellResult res{};
    res.n = n; res.k = k; res.computed = true;
    const size_t T = (size_t)s.threads;
    std::vector<CellResult> local(T);
    std::vector<std::atomic<size_t>> published(T);
    for(size_t t{0}; t < T; ++t) { published[t].store(0, std::memory_order_relaxed); }
    std::atomic<bool> stop{false};
    const auto t0 = std::chrono::steady_clock::now();
    auto elapsed = [&]() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    };

    auto worker = [&](int tid) {
        // свой генератор на поток: зерно из общего зерна, номера потока и клетки
        std::mt19937_64 rng(s.seed
            + 0x9E3779B97F4A7C15ULL * (uint64_t)(tid + 1)
            + 0xD1B54A32D192ED03ULL * (uint64_t)(n * 1000 + k));
        Workspace ws{};
        ws.tb.reserve((size_t)(k + 1));
        ThresholdFunction f{};
        Coefficients c{};
        CellResult best{};
        best.n = n; best.k = k; best.theta = -1.0L;

        // своя квота ПРИНЯТЫХ функций на поток
        const size_t target = samples / T + ((size_t)tid < samples % T ? 1 : 0);
        size_t acc{}, rej{}, drw{}, deg{}, steps{};

        while(acc < target) {
            if(stop.load(std::memory_order_relaxed)) { break; }
            if((steps & 15ULL) == 0ULL) {
                const double el = elapsed();
                if(el > allowance) { stop.store(true); break; }
                // ранний отказ, если минимум явно недостижим: не тратим бюджет зря
                if(tid == 0 && (steps & 4095ULL) == 0ULL && el > 0.2 * allowance) {
                    size_t tot{};
                    for(size_t t{0}; t < T; ++t) {
                        tot += published[t].load(std::memory_order_relaxed);
                    }
                    if(tot > 0 && (double)tot / el * allowance < (double)s.min_samples) {
                        stop.store(true); break;
                    }
                }
            }
            if((steps & 255ULL) == 0ULL) {
                published[(size_t)tid].store(acc, std::memory_order_relaxed);
            }
            ++steps;

            generate_function(rng, n, k, f, ws);
            compute_coefficients(f, c, ws);
            ++drw;
            if(!is_essential(c)) { ++rej; continue; }   // есть фиктивная переменная
            const long double th = angle_between(c);
            if(th < 0.0L) { ++deg; continue; }          // сюда попадать не должны
            ++acc;
            if(th > best.theta) {
                best.theta = th;
                best.best = f;
                best.best_coef = c;
            }
        }
        published[(size_t)tid].store(acc, std::memory_order_relaxed);
        best.drawn = drw; best.accepted = acc; best.rejected = rej; best.degenerate = deg;
        local[(size_t)tid] = best;
    };

    std::vector<std::thread> pool{};
    for(int t{0}; t < s.threads; ++t) { pool.emplace_back(worker, t); }
    for(auto& t : pool) { t.join(); }

    for(const CellResult& b : local) {
        res.drawn += b.drawn;
        res.accepted += b.accepted;
        res.rejected += b.rejected;
        res.degenerate += b.degenerate;
        if(b.theta > res.theta) {
            res.theta = b.theta;
            res.best = b.best;
            res.best_coef = b.best_coef;
        }
    }
    res.seconds = elapsed();
    if(res.theta < 0.0L) { res.computed = false; res.note = "нет принятых функций"; }
    return res;
}

void calibrate(const Settings& s, double& rate, double& accept_rate) {
    const auto t0 = std::chrono::steady_clock::now();
    const CellResult r = run_cell(4, 6, s, 200000, 60.0);
    const double sec = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t0).count();
    if(sec <= 0.0 || r.drawn == 0 || r.accepted == 0) {
        rate = 1e9; accept_rate = 0.5; return;
    }
    rate = (double)r.drawn * (double)cost_per_function(4, 6) / sec;
    accept_rate = (double)r.accepted / (double)r.drawn;
    if(accept_rate <= 0.0) { accept_rate = 0.5; }
}

std::vector<PlanItem> build_plan(const Settings& s, double rate, double accept_rate) {
    const int rows = s.k_max - s.k_min + 1;
    const int cols = s.n_max - s.n_min + 1;
    std::vector<PlanItem> plan((size_t)(rows * cols));
    const double ar = std::max(0.02, accept_rate);

    for(int k{s.k_min}; k <= s.k_max; ++k) {
        for(int n{s.n_min}; n <= s.n_max; ++n) {
            PlanItem& p = plan[(size_t)((k - s.k_min) * cols + (n - s.n_min))];
            p.n = n; p.k = k;
            p.cost = cost_per_function(n, k);
            p.need_seconds = (double)s.min_samples * (double)p.cost / (rate * ar);

            if(!coefficients_fit_int64(n, k)) {
                p.planned = false;
                p.note = "прочерк: риск переполнения int64";
            } else if(p.need_seconds > s.cell_max_seconds) {
                // безнадёжна даже при самом щедром лимите
                p.planned = false;
                p.note = "прочерк: минимум требует " + std::to_string((int)p.need_seconds)
                       + " с, больше cell-max";
            } else {
                p.planned = true;
            }
        }
    }

    for(PlanItem& p : plan) {
        if(!p.planned) { p.samples = 0; p.allowance = 0; continue; }
        const double soft_avail = s.soft_seconds * rate * ar / (double)p.cost;
        double want = std::min((double)s.max_samples, soft_avail);
        want = std::max(want, (double)s.min_samples);   // минимум обязателен
        p.samples = (size_t)want;
        p.allowance = std::min(s.cell_max_seconds,
                               std::max(p.need_seconds * 1.25, s.soft_seconds));
    }
    return plan;
}

void print_plan(const std::vector<PlanItem>& plan, double accept_rate) {
    std::cout << "# доля принятых в калибровке: " << std::fixed << std::setprecision(4)
              << accept_rate << "\n";
    std::cout << "k;n;planned;accepted_target;need_seconds;allowance_seconds;ops_per_draw;note\n";
    double total{};
    size_t cnt{};
    for(const PlanItem& p : plan) {
        std::cout << p.k << ";" << p.n << ";" << (p.planned ? 1 : 0) << ";"
                  << p.samples << ";" << std::fixed << std::setprecision(0) << p.need_seconds
                  << ";" << std::setprecision(0) << p.allowance << ";"
                  << (double)p.cost << ";" << p.note << "\n";
        if(p.planned) {
            ++cnt;
            total += std::max(p.need_seconds * 1.25, std::min(p.allowance, 300.0));
        }
    }
    std::cout << "# клеток в расчёте: " << cnt << "; оценка времени: "
              << std::setprecision(2) << total / 3600.0 << " ч\n";
}

bool test_known_cases() {
    struct Case {
        int n, k;
        std::vector<int64_t> a, b, delta, lambda;
        long double theta;
    };
    // случай 1: tan(theta)=1/8; случай 2: свидетель при k=6;
    // случай 3: цилиндр (третий вес 0), Delta и lambda умножены на k
    const std::vector<Case> cases{
        {2, 4, {20, 10}, {11, 15, 20}, {6, 3}, {18, 12}, 0.1243549945467614L},
        {3, 6, {30, 7, 2}, {-4, -3, -2, -1, 20}, {15, 6, 1}, {75, 51, 9}, 0.219117185895L},
        {3, 4, {20, 10, 0}, {11, 15, 20}, {24, 12, 0}, {72, 48, 0}, 0.1243549945467614L}
    };
    Workspace ws{};
    for(const Case& c : cases) {
        ThresholdFunction f{};
        f.n = c.n; f.k = c.k; f.weights = c.a; f.thresholds = c.b;
        Coefficients got{};
        compute_coefficients(f, got, ws);
        const Coefficients ref = reference_coefficients(f);
        if(got.delta != c.delta || got.lambda != c.lambda ||
           got.delta != ref.delta || got.lambda != ref.lambda) {
            std::cerr << "ПРОВАЛ ручного случая n=" << c.n << " k=" << c.k << "\n";
            return false;
        }
        if(std::fabs(angle_between(got) - c.theta) > 1e-9L) {
            std::cerr << "ПРОВАЛ угла n=" << c.n << " k=" << c.k << "\n";
            return false;
        }
    }
    std::cerr << "  ручные случаи (3 шт., включая цилиндр): OK\n";
    return true;
}

bool test_against_reference(int amount) {
    std::mt19937_64 rng(987654321ULL);   // фиксированное зерно: тест воспроизводим
    Workspace ws{};
    ThresholdFunction f{};
    Coefficients fast{};
    for(int it{0}; it < amount; ++it) {
        const int n = 2 + (int)(rng() % 3);   // 2..4
        const int k = 2 + (int)(rng() % 5);   // 2..6
        generate_function(rng, n, k, f, ws);
        compute_coefficients(f, fast, ws);
        const Coefficients slow = reference_coefficients(f);
        if(fast.delta != slow.delta || fast.lambda != slow.lambda) {
            std::cerr << "ПРОВАЛ сверки при n=" << n << " k=" << k << "\n";
            return false;
        }
        if(k == 2 || k == 3) {
            for(size_t i{0}; i < fast.delta.size(); ++i) {
                if(fast.lambda[i] != (int64_t)(k - 1) * fast.delta[i]) {
                    std::cerr << "ПРОВАЛ теоремы 2.1/2.2 при k=" << k << "\n";
                    return false;
                }
            }
        }
    }
    // крупные случаи: покрывают весь диапазон сетки (n до 10, k до 40)
    const int big[][2] = {
        {5,5},{6,3},{4,7},{5,4},{2,40},{3,20},{4,12},{6,5},{7,4},{8,3},{10,2}
    };
    for(const auto& pr : big) {
        generate_function(rng, pr[0], pr[1], f, ws);
        compute_coefficients(f, fast, ws);
        const Coefficients slow = reference_coefficients(f);
        if(fast.delta != slow.delta || fast.lambda != slow.lambda) {
            std::cerr << "ПРОВАЛ сверки при n=" << pr[0] << " k=" << pr[1] << "\n  веса:";
            for(int64_t v : f.weights) { std::cerr << " " << v; }
            std::cerr << "\n  пороги:";
            for(int64_t v : f.thresholds) { std::cerr << " " << v; }
            std::cerr << "\n";
            return false;
        }
    }
    std::cerr << "  сверка с определениями 2.4/2.5 (" << amount
              << " случайных + 11 крупных, n до 10, k до 40): OK\n";
    return true;
}

bool test_essentiality_cases() {
    Workspace ws{};
    // 1) существенная: Delta = (6,3)
    {
        ThresholdFunction f{};
        f.n = 2; f.k = 4; f.weights = {20, 10}; f.thresholds = {11, 15, 20};
        Coefficients c{};
        compute_coefficients(f, c, ws);
        if(!is_essential(c)) { std::cerr << "ПРОВАЛ: существенная отвергнута\n"; return false; }
    }
    // 2) цилиндр с нулевым весом: Delta = (24,12,0)
    {
        ThresholdFunction f{};
        f.n = 3; f.k = 4; f.weights = {20, 10, 0}; f.thresholds = {11, 15, 20};
        Coefficients c{};
        compute_coefficients(f, c, ws);
        if(is_essential(c)) { std::cerr << "ПРОВАЛ: цилиндр принят\n"; return false; }
    }
    // 3) фиктивная с НЕнулевым весом: L = 10x1+20x2+3x3, пороги 10,40,70.
    //    вклад x3 не более 9, пороги кратны 10 -> через порог не переводит
    {
        ThresholdFunction f{};
        f.n = 3; f.k = 4; f.weights = {10, 20, 3}; f.thresholds = {10, 40, 70};
        Coefficients c{};
        compute_coefficients(f, c, ws);
        if(c.delta[2] != 0) {
            std::cerr << "ПРОВАЛ: ожидался Delta_3=0, получено " << c.delta[2] << "\n";
            return false;
        }
        if(f.weights[2] == 0) { std::cerr << "ПРОВАЛ: вес должен быть ненулевым\n"; return false; }
        if(is_essential(c)) {
            std::cerr << "ПРОВАЛ: фиктивная с ненулевым весом принята\n";
            return false;
        }
    }
    std::cerr << "  существенность: ручные случаи (существенная, нулевой вес, "
                 "ненулевой вес): OK\n";
    return true;
}

bool test_essentiality_criterion(int amount) {
    // независимая проверка: прямым перебором решётки выясняем, зависит ли f
    // от x_i, и сравниваем с признаком (Delta_i != 0)
    std::mt19937_64 rng(246813579ULL);
    Workspace ws{};
    ThresholdFunction f{};
    Coefficients c{};
    size_t seen_ess{}, seen_fict{}, fict_nonzero{};
    for(int it{0}; it < amount; ++it) {
        const int n = 2 + (int)(rng() % 3);   // 2..4
        const int k = 2 + (int)(rng() % 4);   // 2..5
        generate_function(rng, n, k, f, ws);
        compute_coefficients(f, c, ws);
        size_t points{1};
        for(int j{0}; j + 1 < n; ++j) { points *= (size_t)k; }
        std::vector<int> x((size_t)n, 0);
        for(int i{0}; i < n; ++i) {
            bool depends{false};
            for(size_t p{0}; p < points && !depends; ++p) {
                size_t code{p};
                for(int j{0}; j < n; ++j) {
                    if(j == i) { continue; }
                    x[(size_t)j] = (int)(code % (size_t)k);
                    code /= (size_t)k;
                }
                const int v0 = function_value(f, x, (size_t)i, 0);
                for(int t{1}; t < k; ++t) {
                    if(function_value(f, x, (size_t)i, t) != v0) { depends = true; break; }
                }
            }
            const bool by_delta = (c.delta[(size_t)i] != 0);
            if(depends != by_delta) {
                std::cerr << "ПРОВАЛ критерия существенности n=" << n << " k=" << k
                          << " i=" << i << ": перебор=" << depends
                          << ", Delta=" << c.delta[(size_t)i] << "\n";
                return false;
            }
            if((c.lambda[(size_t)i] != 0) != by_delta) {
                std::cerr << "ПРОВАЛ: Delta_i и lambda_i не согласованы\n";
                return false;
            }
            if(by_delta) { ++seen_ess; }
            else {
                ++seen_fict;
                if(f.weights[(size_t)i] != 0) { ++fict_nonzero; }
            }
        }
    }
    std::cerr << "  критерий существенности (" << amount << " функций, прямой перебор): OK; "
              << "существенных координат " << seen_ess
              << ", фиктивных " << seen_fict
              << " (из них с ненулевым весом " << fict_nonzero << ")\n";
    return true;
}

bool test_generator(int amount) {
    std::mt19937_64 rng(1122334455ULL);
    Workspace ws{};
    ThresholdFunction f{};
    for(int it{0}; it < amount; ++it) {
        const int n = 2 + (int)(rng() % 9);   // 2..10
        const int k = 2 + (int)(rng() % 39);  // 2..40
        generate_function(rng, n, k, f, ws);
        if((int)f.weights.size() != n || (int)f.thresholds.size() != k - 1) {
            std::cerr << "ПРОВАЛ генератора: размеры\n"; return false;
        }
        int64_t lo{}, hi{};
        for(int64_t a : f.weights) {
            if(a <= -WEIGHT_RANGE || a >= WEIGHT_RANGE) {
                std::cerr << "ПРОВАЛ генератора: вес вне диапазона\n"; return false;
            }
            if(a < 0) { lo += (int64_t)(k - 1) * a; }
            else if(a > 0) { hi += (int64_t)(k - 1) * a; }
        }
        for(size_t j{0}; j < f.thresholds.size(); ++j) {
            if(f.thresholds[j] <= lo || f.thresholds[j] >= hi) {
                std::cerr << "ПРОВАЛ генератора: порог вне интервала\n"; return false;
            }
            if(j > 0 && f.thresholds[j] <= f.thresholds[j - 1]) {
                std::cerr << "ПРОВАЛ генератора: пороги не строго возрастают\n"; return false;
            }
        }
    }
    std::cerr << "  генератор (" << amount << " функций, n=2..10, k=2..40): OK\n";
    return true;
}

bool self_test() {
    std::cerr << "Самопроверка:\n";
    if(!test_known_cases()) { return false; }
    if(!test_against_reference(3000)) { return false; }
    if(!test_essentiality_cases()) { return false; }
    if(!test_essentiality_criterion(2000)) { return false; }
    if(!test_generator(20000)) { return false; }
    std::cerr << "Все проверки пройдены.\n";
    return true;
}

std::string join_ints(const std::vector<int64_t>& v) {
    std::ostringstream os;
    for(size_t i{0}; i < v.size(); ++i) { if(i) { os << ' '; } os << v[i]; }
    return os.str();
}

void append_csv(const std::string& path, const CellResult& r) {
    bool need_header{false};
    { std::ifstream probe(path); need_header = !probe.good(); }
    std::ofstream f(path, std::ios::app);
    if(!f.is_open()) { return; }
    if(need_header) {
        f << "seed;k;n;computed;drawn;accepted;rejected;accept_rate;seconds;theta;"
             "delta;lambda;weights;thresholds;note\n";
    }
    f << r.seed << ";" << r.k << ";" << r.n << ";" << (r.computed ? 1 : 0) << ";"
      << r.drawn << ";" << r.accepted << ";" << r.rejected << ";";
    if(r.drawn > 0) {
        f << std::fixed << std::setprecision(4) << (double)r.accepted / (double)r.drawn;
    }
    f << ";" << std::fixed << std::setprecision(2) << r.seconds << ";";
    if(r.computed && r.theta >= 0.0L) { f << std::setprecision(12) << (double)r.theta; }
    f << ";" << join_ints(r.best_coef.delta)
      << ";" << join_ints(r.best_coef.lambda)
      << ";" << join_ints(r.best.weights)
      << ";" << join_ints(r.best.thresholds)
      << ";" << r.note << "\n";
}

void write_matrix(const std::string& path, const std::vector<CellResult>& all, const Settings& s) {
    std::ofstream f(path, std::ios::trunc);
    if(!f.is_open()) { return; }
    f << "k\\n";
    for(int n{s.n_min}; n <= s.n_max; ++n) { f << ";" << n; }
    f << "\n";
    for(int k{s.k_min}; k <= s.k_max; ++k) {
        f << k;
        for(int n{s.n_min}; n <= s.n_max; ++n) {
            f << ";";
            for(const CellResult& r : all) {
                if(r.k != k || r.n != n) { continue; }
                if(r.computed && r.theta >= 0.0L) {
                    f << std::fixed << std::setprecision(6) << (double)r.theta;
                }
                break;
            }
        }
        f << "\n";
    }
}