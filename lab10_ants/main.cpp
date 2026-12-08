#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <limits>
#include <numeric>

using namespace std;

// Генерация симметричной матрицы расстояний
vector<vector<int>> generateDistanceMatrix(int n, int minDist = 1, int maxDist = 100) {
    vector<vector<int>> matrix(n, vector<int>(n, 0));
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(minDist, maxDist);

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int d = dis(gen);
            matrix[i][j] = d;
            matrix[j][i] = d;
        }
    }
    return matrix;
}

// Вывод матрицы на экран
void printMatrix(const vector<vector<int>>& matrix) {
    cout << "\nМатрица расстояний между городами:\n";
    for (const auto& row : matrix) {
        for (int val : row) {
            cout << setw(4) << val << " ";
        }
        cout << "\n";
    }
    cout << "\n";
}

// Подсчет длины замкнутого маршрута
int calculateRouteLength(const vector<int>& route, const vector<vector<int>>& distances) {
    int length = 0;
    for (size_t i = 0; i < route.size() - 1; ++i) {
        length += distances[route[i]][route[i + 1]];
    }
    // Возврат в стартовый город
    length += distances[route.back()][route.front()];
    return length;
}

// Выбор следующего города методом рулетки
int selectNextCity(int currentCity, const vector<bool>& visited, 
                   const vector<vector<double>>& pheromones, 
                   const vector<vector<int>>& distances, 
                   double alpha, double beta, mt19937& gen) {
    int n = distances.size();
    vector<pair<int, double>> probabilities;
    double total = 0.0;

    for (int city = 0; city < n; ++city) {
        if (!visited[city]) {
            double tau = pow(pheromones[currentCity][city], alpha);
            double eta = pow(1.0 / distances[currentCity][city], beta);
            double prob = tau * eta;
            probabilities.push_back({city, prob});
            total += prob;
        }
    }

    // Если вероятности слишком малы, выбираем случайный доступный город
    if (total == 0.0) {
        uniform_int_distribution<> dis(0, probabilities.size() - 1);
        return probabilities[dis(gen)].first;
    }

    uniform_real_distribution<> dis(0.0, total);
    double randVal = dis(gen);
    double cumulative = 0.0;

    for (const auto& p : probabilities) {
        cumulative += p.second;
        if (randVal <= cumulative) {
            return p.first;
        }
    }

    return probabilities.back().first;
}

// Основная функция муравьиного алгоритма
void antColonyOptimization(int n, const vector<vector<int>>& distances, 
                           double initialPheromone, double alpha, double beta, 
                           int iterations, double evaporation = 0.5, double Q = 100.0) {
    vector<vector<double>> pheromones(n, vector<double>(n, initialPheromone));
    vector<int> bestRoute;
    int bestDistance = numeric_limits<int>::max();

    random_device rd;
    mt19937 gen(rd());

    for (int iter = 1; iter <= iterations; ++iter) {
        vector<vector<int>> allRoutes(n);
        vector<int> allDistances(n);

        // Запускаем N муравьев (по одному из каждого города)
        for (int startCity = 0; startCity < n; ++startCity) {
            vector<bool> visited(n, false);
            vector<int> route;
            route.reserve(n);

            int currentCity = startCity;
            visited[currentCity] = true;
            route.push_back(currentCity);

            for (int step = 1; step < n; ++step) {
                int nextCity = selectNextCity(currentCity, visited, pheromones, distances, alpha, beta, gen);
                visited[nextCity] = true;
                route.push_back(nextCity);
                currentCity = nextCity;
            }

            int dist = calculateRouteLength(route, distances);
            allRoutes[startCity] = route;
            allDistances[startCity] = dist;

            // Обновление лучшего маршрута
            if (dist < bestDistance) {
                bestDistance = dist;
                bestRoute = route;
            }
        }

        // Испарение феромонов
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                pheromones[i][j] *= (1.0 - evaporation);
                if (pheromones[i][j] < 1e-6) {
                    pheromones[i][j] = 1e-6;
                }
            }
        }

        // Нанесение нового феромона
        for (int k = 0; k < n; ++k) {
            double deposit = Q / allDistances[k];
            const auto& route = allRoutes[k];
            for (int i = 0; i < n - 1; ++i) {
                int u = route[i];
                int v = route[i + 1];
                pheromones[u][v] += deposit;
                pheromones[v][u] += deposit;
            }
            // Обратный путь
            int u = route.back();
            int v = route.front();
            pheromones[u][v] += deposit;
            pheromones[v][u] += deposit;
        }

        // Вывод результатов текущей итерации
        cout << "Итерация " << iter << ":\n";
        cout << "  Лучший маршрут: ";
        for (size_t i = 0; i < bestRoute.size(); ++i) {
            cout << bestRoute[i] + 1 << " -> ";
        }
        cout << bestRoute[0] + 1 << "\n";
        cout << "  Расстояние: " << bestDistance << "\n\n";
    }
}

int main() {
    // Для корректного отображения кириллицы в консоли Windows (если нужно)
    //setlocale(LC_ALL, "Russian");
    system("chcp 65001 > nul");


    int n, iterations;
    double initialPheromone, alpha, beta;

    cout << "=== Муравьиный алгоритм (Поиск минимального пути) ===\n";
    cout << "Введите количество городов (N): ";
    cin >> n;

    if (n < 2) {
        cout << "Количество городов должно быть не меньше 2.\n";
        return 1;
    }

    cout << "Введите начальное значение феромонов (например, 1.0): ";
    cin >> initialPheromone;

    cout << "Введите коэффициент альфа (например, 1.0): ";
    cin >> alpha;

    cout << "Введите коэффициент бета (например, 2.0): ";
    cin >> beta;

    cout << "Введите количество итераций: ";
    cin >> iterations;

    auto distances = generateDistanceMatrix(n);
    printMatrix(distances);

    antColonyOptimization(n, distances, initialPheromone, alpha, beta, iterations);

    return 0;
}
