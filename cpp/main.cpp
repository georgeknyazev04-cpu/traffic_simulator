#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <random>
#include <memory>
#include <iomanip>
#include <filesystem> // Добавлено для работы с директориями (C++17)

namespace fs = std::filesystem;

// Структура для хранения данных сгенерированного пакета
struct Packet {
    double timestamp; // Время прихода пакета от начала симуляции (сек)
    double size;      // Размер пакета
};

// Абстрактный базовый класс для моделей трафика
class TrafficModel {
public:
    virtual ~TrafficModel() = default;
    virtual std::vector<Packet> generate(double simulation_time) = 0;
};

// Класс равномерной модели трафика
class EqualTrafficModel : public TrafficModel {
private:
    double interval_; // Фиксированный интервал между пакетами
    double size_;     // Фиксированный размер пакета

public:
    EqualTrafficModel(double interval, double size) : interval_(interval), size_(size) {}

    std::vector<Packet> generate(double simulation_time) override {
        std::vector<Packet> packets;
        double current_time = interval_; // Первый пакет приходит через фиксированный интервал

        while (current_time <= simulation_time) {
            packets.push_back({current_time, size_});
            current_time += interval_;
        }
        return packets;
    }
};

// Класс пуассоновской модели трафика
class PoissonTrafficModel : public TrafficModel {
private:
    double lambda_interval_; // Интенсивность поступления пакетов (1 / средний интервал)
    double mean_size_;       // Средний размер пакета для распределения Пуассона

public:
    PoissonTrafficModel(double avg_interval, double avg_size) {
        // Защита от деления на ноль для экспоненциального интервала
        lambda_interval_ = (avg_interval > 0.0) ? (1.0 / avg_interval) : 1.0;
        // Для распределения Пуассона параметром является само среднее значение
        mean_size_ = (avg_size >= 0.0) ? avg_size : 1000.0; 
    }

    std::vector<Packet> generate(double simulation_time) override {
        std::vector<Packet> packets;
        
        std::random_device rd;
        std::mt19937 gen(rd());
        
        // Интервал времени: экспоненциальное распределение
        std::exponential_distribution<double> dist_interval(lambda_interval_);
        
        // Размер пакета: распределение Пуассона (теперь дискретное)
        std::poisson_distribution<int> dist_size(mean_size_);

        double current_time = 0.0;
        while (true) {
            double next_interval = dist_interval(gen);
            current_time += next_interval;

            if (current_time > simulation_time) {
                break;
            }

            // Генерируем целочисленный размер пакета по Пуассону и приводим к double
            double packet_size = static_cast<double>(dist_size(gen));
            packets.push_back({current_time, packet_size});
        }
        return packets;
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Ошибка: Не указан путь к файлу конфигурации." << std::endl;
        std::cerr << "Использование: " << argv[0] << " <путь_к_файлу>" << std::endl;
        return 1;
    }

    std::string input_path = argv[1];
    std::ifstream infile(input_path);
    if (!infile.is_open()) {
        std::cerr << "Ошибка: Не удалось открыть файл " << input_path << std::endl;
        return 1;
    }

    // Чтение первой строки: время симуляции
    std::string first_line;
    if (!std::getline(infile, first_line)) {
        std::cerr << "Ошибка: Файл пуст." << std::endl;
        return 1;
    }
    
    double simulation_time = 0.0;
    try {
        simulation_time = std::stod(first_line);
    } catch (...) {
        std::cerr << "Ошибка: Неверный формат времени симуляции." << std::endl;
        return 1;
    }

    if (simulation_time < 0.0 || simulation_time > 3600.0) {
        std::cerr << "Ошибка: Время симуляции должно быть от 0 до 3600 секунд." << std::endl;
        return 1;
    }

    // Чтение второй строки: параметры модели
    std::string second_line;
    if (!std::getline(infile, second_line)) {
        std::cerr << "Ошибка: Отсутствуют параметры модели во второй строке." << std::endl;
        return 1;
    }

    std::stringstream ss(second_line);
    std::string model_name;
    double param1 = 0.0;
    double param2 = 0.0;

    if (!(ss >> model_name >> param1 >> param2)) {
        std::cerr << "Ошибка: Неверный формат параметров модели." << std::endl;
        return 1;
    }

    if (!model_name.empty() && model_name.back() == ':') {
        model_name.pop_back();
    }

    std::unique_ptr<TrafficModel> model;
    std::string output_filename;

    if (model_name == "equal" || model_name == "Равномерная") {
        model = std::make_unique<EqualTrafficModel>(param1, param2);
        output_filename = "equal_output.csv";
    } else if (model_name == "poisson" || model_name == "Пуассоновская") {
        model = std::make_unique<PoissonTrafficModel>(param1, param2);
        output_filename = "poisson_output.csv";
    } else {
        std::cerr << "Ошибка: Неизвестная модель трафика '" << model_name << "'." << std::endl;
        return 1;
    }

    // Генерация трафика
    std::vector<Packet> result = model->generate(simulation_time);

    // --- Создание директории output ---
    std::string output_dir = "output";
    try {
        if (!fs::exists(output_dir)) {
            fs::create_directories(output_dir);
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Ошибка при создании директории: " << e.what() << std::endl;
        return 1;
    }

    // Формирование полного пути к файлу: output/имя_файла.csv
    fs::path output_path = fs::path(output_dir) / output_filename;

    // Сохранение результатов
    std::ofstream outfile(output_path);
    if (!outfile.is_open()) {
        std::cerr << "Ошибка: Не удалось создать файл результатов " << output_path << std::endl;
        return 1;
    }

    outfile << std::fixed << std::setprecision(6);
    for (const auto& packet : result) {
        outfile << packet.timestamp << "," << packet.size << "\n";
    }

    std::cout << "Успешно! Моделирование завершено." << std::endl;
    std::cout << "Результаты сохранены в: " << output_path << std::endl;
    std::cout << "Сгенерировано пакетов: " << result.size() << std::endl;

    return 0;
}
